#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the Windows launcher: one program that carries the port's sources and builds the game from a disc.

    python launcher/package.py                (with the build tools on PATH: clang++, windres, zlib)

What goes into the program is the files git tracks here (as they are in the working tree) that a
player's build or the Read me button needs: scripts/, tools/dev.py, games/, satrecomp/ (without its
Android part), launcher/, docs/ and the documents at the top. Nothing made from a game can be among
them: git ignores those, tools/audit.sh checks the tracked files, and this script refuses the file
types again. The result is written to dist/<version>-<sixteen digits of the sources' hash>/: the
program, and for RecompLauncher a zip of it with recomplauncher.json beside it (docs/LAUNCHER.md).

The packaging steps (a zip of sources as a resource, checked again in the linked program) follow
those of Command Mission Recomp (github.com/desmou/MMXCMRecomp, GPL-3.0-only), by the same
maintainer.
"""
import argparse
import base64
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import struct
import subprocess
import sys
import tempfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path[:0] = [str(ROOT / "launcher"), str(ROOT / "scripts")]
import launcher_icon  # noqa: E402
import build_windows  # noqa: E402  (what a player's build is made from: SOURCES)

WINDOWS_EXE = "Mega-Man-8-Recomp-Windows-x64.exe"
PROFILE = "recomplauncher.json"  # (what RecompLauncher reads: it goes beside the program in the release zip)
FOLDERS = ("scripts/", "games/", "satrecomp/", "launcher/", "docs/")
FILES = {"tools/dev.py", "README.md", "LICENSE", "THIRD_PARTY_NOTICES.md", "CHANGELOG.md", "CONTRIBUTING.md", "VERSION"}
LEFT_OUT = ("satrecomp/android/",)
# Never in a launcher, whatever git tracks: disc images, saves, memory and block dumps, archives, programs
REFUSED = {".cue", ".bin", ".iso", ".chd", ".img", ".ccd", ".mds", ".mdf", ".sav", ".bkr", ".srm", ".state", ".zip", ".7z",
           ".rar", ".exe", ".dll", ".o", ".obj", ".a"}
LAUNCHER_SOURCES = ("LauncherWin.cpp", "LauncherView.cpp", "LauncherView.h", "WindowsBundle.cpp", "WindowsBundle.h",
                    "WindowsInstall.cpp", "WindowsInstall.h", "WindowsUpdates.cpp", "WindowsUpdates.h")
# The game's disc reader, which the launcher tells the player's other discs apart with (LauncherWin.cpp: identify)
SHARED_SOURCES = ("games/megaman8/src/psx_movie.cpp", "games/megaman8/src/psx_movie.h")
# The launcher's own updates (launcher/WindowsUpdates.cpp): WinSparkle, pinned as Command Mission Recomp pins it, and
# the feed each release carries (launcher/appcast.py), checked with the public key in launcher/update-key.pub. Without
# that file the launcher is built without updates.
WINSPARKLE = ("https://github.com/vslavik/winsparkle/releases/download/v0.9.4/WinSparkle-0.9.4.zip",
              "6037df37fc263bd1650a1c4949681a9d40ffe991d01f35892a406cb5d103c976", "WinSparkle-0.9.4/")
FEED = "https://github.com/desmou/MM8Recomp/releases/latest/download/appcast.xml"
UPDATE_KEY = "launcher/update-key.pub"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def carried(name):
    return (name in FILES or name.startswith(FOLDERS)) and not name.startswith(LEFT_OUT)


def sources(root):
    """The files a launcher carries, by name: git's list of this tree, or of a source archive every file there."""
    if (root / ".git").exists():
        listed = subprocess.check_output(["git", "-C", str(root), "ls-files", "-z"]).split(b"\0")
        names = sorted(os.fsdecode(name) for name in listed if name)
    else:
        names = sorted(path.relative_to(root).as_posix() for path in root.rglob("*") if path.is_file())
    found = {}
    for name in names:
        if not carried(name):
            continue
        path = PurePosixPath(name)
        if not re.fullmatch(r"[A-Za-z0-9._/+-]+", name) or ".." in path.parts or path.suffix.lower() in REFUSED:
            raise ValueError(f"Not a file for a launcher: {name}")
        file = root / name
        if file.is_symlink() or not file.is_file():
            raise ValueError(f"Expected a regular file: {name}")
        data = file.read_bytes()
        if len(data) > 2 << 20:
            raise ValueError(f"Too large for a source file: {name}")
        found[name] = data
    for needed in ("scripts/build_windows.py", "scripts/prepare_windows.ps1", "tools/dev.py", "satrecomp/COMMIT",
                   f"games/{build_windows.GAME}/game.cfg", "README.md", "LICENSE", "VERSION",
                   *("launcher/" + name for name in LAUNCHER_SOURCES), *SHARED_SOURCES):
        if needed not in found:
            raise ValueError(f"Missing from the sources (is it tracked by git?): {needed}")
    return found


