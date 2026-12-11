# Changelog

## 0.1.1

- RecompLauncher support: `recomplauncher.json`, and a release zip
  (`Mega-Man-8-Recomp-v<version>-Windows-x64.zip`) that carries it beside the launcher. Under
  RecompLauncher everything the port writes is in the folder RecompLauncher gives it.

## 0.1.0

The first public preview. The game is built on your own computer from this source and your own
disc; on Windows the release's launcher does that for you (launcher/notes-0.1.0.md).

- The game starts with no BIOS image and plays its movies, title, menus and opening stage on
  translated code. The toolkit's check finds the translated code and the interpreter the same for
  9,000 frames.
- Widescreen, experimental: the title and the stages fill a 16:9 picture. The launcher and the game's
  menu mark it so, and docs/WIDESCREEN.md lists its known issues.
- Transparency between the picture's layers (the VDP2's colour calculation): water, glass and light
  are see-through as on the Saturn.
- Smooth motion for a 120 Hz screen: pictures in between the game's frames, in even steps
  (docs/SMOOTH_MOTION.md).
- PlayStation movies, for a player who has that disc too (docs/PSX_MOVIES.md).
- `python tools/dev.py prepare` takes a fresh tree to a translated build and a launcher in one step;
  `python tools/dev.py launcher` starts the launcher. On Windows the programs are linked statically.
- A Windows launcher of the kind Command Mission Recomp has (docs/LAUNCHER.md): one program that
  carries the sources and builds the game from a player's disc, with `scripts/` as its setup. It is
  built with `python launcher/package.py`, and is the release's download.
- In the toolkit copy, and not in satrecomp's own repository yet: vertical cell scroll, widescreen
  for a game without a 3D floor, the pictures in between frames, and colour calculation.

Known: widescreen is experimental, with four open issues (docs/WIDESCREEN.md); only the opening
stage and the first four robot masters' stages have been played by hand; saving from the stage
clear screen and Continue have not been played by hand.
