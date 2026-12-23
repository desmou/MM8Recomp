#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build Mega Man 8 from the player's own disc image on x64 Windows or Linux, with no window and no questions.

This is the worker of a player's first setup: scripts/prepare_windows.ps1 (on Windows) or
scripts/prepare_linux.sh (on Linux) puts the build tools on PATH and runs it, and a launcher (or
RecompLauncher's `prepare` step) runs that. It does what
`tools/dev.py prepare` does for a developer, with everything it makes kept out of the source tree:

    <build-root>/<product number>/native/   the game: native/megaman8.exe (on Linux, native/megaman8), and what it
                                            draws the Scaling filter's shaders with: librashader, shaders/ and
                                            their licenses in Notices/
    <build-root>/<product number>/ready     written last: the game is built and has been started once

The building itself (the block database, the translated C++, and CMake's and the compiler's files: several
hundred files, about 80 MB, with paths some 120 characters deeper than the folder they are in) happens in a
folder of its own (build_folder), which is deleted when the setup ends. Only the program is kept, with the
shader files beside it, so the player's folder can be wherever a path to it fits, and can be copied or moved as
a whole.

Steps: check the disc's header, get the shader files, build the program (the game's code runs in an interpreter
at first), play the two input recordings with no window so that the code they reach is recorded, translate that
code and build again, put the shader files beside the result and start it once. With --managed it prints
`progress <0..1> <text>` lines as it goes; a disc that is not the right one gets `wrong-input game <reason>` and exit code 2.
A build that is finished, from these sources and this release of the disc, is left as it is: the
answer is `Already built` at once. --rebuild makes it again all the same.

