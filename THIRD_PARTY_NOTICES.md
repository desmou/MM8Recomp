# Third-party notices

This project is built on [satrecomp](https://github.com/tmcleroy/satrecomp) by Tommy McLeroy
(GPL-3.0-only). A copy of the toolkit is in `satrecomp/`, made by its `tools/sync-toolkit.sh`;
`satrecomp/COMMIT` records the commit it came from.

The copy is not satrecomp as published: it is satrecomp at commit `0a17107` with three changes made for
this project on 2026-12-10 and 2026-12-11, all under the same license:

- vertical cell scroll for the VDP2's NBG0 and NBG1 (`satrecomp/video/layers.cpp`, `regs.cpp`, `regs.h`,
  and the two documents that listed it as missing);
- widescreen for a game without a 3D floor (`satrecomp/runtime/game.h`, `port/main.cpp`,
  `video/renderer.h`, `renderer.cpp`, `layers.cpp`, `vdp1.cpp`, and two documents);
- pictures in between the game's frames, for smooth motion on a 120 Hz screen, in two commits
  (`satrecomp/runtime/game.h`, `port/main.cpp`, `frontend_sdl.cpp`, `video/frame.h`, `gpu.h`, `gpu.cpp`,
  `renderer.h`, `renderer.cpp`, `vdp1.cpp`, the new `video/steady.h`, `shaders/compose.frag` with its
  compiled form in `shaders.inc`, and two documents).

Everything the toolkit itself includes or downloads when building (SDL 3, Dear ImGui, libchdr, the
Inter font and others) is listed, with its license, in
[satrecomp/THIRD_PARTY_NOTICES.md](satrecomp/THIRD_PARTY_NOTICES.md) and
[satrecomp/recomp-common/THIRD_PARTY_NOTICES.md](satrecomp/recomp-common/THIRD_PARTY_NOTICES.md).
A program given out as a binary must carry those licenses.

The Windows launcher in `launcher/` is adapted from the launcher of
[Command Mission Recomp](https://github.com/desmou/MMXCMRecomp) (GPL-3.0-only), by this project's
maintainer, and `scripts/build_windows.py` and `scripts/prepare_windows.ps1` follow its setup scripts.
The launcher program has zlib linked into it (the zlib license). The build tools a player's setup
downloads are the `cmake-clang-v1` pack of
[retcomm-toolchains](https://github.com/TechnicallyComputers/retcomm-toolchains): LLVM, CMake, Ninja,
Python, SDL 3 and zlib, each under its own license. None of them is in this repository.

No game data, disc image, BIOS or generated translated code is part of this repository, and no picture
or sound recorded from the game. The files in `games/megaman8/movies/` are lists of button presses.
*Mega Man* is a trademark of Capcom; *Sega Saturn* is a trademark of Sega.