def runtime_revision(source):
    """Names what a player's build is made from: with any of it changed, the launcher builds the game again."""
    def input_of_a_build(name):
        return name == "scripts/prepare_windows.ps1" or any(
            name == entry or name.startswith(entry + "/") for entry in build_windows.SOURCES)
    digest = hashlib.sha256()
    for name in sorted(n for n in source if input_of_a_build(n)):
        digest.update(name.encode() + b"\0" + hashlib.sha256(source[name]).digest())
    return digest.hexdigest()[:16]


def game_cfg(source):
    values = {}
    for raw in source[f"games/{build_windows.GAME}/game.cfg"].decode("utf-8").splitlines():
        line = raw.split("#", 1)[0]
        if "=" in line:
            key, value = line.split("=", 1)
            values[key.strip()] = value.strip()
    return values


def check_windows_launcher(binary):
    if binary[:2] != b"MZ" or len(binary) < 64:
        raise ValueError("Expected a Windows executable")
    pe = struct.unpack_from("<I", binary, 60)[0]
    if (len(binary) < pe + 94 or binary[pe:pe+4] != b"PE\0\0"
            or struct.unpack_from("<H", binary, pe + 4)[0] != 0x8664
            or struct.unpack_from("<H", binary, pe + 24)[0] != 0x20b
            or struct.unpack_from("<H", binary, pe + 92)[0] != 2):
        raise ValueError("Expected a 64-bit x86 Windows GUI launcher")


def windows_resources(binary, resource_type=10):
    """Read a numbered resource type directly from the x64 PE (10 selects RCDATA)."""
    check_windows_launcher(binary)
    pe = struct.unpack_from("<I", binary, 60)[0]
    sections = struct.unpack_from("<H", binary, pe + 6)[0]
    optional_size = struct.unpack_from("<H", binary, pe + 20)[0]
    table_rva, table_size = struct.unpack_from("<II", binary, pe + 24 + 128)

    def file_offset(rva, size):
        for i in range(sections):
            header = pe + 24 + optional_size + 40 * i
            address, raw_size, offset = struct.unpack_from("<III", binary, header + 12)
            delta = rva - address
            if 0 <= delta <= raw_size - size and offset + delta + size <= len(binary):
                return offset + delta
        raise ValueError("Invalid PE resource address")
    base = file_offset(table_rva, table_size)

    def children(offset):
        if not 0 <= offset <= table_size - 16:
            raise ValueError("Invalid PE resource directory")
        named, ids = struct.unpack_from("<HH", binary, base + offset + 12)
        first = offset + 16
        if first + 8 * (named + ids) > table_size:
            raise ValueError("Invalid PE resource count")
        return dict(struct.iter_unpack("<II", binary[base + first:base + first + 8 * (named + ids)]))
    subtree = 1 << 31
    root = children(0).get(resource_type, 0)
    if not root & subtree:
        raise ValueError("Missing launcher resource directory")
    result = {}
    for key, entry in children(root ^ subtree).items():
        if not entry & subtree:
            raise ValueError("Invalid launcher resource")
        leaves = list(children(entry ^ subtree).values())
        if len(leaves) != 1 or leaves[0] > table_size - 16:
            raise ValueError("Invalid launcher resource variant")
        rva, size = struct.unpack_from("<II", binary, base + leaves[0])
        start = file_offset(rva, size)
        result[key] = binary[start:start + size]
    return result


