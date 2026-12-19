# Third-party notices

This project is built on [satrecomp](https://github.com/tmcleroy/satrecomp) by Tommy McLeroy
(GPL-3.0-only). A copy of the toolkit is in `satrecomp/`, made by its `tools/sync-toolkit.sh`;
`satrecomp/COMMIT` records the commit it came from.

The copy is not satrecomp as published: it is satrecomp at commit `0a17107` with changes made for this
project from 2026-12-10, all under the same license:

- vertical cell scroll for the VDP2's NBG0 and NBG1;
- widescreen for a game without a 3D floor, which a game's sources can mark experimental;
- pictures in between the game's frames, for smooth motion on a 120 Hz screen (two commits, and a fix for
  building with GCC);
- colour calculation between the VDP2's layers;
- a VSync setting on the launcher;
- a filter on the data sectors the CD drive reads, for the Japanese voices;
- rumble that a game's sources ask for, passed to the gamepad;
- sound that a game's sources add to the sound chip's, for Tengu Man's PlayStation tune.

This repository's history shows the files each one changes: `git log -- satrecomp`.

Everything the toolkit itself includes or downloads when building (SDL 3, Dear ImGui, libchdr, the
Inter font and others) is listed, with its license, in
[satrecomp/THIRD_PARTY_NOTICES.md](satrecomp/THIRD_PARTY_NOTICES.md) and
[satrecomp/recomp-common/THIRD_PARTY_NOTICES.md](satrecomp/recomp-common/THIRD_PARTY_NOTICES.md).
A program given out as a binary must carry those licenses.

The Windows launcher in `launcher/` is adapted from the launcher of
[Command Mission Recomp](https://github.com/desmou/MMXCMRecomp) (GPL-3.0-only), by this project's
maintainer, and `scripts/build_game.py` and `scripts/prepare_windows.ps1` follow its setup scripts
(`scripts/prepare_linux.sh` is the Linux counterpart of the second).
The launcher program has zlib linked into it (the zlib license). It also carries the updater,
[WinSparkle](https://github.com/vslavik/winsparkle) 0.9.4's `WinSparkle.dll` (MIT license, with expat, MIT
license), which `launcher/package.py` downloads pinned by its SHA-256; the launcher writes it, with both
licenses, into `Data/Updater/`. `launcher/WindowsUpdates.cpp` is adapted from Command Mission Recomp's. The build tools a player's setup
downloads are the `cmake-clang-v1` pack of
[retcomm-toolchains](https://github.com/TechnicallyComputers/retcomm-toolchains): LLVM, CMake, Ninja,
Python, SDL 3 and zlib, each under its own license (on Linux, with a system root of Ubuntu 22.04's C and
C++ libraries). None of them is in this repository.

The Linux launcher (`launcher/LauncherLinux.cpp` and its `Linux*` files) draws the Windows launcher's
window with [Dear ImGui](https://github.com/ocornut/imgui) 1.92.9b (MIT license) and the
[Inter](https://github.com/rsms/inter) typeface 4.1 (SIL Open Font License 1.1), which
`launcher/package.py` downloads pinned by their SHA-256 as the toolkit's launcher pins them, and has SDL 3
(zlib license), zlib and GCC's libstdc++ (GPL with the GCC Runtime Library Exception) linked into it, from
the Linux build-tool pack. Their licenses go beside it in the release's tarball, as
`THIRD-PARTY-LICENSES.txt`.

`games/megaman8/src/tengu_music.cpp` plays a PlayStation tune as that console's sound chip does, written from
the [psx-spx](https://psx-spx.consoledev.net/soundprocessingunitspu/) documentation; its interpolation table
is the chip's own, as that documentation lists it. No code from an emulator is used.

No game data, disc image, BIOS or generated translated code is part of this repository, and no picture
or sound recorded from the game. The files in `games/megaman8/movies/` are lists of button presses.
*Mega Man* is a trademark of Capcom; *Sega Saturn* is a trademark of Sega.
