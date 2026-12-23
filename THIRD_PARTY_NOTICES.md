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
- sound that a game's sources add to the sound chip's, for Tengu Man's PlayStation tune;
- the settings under the names, choices and tabs of the recomp launchers' standard, in the game's menu;
- `--list-menu`, which lists the menu's rows for a test.

This repository's history shows the files each one changes: `git log -- satrecomp`.

Everything the toolkit itself includes or downloads when building (SDL 3, Dear ImGui, libchdr, the
Inter font and others) is listed, with its license, in
[satrecomp/THIRD_PARTY_NOTICES.md](satrecomp/THIRD_PARTY_NOTICES.md) and
[satrecomp/recomp-common/THIRD_PARTY_NOTICES.md](satrecomp/recomp-common/THIRD_PARTY_NOTICES.md).
A program given out as a binary must carry those licenses.

The launchers are the shared launcher of this project's maintainer, desmou/recomp-launcher (GPL-3.0-only), taken
whole into `src/recomp-launcher` (`src/recomp-launcher.txt` records the commit); `release/game.json` is this game's
part. Its first parts came from the launchers of this port, Enemy Zero Recomp, Shining the Holy Ark Recomp and
[Command Mission Recomp](https://github.com/desmou/MMXCMRecomp) (all GPL-3.0-only, the same maintainer). The setup in
`scripts/` (`build_game.py`, `prepare_windows.ps1` and `prepare_linux.sh`) follows Command Mission Recomp's setup
scripts.

The Windows launcher is built with [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw) and has its runtime libraries
linked in; it carries the updater, [WinSparkle](https://github.com/vslavik/winsparkle) 0.9.4's `WinSparkle.dll`,
which the packager downloads pinned by its SHA-256 and the launcher unpacks beside its other files. Their licenses are
in `release/notices/`, and each launcher carries them (in its `Notices` folder once unpacked). The build tools a
player's setup downloads are the `cmake-clang-v1` pack of
[retcomm-toolchains](https://github.com/TechnicallyComputers/retcomm-toolchains): LLVM, CMake, Ninja, Python, SDL 3
and zlib, each under its own license (on Linux, with a system root of Ubuntu 22.04's C and C++ libraries). None of
them is in this repository.

The Scaling filter's shaders are drawn by [librashader](https://github.com/SnowflakePowered/librashader) 0.12.1
(Mozilla Public License 2.0 or GPL 3.0) from presets of RetroArch's
[slang-shaders](https://github.com/libretro/slang-shaders), each shader under the license its author gave it. Neither
is in this repository. `release/shader_files.py` builds the library for Windows and for Linux, unchanged, and packs it
with the eleven presets the setting names as `shader-files-1.zip`, a file of this repository's `shader-files-1`
release; a player's setup downloads it, checks it against its SHA-256 and unpacks it beside the game. Its `Notices`
folder, beside the game once it is set up, says what the files are made from and how, and carries their licenses:
librashader's two, those of the Rust crates linked into it, and those of MinGW-w64's runtime and winpthreads, which
are linked into the Windows library. Eleven of the presets' files state no license of their own; `Notices/shader-files.txt`
lists them.

The Linux launcher draws the same window with [Dear ImGui](https://github.com/ocornut/imgui) (MIT license) and the
[Inter](https://github.com/rsms/inter) typeface (SIL Open Font License 1.1), which the packager downloads pinned by
their SHA-256, and has SDL 3 (zlib license) and GCC's libstdc++ (GPL with the GCC Runtime Library Exception) linked
into it, from the Linux build-tool pack. Their licenses go beside it in the release's tarball, as
`Notices/linux-launcher.txt`.

`games/megaman8/src/tengu_music.cpp` plays a PlayStation tune as that console's sound chip does, written from
the [psx-spx](https://psx-spx.consoledev.net/soundprocessingunitspu/) documentation; its interpolation table
is the chip's own, as that documentation lists it. No code from an emulator is used.

No game data, disc image, BIOS or generated translated code is part of this repository, and no picture
or sound recorded from the game. The files in `games/megaman8/movies/` are lists of button presses.
*Mega Man* is a trademark of Capcom; *Sega Saturn* is a trademark of Sega.