def launcher_profile(root, source):
    """recomplauncher.json, refused if it no longer names this program or the folder this build is made in."""
    data = (root / PROFILE).read_bytes()
    profile = json.loads(data)
    region = "{data}/Installations/" + runtime_revision(source) + "/" + game_cfg(source)["disc_product"] + "/"
    done = [region + "ready", region + f"native/{build_windows.GAME}.exe"]
    if (profile["start"]["program"] != [WINDOWS_EXE] or profile["prepare"]["program"] != [WINDOWS_EXE]
            or profile["prepare"]["done"] != done):
        raise ValueError(f"{PROFILE} is behind this build: its start and prepare program must be {WINDOWS_EXE}, "
                         f"and its prepare.done {json.dumps(done)}")
    return data


def write_archive(target, files):
    """A zip that is the same bytes for the same files: sorted, one fixed date, nothing after its last record."""
    with zipfile.ZipFile(target, "x") as archive:
        for name, data in sorted(files.items()):
            item = zipfile.ZipInfo(name, (2000, 1, 1, 0, 0, 0))
            item.create_system = 3
            item.external_attr = (stat.S_IFREG | 0o644) << 16
            item.compress_type = zipfile.ZIP_DEFLATED
            archive.writestr(item, data)
    with zipfile.ZipFile(target) as archive:
        if sorted(archive.namelist()) != sorted(files):
            raise ValueError("Archive contents differ from the file list")
        for name, data in files.items():
            if archive.read(name) != data:
                raise ValueError(f"Archive verification failed: {name}")


def tools(given):
    """The C++ compiler, its resource compiler, and where zlib is."""
    pack = os.environ.get("RETCOMM_TOOLCHAIN_DIR")
    cxx = given or shutil.which("clang++") or (pack and str(Path(pack) / "bin/clang++.exe"))
    if not cxx or not Path(cxx).is_file():
        raise ValueError("No clang++: put the build tools on PATH (the cmake-clang-v1 pack's env script), or give --cxx")
    cxx = Path(cxx)
    for name in ("x86_64-w64-mingw32-windres", "llvm-windres", "windres"):
        windres = shutil.which(name, path=str(cxx.parent)) or shutil.which(name)
        if windres:
            break
    else:
        raise ValueError("No windres beside the compiler: use an LLVM-MinGW toolchain")
    zlib = os.environ.get("ZLIB_ROOT") or (pack and str(Path(pack) / "deps"))
    if zlib and (Path(zlib) / "lib/libz.a").is_file():
        return cxx, Path(windres), [f"-I{Path(zlib) / 'include'}"], [str(Path(zlib) / "lib/libz.a")]
    return cxx, Path(windres), [], ["-lz"]


def winsparkle():
    """The pinned WinSparkle archive, downloaded once into a cache and checked against its SHA-256 every time."""
    url, digest, _ = WINSPARKLE
    cache = Path(os.environ.get("MM8_UPDATE_TOOLS") or Path.home() / ".cache/mega-man-8-recomp/update-tools")
    path = cache / url.rsplit("/", 1)[1]
    if not path.is_file():
        cache.mkdir(parents=True, exist_ok=True)
        pending = path.with_suffix(".part")
        with urllib.request.urlopen(url, timeout=90) as response, pending.open("wb") as out:
            shutil.copyfileobj(response, out)
        pending.replace(path)
    if sha(path.read_bytes()) != digest:
        raise ValueError(f"{path} is not the pinned WinSparkle (SHA-256 {digest}): delete it to download it again")
    return path