Nothing here contains or downloads game data. What is made from the disc stays under --build-root on
the player's machine. Two things are fetched while building, each checked against a pinned SHA-256: the
shader files (SHADER_FILES: librashader and RetroArch's presets, which the build tools cannot make), and what
the toolkit's own build fetches, the sources of libchdr and Switchres.
"""
import argparse
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import time
import zipfile

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from dev import GAME, GEN_REGIONS, LINK, RECORDINGS  # noqa: E402  (the same steps as a developer's build)

# What a build depends on besides the disc: with any of it changed, a finished build is made again
SOURCES = ("VERSION", "satrecomp/COMMIT", f"games/{GAME}/game.cfg", f"games/{GAME}/src", f"games/{GAME}/movies",
           "tools/dev.py", "scripts/build_game.py")
SYNC = bytes([0x00] + [0xFF] * 10 + [0x00])  # (how a raw 2352-byte sector starts)
SMOKE_FRAMES = 600
# What the Scaling filter's shaders are drawn with (satrecomp/port/shading.h): librashader for Windows and for
# Linux and the presets the setting names, with their licenses, in one archive that release/shader_files.py makes.
# The game looks for them beside itself; with none there, choosing a shader changes nothing.
SHADER_FILES = "shader-files-1.zip"
SHADER_FILES_SHA256 = "ba7525b1a3704c1e12659ed929d1efef9749070f02b9c69c9ba0ff7728779daa"
SHADER_FILES_MB = 14
SHADER_FILES_URL = f"https://github.com/desmou/MM8Recomp/releases/download/shader-files-1/{SHADER_FILES}"
SHADER_LIBRARY = "librashader.dll" if os.name == "nt" else "librashader.so"


class WrongInput(ValueError):
    """The file the player chose is not the disc this port is made from."""


def game_cfg():
    values = {}
    for raw in (ROOT / "games" / GAME / "game.cfg").read_text(encoding="utf-8").splitlines():
        line = raw.split("#", 1)[0]
        if "=" in line:
            key, value = line.split("=", 1)
            values[key.strip()] = value.strip()
    return values


def data_track(image):
    """The file a disc image's first (data) track is in: of a .cue, the first FILE it names."""
    kind = image.suffix.lower()
    if kind == ".cue":
        try:
            text = image.read_text(encoding="utf-8", errors="replace")
        except OSError as error:
            raise WrongInput(f"The .cue file could not be read: {error.strerror or error}") from error
        name = mode = None
        for line in text.splitlines():
            if name is None:
                found = re.match(r'\s*FILE\s+(?:"([^"]+)"|(\S+))', line, re.IGNORECASE)
                if found:
                    name = found.group(1) or found.group(2)
            elif mode is None:
                found = re.match(r"\s*TRACK\s+\d+\s+(\S+)", line, re.IGNORECASE)
                if found:
                    mode = found.group(1).upper()
        if name is None or mode is None:
            raise WrongInput("That .cue file names no track.")
        if mode == "AUDIO":
            raise WrongInput("That .cue file's first track is sound, not data: it is not a Sega Saturn game disc.")
        track = image.parent / name
        if not track.is_file():
            raise WrongInput(f"The .cue file's first track ({name}) is not next to it.")
        return track
    if kind in (".bin", ".iso", ".img"):
        return image
    if kind == ".chd":
        raise WrongInput("A .chd image cannot be checked by this setup yet. Choose the disc's .cue file (with its .bin files).")
    raise WrongInput("That is not a disc image. Choose the disc's .cue file (with its .bin files), or an .iso.")


def reaches_programs(path):
    """Whether a program that is not a Unicode program gets this path as it is. The game is such a program: Windows
    hands it its arguments in this PC's code page, and a letter that code page lacks does not arrive. (On Linux a
    path is bytes, and arrives as it is.)"""
    if os.name != "nt":
        return True
    try:
        str(path).encode("mbcs")
    except UnicodeEncodeError:
        return False
    return True


def for_game(image):
    """The disc image's path as the game can be given it: as it is, or by its folder's short name where the path has
    letters this PC's code page lacks and the drive keeps short names. None if neither will do."""
    if os.name != "nt" or reaches_programs(image):
        return image
    import ctypes  # (Windows only, and only here)

    buffer = ctypes.create_unicode_buffer(32768)
    for whole in (False, True):  # (the file keeps its own name if it can, for the ending the game knows it by)
        length = ctypes.windll.kernel32.GetShortPathNameW(str(image if whole else image.parent), buffer, len(buffer))
        if 0 < length < len(buffer):
            brief = Path(buffer.value) if whole else Path(buffer.value) / image.name
            if reaches_programs(brief):
                return brief
    return None


def check_disc(image, cfg):
    """Reads the disc's header (its first 256 bytes of data) and refuses anything but the release in game.cfg."""
    if not image.is_file():
        raise WrongInput(f"That file could not be opened: {image.name}")
    track = data_track(image)
    try:
        with track.open("rb") as stream:
            start = stream.read(16 + 256)
    except OSError as error:
        raise WrongInput(f"The disc image could not be read: {error.strerror or error}") from error
    header = start[16:] if start[:12] == SYNC else start[:256]
    if header[:16] != b"SEGA SEGASATURN ":
        raise WrongInput("That is not a Sega Saturn disc.")

    def field(at, size):
        return header[at:at + size].decode("ascii", "replace").strip()

    product, version, title = field(0x20, 10), field(0x2A, 6), field(0x60, 112)
    name = cfg["disc_name"]
    if product != cfg["disc_product"]:
        raise WrongInput(f"That disc is a different game or release ({title or product}), not {name} ({cfg['disc_product']}).")
    if version != cfg["disc_version"]:
        raise WrongInput(f"That is {name} in another version ({version}) than the one this port is made from ({cfg['disc_version']}).")
    return product, version


def build_folder(region):
    """Where the game is built; the folder is deleted afterwards. On Windows, where a path is limited to 259
    characters and the build's own paths go some 120 deeper than the folder it is in, that is a folder in Windows'
    temporary folder, mm8-<8 digits of the build folder's path> (MM8_BUILD_TEMP names another place for it; the
    digits keep apart the builds of launchers in different folders). It is the build folder's own build\\ if that
    is no deeper, or if the game could not be handed the temporary folder's path (reaches_programs), and on Linux,
    which has no such limit."""
    here = region / "build"
    if os.name != "nt":
        return here
    digits = hashlib.sha256(os.path.normcase(str(region)).encode("utf-8")).hexdigest()[:8]
    short = Path(os.environ.get("MM8_BUILD_TEMP") or tempfile.gettempdir()).resolve() / f"mm8-{digits}"
    return short if reaches_programs(short) and len(str(short)) < len(str(here)) else here


@contextmanager
def cleared(folder):
    """Deletes the folder when the block ends, however it ends. Windows may still hold a file of a program that
    has just stopped, so it tries again for a few seconds; a folder that won't go is left for the next setup,
    which clears it before building there."""
    try:
        yield
    finally:
        for attempt in range(10):
            try:
                if folder.exists():
                    shutil.rmtree(folder)
                break
            except OSError:
                if attempt < 9:
                    time.sleep(0.5)


def any_length(path):
    """The folder in the form Windows takes at any length: the shaders' files are up to 113 characters deeper than
    the game, which is past Windows' 259 in a folder that is itself deep. Elsewhere, and on a network share, as it is."""
    text = str(path)
    return Path("\\\\?\\" + text) if os.name == "nt" and re.match(r"[A-Za-z]:\\", text) else path


def fetch_shader_files(folder):
    """The shader files' archive, put in `folder` and checked: taken from the folder MM8_TOOL_ARCHIVES names, as the
    build tools are (scripts/prepare_windows.ps1, scripts/prepare_linux.sh), or else downloaded by the build tools'
    CMake, as the toolkit's build downloads its sources."""
    archive = folder / SHADER_FILES
    given = os.environ.get("MM8_TOOL_ARCHIVES")
    if given:
        try:
            shutil.copyfile(Path(given) / SHADER_FILES, archive)
        except OSError as error:
            raise ValueError(f"{SHADER_FILES} is not in MM8_TOOL_ARCHIVES ({given}).") from error
    else:
        script = folder / "fetch.cmake"
        script.write_text('file(DOWNLOAD "${FROM}" "${TO}" STATUS status INACTIVITY_TIMEOUT 60 TLS_VERIFY ON)\n'
                          'list(GET status 0 code)\nlist(GET status 1 why)\n'
                          'if(NOT code EQUAL 0)\n  message(FATAL_ERROR "${why}")\nendif()\n', encoding="utf-8")
        for attempt in range(3):
            fetched = subprocess.run(["cmake", f"-DFROM={SHADER_FILES_URL}", f"-DTO={archive.as_posix()}", "-P", str(script)],
                                     capture_output=True, encoding="utf-8", errors="replace")
            if fetched.returncode == 0 and archive.is_file():
                break
            if attempt < 2:
                time.sleep(3)
        else:
            why = [line.strip() for line in fetched.stderr.splitlines() if line.strip()]
            raise ValueError(f"The shader files could not be downloaded ({why[-1].strip(chr(34)) if why else 'no reason given'}). "
                             "Check the network and run the setup again.")
    with archive.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != SHADER_FILES_SHA256:
            raise ValueError(f"SHA-256 mismatch for {SHADER_FILES}. Run the setup again for a fresh copy.")
    return archive


def install_shader_files(archive, folder):
    """Puts in `folder`, the game's, what this system uses of the archive: its librashader, shaders/ and Notices/.
    Then opens the library as the game will and asks which version of its interface it is: the game takes one only."""
    own = "windows-x64/" if os.name == "nt" else "linux-x64/"
    folder = any_length(folder)
    with zipfile.ZipFile(archive) as packed:
        for item in packed.infolist():
            name = item.filename
            if item.is_dir() or not name.startswith((own, "shaders/", "Notices/")):
                continue
            parts = PurePosixPath(name[len(own):] if name.startswith(own) else name).parts
            if not parts or any(not re.fullmatch(r"[A-Za-z0-9._+-]+", part) or part.strip(".") == "" for part in parts):
                raise ValueError(f"{SHADER_FILES} holds a file whose name this setup does not take: {name}")
            target = folder.joinpath(*parts)
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(packed.read(item))
    library = folder / SHADER_LIBRARY
    header = (ROOT / "satrecomp" / "port" / "librashader.h").read_text(encoding="utf-8")
    wanted = int(re.search(r"^#define LIBRASHADER_CURRENT_ABI (\d+)$", header, re.MULTILINE).group(1))
    import ctypes  # (only here)

    try:
        opened = ctypes.CDLL(str(library))
        opened.libra_instance_abi_version.restype = ctypes.c_size_t
        version = opened.libra_instance_abi_version()
    except (OSError, AttributeError) as error:
        raise ValueError(f"The shader library ({SHADER_LIBRARY}) does not open on this PC: {error}") from error
    if version != wanted:
        raise ValueError(f"The shader library ({SHADER_LIBRARY}) is interface version {version}, and the game is made for {wanted}.")


def source_id():
    """A hash of everything in SOURCES, by name and content."""
    digest = hashlib.sha256()
    for entry in SOURCES:
        path = ROOT / entry
        files = sorted(p for p in path.rglob("*") if p.is_file()) if path.is_dir() else [path]
        for file in files:
            digest.update(file.relative_to(ROOT).as_posix().encode())
            digest.update(b"\0")
            digest.update(hashlib.sha256(file.read_bytes()).digest())
    return digest.hexdigest()


@contextmanager
def exclusive(path):
    busy = "Another setup is using this build folder. Wait for it to finish."
    if os.name != "nt":
        import fcntl
        with path.open("a+b") as lock:
            try:
                fcntl.flock(lock.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
            except OSError as exc:
                raise ValueError(busy) from exc
            try:
                yield
            finally:
                fcntl.flock(lock.fileno(), fcntl.LOCK_UN)
        return
    import msvcrt
    with path.open("a+b") as lock:
        if not lock.tell():
            lock.write(b"0")
            lock.flush()
        lock.seek(0)
        try:
            msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
        except OSError as exc:
            raise ValueError(busy) from exc
        try:
            yield
        finally:
            lock.seek(0)
            msvcrt.locking(lock.fileno(), msvcrt.LK_UNLCK, 1)


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--game", type=Path, required=True, help="your Mega Man 8 (USA) Saturn disc image: its .cue file, or an .iso")
    parser.add_argument("--build-root", type=Path, required=True, help="the folder everything made from the disc is kept in")
    parser.add_argument("--jobs", type=int, default=min(os.cpu_count() or 1, 16))
    parser.add_argument("--rebuild", action="store_true", help="build again, even if a finished build is there")
    parser.add_argument("--managed", action="store_true", help=argparse.SUPPRESS)  # (progress lines for a launcher)
    args = parser.parse_args()

    def say(text):
        print(text, flush=True)

    reached = [0.0]

    def progress(fraction, label):
        # (never backwards, should a tool's count of its own steps grow as it goes)
        reached[0] = max(reached[0], min(1.0, fraction))
        say(f"progress {reached[0]:.3f} {label}" if args.managed else f"{label} ...")

    def finished(label):
        say(f"progress 1.000 {label}" if args.managed else label)

    def run(command, label=None, low=0.0, high=0.0, cwd=ROOT):
        """Runs a tool with its output passed on; ninja's [done/total] lines become progress when managed."""
        tool = subprocess.Popen([str(part) for part in command], cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                encoding="utf-8", errors="replace")
        for line in tool.stdout:
            line = line.rstrip()
            step = re.match(r"\[(\d+)/(\d+)\]", line) if label else None
            if step and ("Re-checking" in line or "Re-running" in line):
                continue  # (ninja looking at its own build files: not a step of the build)
            if step and args.managed:
                done, total = int(step.group(1)), max(1, int(step.group(2)))
                progress(low + (high - low) * done / total, f"{label} ({done} of {total})")
            elif line:
                say(line)
        if tool.wait() != 0:
            hint = " If this folder's path is long, set the game up in a folder nearer the drive's root." if os.name == "nt" else ""
            raise ValueError(f"{Path(str(command[0])).name} stopped with code {tool.returncode}.{hint}")

    try:
        windows = os.name == "nt"
        if (not windows and not sys.platform.startswith("linux")) or platform.machine().lower() not in {"amd64", "x86_64"} \
                or sys.maxsize <= 2**32:
            raise ValueError("This setup is for 64-bit x64 Windows or Linux.")
        prepare = "scripts\\prepare_windows.ps1" if windows else "scripts/prepare_linux.sh"
        if sys.version_info < (3, 11):
            raise ValueError(f"Python 3.11 or newer is needed ({prepare} brings its own).")
        if args.jobs < 1:
            raise ValueError("--jobs must be positive")
        for tool in ("cmake", "ninja", "clang++"):
            if not shutil.which(tool):
                raise ValueError(f"{tool} is not on PATH. Start the setup through {prepare}, which brings the build tools.")
        os.environ["PYTHONDONTWRITEBYTECODE"] = "1"
        os.environ["PYTHONUTF8"] = "1"
        os.environ.setdefault("CMAKE_BUILD_PARALLEL_LEVEL", str(args.jobs))
        # (the recordings are played as the Saturn disc alone has them, whatever the player has set up for playing)
        for name in ("MM8_DISCS", "MM8_PSX_DISC", "MM8_VOICE_DISC"):
            os.environ.pop(name, None)

        cfg = game_cfg()
        progress(0.01, "Checking your disc")
        image = args.game.resolve()
        product, version = check_disc(image, cfg)
        say(f"Identified {cfg['disc_name']}: {product} {version}")
        plain = "this PC's language setting for older programs does not have"
        image = for_game(image)
        if image is None or not reaches_programs(data_track(image)):
            raise WrongInput(f"Its name or its folder's has letters that {plain}. Move it to a folder with a plain name.")

        region = args.build_root.resolve() / product
        if not reaches_programs(region):
            raise ValueError(f"This folder's path has letters that {plain}. Put the launcher in a folder with a plain name, "
                             "such as C:\\Games\\Mega Man 8.")
        region.mkdir(parents=True, exist_ok=True)
        program = f"{GAME}.exe" if windows else GAME
        exe = region / "native" / program  # (the game, when it is built: all that is kept of the build)
        scratch = build_folder(region)
        work, native = scratch / "work", scratch / "native"
        gen, blocks = work / "gen", work / "blocks.txt"
        built = native / program
        with exclusive(region / "build.lock"), cleared(scratch):
            marker, stamp = region / "ready", region / "verified-input.json"
            # (the build is the same for every copy of this release of the disc, wherever the copy is kept)
            now = {"sources": source_id(), "disc": [product, version]}
            try:
                before = json.loads(stamp.read_text(encoding="utf-8")) if stamp.is_file() else None
            except ValueError:
                before = None
            if not args.rebuild and before == now and marker.is_file() and exe.is_file() and (exe.parent / SHADER_LIBRARY).is_file():
                finished("Already built")
                return 0
            # (a build from other sources is not built upon, and must not look finished)
            if before != now:
                marker.unlink(missing_ok=True)
                stamp.unlink(missing_ok=True)
            if scratch.exists():
                shutil.rmtree(scratch)
            gen.mkdir(parents=True)
            # (first, and before a build from these sources is taken away: if they cannot be had, it stays as it was)
            progress(0.02, f"Getting the shader files ({SHADER_FILES_MB} MB)")
            shader_files = fetch_shader_files(scratch)
            # (a setup that is cut short must never look finished)
            marker.unlink(missing_ok=True)
            stamp.unlink(missing_ok=True)
            # (with a build of before v0.1.8, made in this folder itself: its work/ and the whole of native/)
            for folder in (region / "work", region / "native"):
                if folder.exists():
                    shutil.rmtree(any_length(folder))

            python = sys.executable
            toolkit = ROOT / "satrecomp"

            def generate():
                run([python, toolkit / "tools/gamecfg.py", "--header", gen / "game_info.h", GAME])
                if blocks.is_file():
                    stops = subprocess.run([python, str(toolkit / "tools/gamecfg.py"), "sync_points", GAME], cwd=ROOT,
                                           check=True, capture_output=True, text=True).stdout.strip()
                    run([python, toolkit / "tools/recomp.py", "--blocks", blocks, "--ops", toolkit / "machine/sh2_ops.h",
                         "--out", gen, "--stops", stops, *GEN_REGIONS])

            def build(label, low, high):
                run(["cmake", "-S", toolkit, "-B", native, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release", f"-DGAME={GAME}",
                     f"-DGAME_DIR={(ROOT / 'games' / GAME).as_posix()}", f"-DWORK_DIR={work.as_posix()}",
                     "-DSATRECOMP_REFERENCE=OFF", "-DCMAKE_CXX_SCAN_FOR_MODULES=OFF", *LINK])  # (no modules; Linux's pack has no scanner)
                run(["ninja", "-C", native, "-j", str(args.jobs), GAME], label, low, high)
                if not built.is_file():
                    raise ValueError("The build left no program.")

            progress(0.03, "Preparing the build")
            generate()
            build("Building the game", 0.06, 0.40)
            for number, (name, frames) in enumerate(RECORDINGS):
                progress(0.40 + 0.08 * number, f"Finding the game's code on your disc ({number + 1} of {len(RECORDINGS)})")
                run([built, "--disc", image, "--record-blocks", blocks, "--headless", "--frames", str(frames), "--movie",
                     ROOT / "games" / GAME / "movies" / name], cwd=scratch)
            if not blocks.is_file() or blocks.stat().st_size == 0:
                raise ValueError("No code of the game was found: the game did not start from this disc image.")
            progress(0.56, "Translating the game's code")
            generate()
            build("Building the game with its code translated", 0.58, 0.95)

            # (the program is all of the build that is kept: it is linked with no libraries but the system's. The
            # rest is deleted with the folder it was made in, when this block ends)
            exe.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(built, exe)
            install_shader_files(shader_files, exe.parent)
            say(f"The Scaling filter's shaders: {SHADER_LIBRARY} and shaders beside the game")

            progress(0.96, "Starting the game once, with no window")
            name = RECORDINGS[0][0]
            test = subprocess.run([str(exe), "--disc", str(image), "--headless", "--frames", str(SMOKE_FRAMES), "--stats",
                                   "--movie", str(ROOT / "games" / GAME / "movies" / name)], cwd=region,
                                  capture_output=True, encoding="utf-8", errors="replace")
            runs = re.search(r"block runs: recompiled (\d+) \(([\d.]+)%\), interpreted (\d+)", test.stdout + test.stderr)
            if test.returncode != 0 or not runs or int(runs.group(1)) == 0:
                for line in (test.stdout + test.stderr).splitlines()[-8:]:
                    say(line)
                raise ValueError(f"The game that was built did not run its first {SMOKE_FRAMES} frames on translated code.")
            say(f"The first {SMOKE_FRAMES} frames ran: {runs.group(2)}% of the game's code translated, {runs.group(3)} blocks interpreted")

            pending = region / "ready.tmp"
            pending.write_text(f"{product} {version}\n", encoding="utf-8")
            stamp.write_text(json.dumps(now), encoding="utf-8")
            pending.replace(marker)
            finished("Ready to play")
            say(f"The game: {exe}")
            return 0
    except WrongInput as error:
        say(f"wrong-input game {error}" if args.managed else f"Setup: {error}")
        return 2
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
        say(f"Setup: {error}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
