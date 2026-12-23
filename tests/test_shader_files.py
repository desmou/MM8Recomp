"""The shader files a setup puts beside the game (scripts/build_game.py) and the script that makes their archive
(release/shader_files.py): what is pinned, what a setup takes from the archive, and what it refuses. With
MM8_CHECK_DOWNLOADS=1 the published archive is downloaded too, and checked against its pin."""
import hashlib
import os
from pathlib import Path
import re
import sys
import tempfile
import unittest
from unittest import mock
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, str(ROOT / "release"))
import build_game  # noqa: E402
import shader_files  # noqa: E402

OWN, OTHER = ("windows-x64", "linux-x64") if os.name == "nt" else ("linux-x64", "windows-x64")


def packed(folder, files):
    archive = Path(folder) / build_game.SHADER_FILES
    with zipfile.ZipFile(archive, "w") as out:
        for name, data in files.items():
            out.writestr(name, data)
    return archive


class Pinned(unittest.TestCase):
    def test_the_archive_is_named_and_pinned(self):
        self.assertRegex(build_game.SHADER_FILES, r"^shader-files-\d+\.zip$")
        self.assertRegex(build_game.SHADER_FILES_SHA256, r"^[0-9a-f]{64}$")
        self.assertNotEqual(build_game.SHADER_FILES_SHA256, "0" * 64)
        self.assertTrue(build_game.SHADER_FILES_URL.startswith("https://github.com/desmou/MM8Recomp/releases/download/"))
        self.assertTrue(build_game.SHADER_FILES_URL.endswith("/" + build_game.SHADER_FILES))
        self.assertEqual(shader_files.archive_name(), build_game.SHADER_FILES)

    def test_a_change_of_the_pin_makes_builds_again(self):
        # (the pin is in the setup worker, and the worker is one of the things a build is made from)
        self.assertIn("scripts/build_game.py", build_game.SOURCES)

    def test_the_toolkit_names_both_sources(self):
        pin = shader_files.pins()
        self.assertRegex(pin["LIBRASHADER_VERSION"], r"^\d+\.\d+\.\d+$")
        self.assertRegex(pin["LIBRASHADER_SHA256"], r"^[0-9a-f]{64}$")
        self.assertRegex(pin["SLANG_SHADERS_COMMIT"], r"^[0-9a-f]{40}$")
        self.assertRegex(pin["SLANG_SHADERS_SHA256"], r"^[0-9a-f]{64}$")
        self.assertGreater(shader_files.game_abi(), 0)

    def test_every_preset_fits_the_names_a_setup_takes(self):
        table = re.search(r"kShaderPresets\[\] = \{(.*?)\};", (ROOT / "satrecomp/port/main.cpp").read_text(encoding="utf-8"), re.DOTALL)
        presets = re.findall(r'"([^"]+)"', table.group(1))
        self.assertGreater(len(presets), 0)
        for preset in presets:
            self.assertRegex(preset, r"^[A-Za-z0-9._+-]+(/[A-Za-z0-9._+-]+)*\.slangp$")


class Installed(unittest.TestCase):
    def test_this_systems_files_are_put_beside_the_game(self):
        with tempfile.TemporaryDirectory() as work:
            archive = packed(work, {
                f"{OWN}/{build_game.SHADER_LIBRARY}": b"not a library",
                f"{OTHER}/librashader.other": b"another system's",
                "shaders/crt/crt-geom-mini.slangp": b"shaders = 1\n",
                "shaders/crt/shaders/crt-geom-mini.slang": b"// a pass\n",
                "Notices/shader-files.txt": b"what it is\n",
                "elsewhere/readme.txt": b"not taken\n"})
            game = Path(work) / "native"
            game.mkdir()
            # (a library that does not open stops the setup: a game with no working shaders is not a finished build)
            with self.assertRaisesRegex(ValueError, "does not open on this PC"):
                build_game.install_shader_files(archive, game)
            found = sorted(path.relative_to(game).as_posix() for path in game.rglob("*") if path.is_file())
            self.assertEqual(found, ["Notices/shader-files.txt", build_game.SHADER_LIBRARY, "shaders/crt/crt-geom-mini.slangp",
                                     "shaders/crt/shaders/crt-geom-mini.slang"])
            self.assertEqual((game / "shaders/crt/crt-geom-mini.slangp").read_bytes(), b"shaders = 1\n")

    def test_names_that_lead_elsewhere_are_refused(self):
        for name in ("shaders/../outside.txt", "shaders/a b.slangp", "Notices/C:/x.txt", f"{OWN}/../outside.txt"):
            with self.subTest(name=name), tempfile.TemporaryDirectory() as work:
                archive = packed(work, {name: b"x", f"{OWN}/{build_game.SHADER_LIBRARY}": b"x"})
                game = Path(work) / "native"
                game.mkdir()
                with self.assertRaisesRegex(ValueError, "does not take"):
                    build_game.install_shader_files(archive, game)
                self.assertFalse((Path(work) / "outside.txt").exists())


class Fetched(unittest.TestCase):
    def test_a_folder_of_archives_is_checked_as_a_download_is(self):
        with tempfile.TemporaryDirectory() as work:
            given, to = Path(work) / "given", Path(work) / "to"
            given.mkdir()
            to.mkdir()
            with mock.patch.dict(os.environ, {"MM8_TOOL_ARCHIVES": str(given)}):
                with self.assertRaisesRegex(ValueError, "is not in MM8_TOOL_ARCHIVES"):
                    build_game.fetch_shader_files(to)
                (given / build_game.SHADER_FILES).write_bytes(b"something else")
                with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
                    build_game.fetch_shader_files(to)
                data = b"the pinned archive, for this test"
                with mock.patch.object(build_game, "SHADER_FILES_SHA256", hashlib.sha256(data).hexdigest()):
                    (given / build_game.SHADER_FILES).write_bytes(data)
                    self.assertEqual(build_game.fetch_shader_files(to).read_bytes(), data)


class Published(unittest.TestCase):
    @unittest.skipUnless(os.environ.get("MM8_CHECK_DOWNLOADS") == "1", "MM8_CHECK_DOWNLOADS=1 downloads the published archive")
    def test_the_published_archive_is_the_pinned_one(self):
        request = urllib.request.Request(build_game.SHADER_FILES_URL, headers={"User-Agent": "shader-files-check"})
        with urllib.request.urlopen(request, timeout=300) as response:
            data = response.read()
        self.assertEqual(hashlib.sha256(data).hexdigest(), build_game.SHADER_FILES_SHA256)
        self.assertEqual(round(len(data) / 1e6), build_game.SHADER_FILES_MB)


if __name__ == "__main__":
    unittest.main()