def build_number(version):
    """WinSparkle's version to compare: 0.1.2 is 102, 1.4.10 is 10410."""
    major, minor, patch = (int(n) for n in version.split("."))
    if minor > 99 or patch > 99:
        raise ValueError("VERSION: a minor or patch number over 99 does not fit the update feed's build number")
    return major * 10000 + minor * 100 + patch


def update_key(source, given):
    """The update feed's public key (base64 of 32 bytes), or none: a launcher without updates."""
    key = given if given is not None else source.get(UPDATE_KEY, b"").decode("ascii").strip()
    if key and len(base64.b64decode(key, validate=True)) != 32:
        raise ValueError(f"{UPDATE_KEY}: not the base64 of an Ed25519 public key")
    return key


def text(value):
    """A C++ wide string literal of a text."""
    return "L" + json.dumps(value, ensure_ascii=True)


def windows_launcher(source, work, cxx, key, feed):
    cxx, windres, zlib_include, zlib_library = tools(cxx)
    version = source["VERSION"].decode("ascii").strip()
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version):
        raise ValueError("VERSION must be three numbers, as in 0.1.0")
    cfg = game_cfg(source)
    for name in LAUNCHER_SOURCES:
        (work / name).write_bytes(source["launcher/" + name])
    for name in SHARED_SOURCES:
        (work / Path(name).name).write_bytes(source[name])
    support = work / "support.zip"
    write_archive(support, source)
    support_hash = sha(support.read_bytes())
    revision = runtime_revision(source)
    icon_file, icon_images = launcher_icon.windows_icon()
    (work / "launcher.ico").write_bytes(icon_file)
    _, _, top = WINSPARKLE
    with zipfile.ZipFile(winsparkle()) as archive:
        for name in ("include/winsparkle.h", "include/winsparkle-version.h", "x64/Release/WinSparkle.lib"):
            (work / Path(name).name).write_bytes(archive.read(top + name))
        updater = archive.read(top + "x64/Release/WinSparkle.dll")
        license_text = (b"WinSparkle (github.com/vslavik/winsparkle), the launcher's updater\r\n\r\n" + archive.read(top + "COPYING") +
                        b"\r\n\r\nIts expat library\r\n\r\n" + archive.read(top + "COPYING.expat"))
    (work / "WinSparkle.dll").write_bytes(updater)
    (work / "WinSparkle-license.txt").write_bytes(license_text)
    (work / "bundle.rc").write_text('1 ICON "launcher.ico"\n201 RCDATA "support.zip"\n202 RCDATA "WinSparkle.dll"\n'
                                    '203 RCDATA "WinSparkle-license.txt"\n', encoding="ascii")
    subprocess.run([str(windres), "-i", "bundle.rc", "-o", "bundle.o"], cwd=work, check=True)
    product = cfg["disc_product"]
    if not re.fullmatch(r"[A-Za-z0-9-]+", product):
        raise ValueError("game.cfg: disc_product is not a name for a folder")
    (work / "channel.h").write_text(
        f'// Written by launcher/package.py\n'
        f'#define MM8_VERSION_W L"{version}"\n'
        f'#define MM8_BUILD_W L"{build_number(version)}"\n'
        f'#define MM8_FEED {json.dumps(feed if key else "")}\n'
        f'#define MM8_KEY {json.dumps(key)}\n'
        f'#define MM8_SUPPORT_SHA_W L"{support_hash}"\n'
        f'#define MM8_RUNTIME_ID_W L"{revision}"\n'
        f'#define MM8_DISC_PRODUCT "{product}"\n'
        f'#define MM8_DISC_PRODUCT_W L"{product}"\n'
        f'#define MM8_DISC_NAME_W {text(cfg["disc_name"])}\n'
        f'#define MM8_DISCLAIMER_W {text(cfg["disclaimer"])}\n'
        f'#define MM8_GAME_EXE_W {text(cfg["id"] + ".exe")}\n', encoding="ascii")
    filename = "launcher.exe"
    subprocess.run([str(cxx), "-std=c++20", "-Os", "-static", "-s", "-municode", "-mwindows", "-Wall", "-Wextra",
                    "-Wno-missing-field-initializers",
                    "-finput-charset=UTF-8", "-Wl,--no-insert-timestamp", "-Wl,--build-id=none", "-I.", *zlib_include,
                    "LauncherWin.cpp", "LauncherView.cpp", "WindowsBundle.cpp", "WindowsInstall.cpp", "WindowsUpdates.cpp",
                    "psx_movie.cpp", "bundle.o", "-o", filename, *zlib_library, "-Wl,--delayload=WinSparkle.dll", "WinSparkle.lib", "-ldelayimp",
                    "-lcomdlg32", "-lshell32", "-lgdi32", "-lgdiplus", "-lcomctl32", "-ldwmapi", "-luxtheme", "-luser32",
                    "-ladvapi32", "-lole32", "-luuid", "-lshlwapi"], cwd=work, check=True)
    binary = (work / filename).read_bytes()
    if sorted(windows_resources(binary, 3).values()) != sorted(icon_images.values()):
        raise ValueError("The linked icon differs from the one drawn")
    if windows_resources(binary) != {201: support.read_bytes(), 202: updater, 203: license_text}:
        raise ValueError("The linked sources or updater differ from the ones packed")
    return binary, version, support_hash, revision


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--cxx", help="the x64 LLVM-MinGW clang++ (default: the one on PATH)")
    parser.add_argument("--output", type=Path, default=ROOT / "dist")
    parser.add_argument("--check", action="store_true", help="list what a launcher would carry, and build nothing")
    parser.add_argument("--public-key", help=f"the update feed's public key, for a test (default: {UPDATE_KEY})")
    parser.add_argument("--feed", default=FEED, help="the update feed's address, for a test (default: the latest release's)")
    args = parser.parse_args()
    source = sources(ROOT)
    profile = launcher_profile(ROOT, source)
    if args.check:
        print(f"{len(source)} source files, {sum(map(len, source.values())) / 1e6:.1f} MB; a build is named {runtime_revision(source)}")
        return
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".pack-", dir=out) as tmp:
        work = Path(tmp)
        key = update_key(source, args.public_key)
        if not (args.feed.startswith("https://") or args.feed.startswith("http://127.0.0.1:")):
            raise ValueError("--feed: an https:// address, or http://127.0.0.1 for a test")
        binary, version, support_hash, revision = windows_launcher(source, work, args.cxx, key, args.feed)
        destination = out / f"{version}-{support_hash[:16]}"
        if destination.exists():
            shutil.rmtree(destination)
        result = work / "result"
        result.mkdir()
        (result / WINDOWS_EXE).write_bytes(binary)
        catalog_zip = f"Mega-Man-8-Recomp-v{version}-Windows-x64.zip"
        write_archive(result / catalog_zip, {WINDOWS_EXE: binary, PROFILE: profile})
        (result / "SHA256SUMS").write_bytes(
            f"{sha(binary)}  {WINDOWS_EXE}\n{sha((result / catalog_zip).read_bytes())}  {catalog_zip}\n".encode("ascii"))
        result.rename(destination)
    print(f"{destination / WINDOWS_EXE}")
    print(f"{len(binary) / 1e6:.1f} MB, {len(source)} source files in it; version {version}, builds named {revision}; "
          + (f"updates from {args.feed}" if key else f"no updates (no {UPDATE_KEY})"))


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        sys.exit(f"package: {exc}")
