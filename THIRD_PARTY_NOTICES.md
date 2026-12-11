# Third-party notices

This project is built on [satrecomp](https://github.com/tmcleroy/satrecomp) by Tommy McLeroy
(GPL-3.0-only). A copy of the toolkit is in `satrecomp/`, made by its `tools/sync-toolkit.sh`;
`satrecomp/COMMIT` records the commit it came from.

The copy is not satrecomp as published: it is satrecomp at commit `0a17107` with two changes made for
this project on 2026-12-10, both under the same license:

- vertical cell scroll for the VDP2's NBG0 and NBG1 (`satrecomp/video/layers.cpp`, `regs.cpp`, `regs.h`,
  and the two documents that listed it as missing);
- widescreen for a game without a 3D floor (`satrecomp/runtime/game.h`, `port/main.cpp`,
  `video/renderer.h`, `renderer.cpp`, `layers.cpp`, `vdp1.cpp`, and two documents).

Everything the toolkit itself includes or downloads when building (SDL 3, Dear ImGui, libchdr, the
Inter font and others) is listed, with its license, in
[satrecomp/THIRD_PARTY_NOTICES.md](satrecomp/THIRD_PARTY_NOTICES.md) and
[satrecomp/recomp-common/THIRD_PARTY_NOTICES.md](satrecomp/recomp-common/THIRD_PARTY_NOTICES.md).
A program given out as a binary must carry those licenses.

No game data, disc image, BIOS, generated translated code or recording is part of this repository.
*Mega Man* is a trademark of Capcom; *Sega Saturn* is a trademark of Sega.
