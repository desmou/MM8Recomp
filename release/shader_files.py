#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Makes the shader files a player's setup puts beside the game (scripts/build_game.py: SHADER_FILES).

The Scaling filter's shaders are drawn by librashader (satrecomp/port/shading.h), a library the game opens beside
itself, from RetroArch's presets in a shaders folder there. Neither can be made on a player's PC with the build
tools a setup brings (librashader is written in Rust), so both are made here, once, and published as one archive
that every setup downloads and checks against the SHA-256 in scripts/build_game.py:

    windows-x64/librashader.dll   librashader's C API with its OpenGL runtime alone, for Windows x64
    linux-x64/librashader.so      the same for Linux x64, for the C library the game itself is built for
    shaders/                      the presets the Scaling filter names, with every file they use
                                  (satrecomp/tools/shaders.py, from RetroArch's slang-shaders)
    Notices/                      what all of it is made from and how, and its licenses

Both sources are the versions the toolkit names, with its checksums (satrecomp/tools/librashader.sh).

  1. On each system, its library. cargo (rustup's) must be on PATH; on Windows, MinGW-w64's gcc too
     (x86_64-w64-mingw32-gcc, as MSYS2's MINGW64 has it); on Linux, --tools names the build-tool pack a setup
     uses, whose compiler and system root the library is built with:
         python release/shader_files.py library --work WORK --out WORK/windows-x64
         python3 release/shader_files.py library --work WORK --out WORK/linux-x64 --tools PACK
  2. On either, the archive from the two:
         python release/shader_files.py archive --work WORK --windows WORK/windows-x64 --linux WORK/linux-x64 \\
             --output OUT
     It prints the archive's name, size and SHA-256, which scripts/build_game.py is given.

WORK is a folder outside the repository, with a short path that has no spaces. The sources are downloaded into it, each
checked against its checksum. A library is refused if it needs a library that its system does not have of its
own, if it does not load, if it is not the version the game was made for, or if a path of the PC it was built on
is left in it.
"""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tarfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parent.parent
TOOLKIT = ROOT / "satrecomp"
LIBRARIES = {"windows-x64": "librashader.dll", "linux-x64": "librashader.so"}
BUILD = ["cargo", "build", "--release", "--locked", "-p", "librashader-capi", "--lib", "--no-default-features",
         "--features", "runtime-opengl"]
# (MinGW-w64's C++, thread and GCC runtimes linked in, so that the DLL needs only Windows' own. As one group: its
# C library and libmingwex name each other)
WINDOWS_LINK = ["-static", "-static-libgcc", "-static-libstdc++", "-Wl,--start-group", "-l:libstdc++.a",
                "-l:libwinpthread.a", "-lmingwex", "-lmsvcrt", "-lkernel32", "-Wl,--end-group"]
LINUX_LINK = ["-l:libstdc++.a"]  # (the C++ library linked in: the system's C library is all it needs)
WINDOWS_OWN = re.compile(r"(kernel32|ntdll|msvcrt|user32|shell32|userenv|ws2_32|ole32|oleaut32|advapi32|bcrypt|"
                         r"bcryptprimitives|api-ms-win-[a-z0-9-]+)\.dll", re.IGNORECASE)
LINUX_OWN = {"libc.so.6", "libm.so.6", "libgcc_s.so.1", "ld-linux-x86-64.so.2", "libdl.so.2", "libpthread.so.0",
             "librt.so.1"}
GLIBC = (2, 35)  # (the newest C library a library may ask for: Ubuntu 22.04's, as the Linux launcher's)
LICENSE_NAMES = ("LICENSE", "LICENCE", "COPYING", "NOTICE", "UNLICENSE", "COPYRIGHT")
STATED = re.compile(r"licen[sc]e|public domain|copyright|\(c\)|\bGPL\b|\bMIT\b", re.IGNORECASE)
ZIP_DATE = (1980, 1, 1, 0, 0, 0)


def stop(text):
    raise SystemExit(f"shader_files.py: {text}")


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def pins():
    """The versions and checksums the toolkit names."""
    text = (TOOLKIT / "tools/librashader.sh").read_text(encoding="utf-8")
    found = dict(re.findall(r"^(LIBRASHADER_VERSION|LIBRASHADER_SHA256|SLANG_SHADERS_COMMIT|SLANG_SHADERS_SHA256)=(\S+)$",
                            text, re.MULTILINE))
    if len(found) != 4:
        stop("satrecomp/tools/librashader.sh does not name both sources and their checksums")
    return found


def archive_name():
    text = (ROOT / "scripts/build_game.py").read_text(encoding="utf-8")
    found = re.search(r'^SHADER_FILES = "([A-Za-z0-9._-]+\.zip)"$', text, re.MULTILINE)
    if not found:
        stop("scripts/build_game.py names no SHADER_FILES")
    return found.group(1)


def game_abi():
    """The version of librashader's interface the game is compiled against."""
    text = (TOOLKIT / "port/librashader.h").read_text(encoding="utf-8")
    return int(re.search(r"^#define LIBRASHADER_CURRENT_ABI (\d+)$", text, re.MULTILINE).group(1))


def fetch(url, path, digest):
    if not path.is_file():
        print(f"downloading {url}", flush=True)
        part = path.with_name(path.name + ".part")
        request = urllib.request.Request(url, headers={"User-Agent": "shader-files"})
        with urllib.request.urlopen(request, timeout=120) as response, part.open("wb") as out:
            shutil.copyfileobj(response, out)
        part.replace(path)
    if sha256(path) != digest:
        stop(f"{path.name}: SHA-256 mismatch (delete it for a fresh copy)")


def unpack(archive, into):
    """A source archive unpacked into a folder of its own; returns its one top folder. On Windows, without the files
    whose paths would be longer than it takes (slang-shaders has some 200 characters deep; none is a preset's here,
    and shaders.py stops if a file it wants is missing)."""
    if not into.is_dir():
        if not hasattr(tarfile, "data_filter"):
            stop("this Python unpacks archives without checking them: use 3.10.12, 3.11.4 or newer")
        fresh = into.with_name(into.name + ".part")
        if fresh.exists():
            shutil.rmtree(fresh)
        fresh.mkdir(parents=True)
        room = 254 - len(str(fresh)) if os.name == "nt" else 4096
        with tarfile.open(archive) as tar:
            members = tar.getmembers()
            fitting = [member for member in members if len(member.name) < room]
            if len(fitting) < len(members):
                print(f"{archive.name}: {len(members) - len(fitting)} files with paths too long for Windows left packed", flush=True)
            tar.extractall(fresh, members=fitting, filter="data")
        fresh.rename(into)
    (top,) = [path for path in into.iterdir() if path.is_dir()]
    return top


def said(command, **more):
    """A tool's output; stops if it fails."""
    result = subprocess.run([str(part) for part in command], capture_output=True, encoding="utf-8", errors="replace", **more)
    if result.returncode != 0:
        stop(f"{Path(str(command[0])).name} failed:\n{result.stdout}{result.stderr}")
    return result.stdout


def tool(name):
    found = shutil.which(name)
    if not found:
        stop(f"{name} is not on PATH")
    return Path(found)


def elf_needs(data):
    """The libraries a 64-bit ELF library says it needs (its dynamic section's NEEDED entries)."""
    start, = struct.unpack_from("<Q", data, 0x20)
    size, count = struct.unpack_from("<HH", data, 0x36)
    # (each program header: its kind, flags, place in the file, address, physical address, size in the file)
    headers = [struct.unpack_from("<IIQQQQ", data, start + i * size) for i in range(count)]

    def in_file(address):
        return next(offset + address - at for kind, _, offset, at, _, length in headers if kind == 1 and at <= address < at + length)

    (_, _, dynamic, _, _, length), = [header for header in headers if header[0] == 2]
    entries = [struct.unpack_from("<QQ", data, dynamic + i) for i in range(0, length, 16)]
    names = in_file(next(value for tag, value in entries if tag == 5))
    return sorted(data[names + value:data.index(b"\0", names + value)].decode() for tag, value in entries if tag == 1)


def license_files(folder):
    """A crate's license files: at its top and, for the C++ a -sys crate carries, up to three folders down."""
    found = []
    for path in sorted(folder.rglob("*")):
        if (path.name.upper().startswith(LICENSE_NAMES) and len(path.relative_to(folder).parts) <= 4
                and path.is_file() and path.stat().st_size < 200_000):
            found.append(path)
    return found


def crates(source, target, env, name):
    """The crates linked into the library for this target, with the license each declares and the texts they carry."""
    meta = json.loads(said(["cargo", "metadata", "--format-version", "1", "--locked", "--filter-platform", target,
                            "--manifest-path", source / "librashader-capi/Cargo.toml", "--no-default-features",
                            "--features", "runtime-opengl"], env=env))
    packages = {package["id"]: package for package in meta["packages"]}
    nodes = {node["id"]: node for node in meta["resolve"]["nodes"]}
    linked, waiting = set(), [meta["resolve"]["root"]]
    while waiting:
        at = waiting.pop()
        if at in linked:
            continue
        linked.add(at)
        waiting += [dep["pkg"] for dep in nodes[at]["deps"] if any(kind["kind"] is None for kind in dep["dep_kinds"])]
    texts, rows = {}, []  # (each different text once: {text: [number, [where it is from]]})
    for package in sorted((packages[i] for i in linked), key=lambda p: (p["name"].lower(), p["version"])):
        label = f"{package['name']} {package['version']}"
        if package["source"] is None:  # (librashader's own: its two licenses are beside this file)
            rows.append(f"  {label}: {package['license']} (librashader's own: librashader-LICENSE.md, librashader-LICENSE-GPL.md)")
            continue
        numbers = []
        for path in license_files(Path(package["manifest_path"]).parent):
            text = "\n".join(line.rstrip() for line in path.read_text(encoding="utf-8", errors="replace").splitlines()).strip()
            if not text:
                continue
            entry = texts.setdefault(text, [len(texts) + 1, []])
            entry[1].append(f"{label} {path.relative_to(Path(package['manifest_path']).parent).as_posix()}")
            if entry[0] not in numbers:
                numbers.append(entry[0])
        carried = "texts " + ", ".join(map(str, numbers)) if numbers else "it carries no license text"
        rows.append(f"  {label}: {package['license'] or 'see its texts'} ({package.get('repository') or 'crates.io'}; {carried})")
    lines = [f"The Rust crates linked into {name}, from librashader's Cargo.lock (librashader-Cargo.lock), each with the",
             "license it declares. The license texts the crates carry follow the list, each different text once.", "", *rows]
    for text, (number, where) in texts.items():
        lines += ["", "=" * 100, f"Text {number}, of: " + "; ".join(where), "=" * 100, "", text]
    return "\n".join(lines) + "\n"


def library(args):
    windows = os.name == "nt"
    system = "windows-x64" if windows else "linux-x64"
    name = LIBRARIES[system]
    pin = pins()
    work, out = args.work.resolve(), args.out.resolve()
    home = Path.home()
    cargo_home = Path(os.environ.get("CARGO_HOME") or home / ".cargo").resolve()
    rustup_home = Path(os.environ.get("RUSTUP_HOME") or home / ".rustup").resolve()
    if any(re.search(r"\s", str(path)) for path in (work, cargo_home, rustup_home)):
        stop("WORK and Rust's folders must have no spaces in their paths")
    work.mkdir(parents=True, exist_ok=True)
    version = pin["LIBRASHADER_VERSION"]
    tarball = work / f"librashader-{version}.tar.gz"
    fetch(f"https://github.com/SnowflakePowered/librashader/archive/refs/tags/librashader-v{version}.tar.gz", tarball,
          pin["LIBRASHADER_SHA256"])
    source = unpack(tarball, work / f"librashader-{version}")

    # (the source paths the compilers keep in the library for its messages, as neutral ones: not this PC's)
    neutral = [(source, "/librashader"), (work, "/work"), (cargo_home, "/cargo"), (rustup_home, "/rustup"), (home, "/home")]
    flags = [f"--remap-path-prefix={path}={to}" for path, to in neutral]
    env = dict(os.environ, CARGO_TARGET_DIR=str(work / f"target-{system}"), CXXSTDLIB="")
    env["CFLAGS"] = env["CXXFLAGS"] = " ".join(f"-ffile-prefix-map={path}={to}" for path, to in neutral)
    for stale in ("RUSTFLAGS", "CARGO_BUILD_RUSTFLAGS"):
        env.pop(stale, None)
    if windows:
        gcc = tool("x86_64-w64-mingw32-gcc")
        target = "x86_64-pc-windows-gnu"
        env["CARGO_TARGET_X86_64_PC_WINDOWS_GNU_LINKER"] = gcc.name
        flags += [f"-Clink-arg={arg}" for arg in WINDOWS_LINK]
        command = BUILD + ["--target", target]
        built = work / f"target-{system}" / target / "release" / "librashader_capi.dll"
        strip, compiler = gcc.parent / "strip.exe", said([gcc, "--version"]).splitlines()[0]
    else:
        if not args.tools or not (args.tools / "bin/clang++").is_file():
            stop("--tools must name the Linux build-tool pack (scripts/prepare_linux.sh says where a setup keeps it)")
        pack = args.tools.resolve()
        target = "x86_64-unknown-linux-gnu"
        env.update(CC=str(pack / "bin/clang"), CXX=str(pack / "bin/clang++"), AR=str(pack / "bin/llvm-ar"),
                   CARGO_TARGET_X86_64_UNKNOWN_LINUX_GNU_LINKER=str(pack / "bin/clang"))
        flags += [f"-Clink-arg={arg}" for arg in LINUX_LINK]
        command = BUILD  # (for the system it runs on: build scripts are linked with the pack's compiler too)
        built = work / f"target-{system}" / "release" / "liblibrashader_capi.so"
        about = json.loads((pack / "retcomm-toolchain.json").read_text(encoding="utf-8"))
        strip = pack / "bin/llvm-strip"
        compiler = f"{said([pack / 'bin/clang', '--version']).splitlines()[0]} (cmake-clang-v1 {about.get('version')})"
    env["CARGO_ENCODED_RUSTFLAGS"] = "\x1f".join(flags)
    rustc = said(["rustc", "--version"], env=env).strip()
    print(f"building {name} with {rustc} and {compiler}", flush=True)
    if subprocess.run(command, cwd=source, env=env).returncode != 0:
        stop("cargo failed")

    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    made = out / name
    shutil.copyfile(built, made)
    said([strip, "--strip-unneeded", made])
    data = made.read_bytes()
    if windows:
        needs = sorted({dll.lower() for dll in re.findall(r"DLL Name: (\S+)", said([gcc.parent / "objdump.exe", "-p", made]))})
        other = [dll for dll in needs if not WINDOWS_OWN.fullmatch(dll)]
    else:
        needs = elf_needs(data)
        other = [lib for lib in needs if lib not in LINUX_OWN]
        newest = max((int(a), int(b)) for a, b in re.findall(rb"GLIBC_(\d+)\.(\d+)", data))
        if newest > GLIBC:
            stop(f"{name} needs glibc {newest[0]}.{newest[1]}, newer than {GLIBC[0]}.{GLIBC[1]}")
    if other:
        stop(f"{name} needs {', '.join(other)}, which its system does not have of its own")
    for path in (home, cargo_home, work):
        for form in {str(path), path.as_posix()}:
            if form.encode() in data:
                stop(f"{name} still has a path of this PC in it ({form})")
    if re.search(rb"[\\/]" + re.escape(home.name.encode()) + rb"[\\/]", data):
        stop(f"{name} still has a path of this PC in it (its home folder's name, {home.name})")
    loaded = ctypes.CDLL(str(made))
    loaded.libra_instance_abi_version.restype = ctypes.c_size_t
    if loaded.libra_instance_abi_version() != game_abi():
        stop(f"{name} is interface version {loaded.libra_instance_abi_version()}, and the game is made for {game_abi()}")

    for file in ("LICENSE.md", "LICENSE-GPL.md", "Cargo.lock"):
        shutil.copyfile(source / file, out / f"librashader-{file}")
    (out / f"librashader-crates-{system}.txt").write_text(crates(source, target, env, f"{system}/{name}"),
                                                          encoding="utf-8", newline="\n")
    if windows:
        # (the licenses of the runtimes linked in, from the MinGW-w64 they came from)
        licenses = gcc.parent.parent / "share/licenses"
        shutil.copyfile(licenses / "crt/COPYING.MinGW-w64-runtime.txt", out / "MinGW-w64-runtime.txt")
        shutil.copyfile(licenses / "libwinpthread/COPYING", out / "winpthreads.txt")
    (out / "build.json").write_text(json.dumps({
        "system": system, "library": name, "sha256": sha256(made), "size": made.stat().st_size,
        "librashader": version, "rustc": rustc, "compiler": compiler, "needs": needs,
        "command": " ".join(command), "link": WINDOWS_LINK if windows else LINUX_LINK}, indent=2) + "\n", encoding="utf-8")
    print(f"{made}: {made.stat().st_size} bytes, needs {', '.join(needs)}")
    return 0


def notices(pin, builds, shaders, count):
    """Notices/shader-files.txt: what the archive is made from, and how."""
    version, commit = pin["LIBRASHADER_VERSION"], pin["SLANG_SHADERS_COMMIT"]
    silent = [path.relative_to(shaders).as_posix() for path in sorted(shaders.rglob("*"))
              if path.suffix in (".slang", ".h", ".inc") and not STATED.search(path.read_text(encoding="utf-8", errors="replace"))]
    pictures = sorted({path.parent.relative_to(shaders).as_posix() for path in shaders.rglob("*.png")})
    lines = [
        "Shader files for Mega Man 8 Recomp",
        "==================================",
        "",
        "What the game's Scaling filter (Graphics) draws its shaders with. A setup downloads these files as one archive,",
        "checks it, and puts beside the game the library for its system, the shaders folder and this folder. The archive",
        "is made by release/shader_files.py of https://github.com/desmou/MM8Recomp, where the game's own source is.",
        "",
        f"librashader {version}",
        "-" * len(f"librashader {version}"),
        "",
        "https://github.com/SnowflakePowered/librashader, unchanged, under the Mozilla Public License 2.0 or the GNU",
        "General Public License 3.0, as you choose: librashader-LICENSE.md and librashader-LICENSE-GPL.md. Its source:",
        f"  https://github.com/SnowflakePowered/librashader/archive/refs/tags/librashader-v{version}.tar.gz",
        f"  SHA-256 {pin['LIBRASHADER_SHA256']}",
        "Built as its C API with its OpenGL runtime alone:",
        f"  {builds['windows-x64']['command']}",
        "",
    ]
    for system, build in builds.items():
        lines += [f"{system}/{build['library']} ({build['size']} bytes, SHA-256 {build['sha256']})",
                  f"  compiled by {build['rustc']}; its C++ parts, and the whole linked, by {build['compiler']}",
                  f"  linked with: {' '.join(build['link'])}",
                  f"  needs of its system: {', '.join(build['needs'])}",
                  f"  the crates in it and their licenses: librashader-crates-{system}.txt (from librashader-Cargo.lock)",
                  ""]
    lines += [
        "Linked into both: Rust's standard library (MIT or Apache 2.0, https://www.rust-lang.org/policies/licenses), and",
        "GCC's libstdc++ and libgcc (GPL 3.0 with the GCC Runtime Library Exception 3.1). Into the Windows library also:",
        "MinGW-w64's runtime (MinGW-w64-runtime.txt) and winpthreads (winpthreads.txt).",
        "",
        "shaders",
        "-------",
        "",
        "From RetroArch's slang-shaders, https://github.com/libretro/slang-shaders, unchanged, at commit",
        f"{commit}: the {count} presets the Scaling filter names, with every file",
        f"they use ({sum(1 for p in shaders.rglob('*') if p.is_file())} files), copied by satrecomp/tools/shaders.py. The whole collection:",
        f"  https://github.com/libretro/slang-shaders/archive/{commit}.tar.gz",
        f"  SHA-256 {pin['SLANG_SHADERS_SHA256']}",
        "Each shader is its author's, under the license its files state at their top. The pictures (.png) are textures",
        "of the shaders whose folders they are in:",
        *[f"  {name}" for name in pictures],
        "These files state no license of their own; they are passes and settings of the shaders whose folders they are",
        "in, or the collection's plain pass:",
        *[f"  {name}" for name in silent],
        "",
    ]
    return "\n".join(lines)


def archive(args):
    pin = pins()
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=True)
    builds, entries = {}, {}
    for system, folder in (("windows-x64", args.windows.resolve()), ("linux-x64", args.linux.resolve())):
        build = json.loads((folder / "build.json").read_text(encoding="utf-8"))
        made = folder / LIBRARIES[system]
        if build["system"] != system or build["librashader"] != pin["LIBRASHADER_VERSION"] or sha256(made) != build["sha256"]:
            stop(f"{folder} does not hold the {system} library of librashader {pin['LIBRASHADER_VERSION']} as it was built")
        builds[system] = build
        entries[f"{system}/{LIBRARIES[system]}"] = made.read_bytes()
        for path in sorted(folder.iterdir()):
            if path.name in (LIBRARIES[system], "build.json"):
                continue
            data = path.read_bytes()
            if entries.setdefault(f"Notices/{path.name}", data) != data:
                stop(f"{path.name} differs between the two libraries' folders")
    commit = pin["SLANG_SHADERS_COMMIT"]
    tarball = work / f"slang-shaders-{commit}.tar.gz"
    fetch(f"https://github.com/libretro/slang-shaders/archive/{commit}.tar.gz", tarball, pin["SLANG_SHADERS_SHA256"])
    collection = unpack(tarball, work / "slang")
    shaders = work / "shaders"
    copied = subprocess.run([sys.executable, "-I", str(TOOLKIT / "tools/shaders.py"), str(collection), str(shaders)],
                            capture_output=True, encoding="utf-8", errors="replace")
    if copied.returncode != 0:
        stop(f"shaders.py failed (if a file is missing on Windows, WORK's path is too long for it):\n{copied.stdout}{copied.stderr}")
    presets = re.search(r"kShaderPresets\[\] = \{(.*?)\};", (TOOLKIT / "port/main.cpp").read_text(encoding="utf-8"), re.DOTALL)
    named = re.findall(r'"([^"]+)"', presets.group(1))
    if any(not (shaders / preset).is_file() for preset in named):
        stop("a preset the Scaling filter names is not among the copied files")
    for path in sorted(shaders.rglob("*")):
        if path.is_file():
            entries[f"shaders/{path.relative_to(shaders).as_posix()}"] = path.read_bytes()
    entries["Notices/shader-files.txt"] = notices(pin, builds, shaders, len(named)).encode("utf-8")

    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    target = output / archive_name()
    # (the same bytes whenever it is made from the same files: names in order, one date, one way of packing)
    with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as packed:
        for name in sorted(entries):
            item = zipfile.ZipInfo(name, ZIP_DATE)
            item.compress_type = zipfile.ZIP_DEFLATED
            item.external_attr = 0o644 << 16
            packed.writestr(item, entries[name], compresslevel=9)
    megabytes = max(1, round(target.stat().st_size / 1e6))
    print(f"{target}: {len(entries)} files, {target.stat().st_size} bytes")
    print(f'SHADER_FILES = "{target.name}"')
    print(f'SHADER_FILES_SHA256 = "{sha256(target)}"')
    print(f"SHADER_FILES_MB = {megabytes}")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    steps = parser.add_subparsers(dest="step", required=True)
    one = steps.add_parser("library", help="build librashader for the system this runs on")
    one.add_argument("--work", type=Path, required=True)
    one.add_argument("--out", type=Path, required=True)
    one.add_argument("--tools", type=Path, help="on Linux: the build-tool pack")
    one.set_defaults(run=library)
    both = steps.add_parser("archive", help="the archive, from both libraries and the presets")
    both.add_argument("--work", type=Path, required=True)
    both.add_argument("--windows", type=Path, required=True)
    both.add_argument("--linux", type=Path, required=True)
    both.add_argument("--output", type=Path, required=True)
    both.set_defaults(run=archive)
    args = parser.parse_args()
    return args.run(args)


if __name__ == "__main__":
    sys.exit(main())
