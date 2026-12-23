# Changelog

## 0.1.9

- **The shared launcher.** The launcher is now the one the maintainer's recomps share (desmou/recomp-launcher,
  version 2, taken into `src/recomp-launcher`; `release/game.json` is this game's part: its colours, title,
  the Home page's planet, icon, the Saturn's buttons on Controls, the four discs and its settings). Its settings
  are on the tabs every recomp has: Display (Window mode, Aspect ratio, Smooth motion, VSync, Scaling), Graphics
  (High-quality movies), Audio (Voices, Tengu Man's stage music), Controls and Build & updates. All but
  Window mode are kept in the game's own `settings.ini`, so the launcher, the game's menu and RecompLauncher show
  the same choice. A choice the discs cannot give is no longer greyed out: it changes nothing until they can, as
  in the game's menu.
- The other discs are found beside the Saturn disc (in its folder, the folders inside it or beside it), or added
  by hand on Build & updates, as a `.cue`, the `.bin` of the first track, an `.mds`, an `.mdf` or an `.iso` (as
  the game and RecompLauncher take them), and given to the game in `MM8_DISCS` as it starts; the variables of
  earlier versions (`MM8_PSX_DISC`, `MM8_VOICE_DISC`) are cleared then.
- A standard installation keeps the player's settings and saves in `%APPDATA%\Mega Man 8 Recomp` and the build
  in `%LOCALAPPDATA%\Mega Man 8 Recomp`; on Linux everything is in `~/.local/share/mega-man-8-recomp`. The
  launcher moves an earlier version's files there itself, once, and writes what it moved to `logs/moved.log`.
  The earlier Options page's widescreen, smooth motion and two questions move into `settings.ini`.
- The Linux program is `mega-man-8-recomp`, in the tarball's `Mega-Man-8-Recomp/` folder.
- RecompLauncher's settings: High-quality movies is On or Off (was Yes or No) and Voices English or Japanese, with
  In-game setting first, on Graphics and Audio; Smooth motion's choices say "a second" (were "Hz").
- Checked from the real 0.1.8 release with this version's launcher (`dist/0.1.9-fa49b37c38a5f13d`, shared
  launcher 5717763; the final package, shared 6ee7c72, differs in the Build page's words and its list of discs),
  in test folders on Windows 11 and in WSL (Ubuntu 24.04). A standard installation that 0.1.8 had made and built,
  with a save, `launcher.ini` holding widescreen, smooth motion 120, high-quality movies on, Japanese voices off
  and two discs added by hand under 0.1.8's keys (`usa_playstation`, `japan_saturn`), and changed settings in the
  game's `settings.ini`; then 0.1.9 started as 0.1.8's updater starts it: the files moved to `%APPDATA%` and
  `%LOCALAPPDATA%` with a link and `logs\moved.log`, the player told so; `settings.ini` with widescreen, smooth
  motion and the two questions as the game's values (`movie_pictures=0`, `japanese_voices=1`) beside the game's
  own settings; the two discs kept as discs added by hand; the save byte for byte; built again (223 s) and
  `--verify` (the first 600 frames, every block run recompiled). The same from a Portable folder (382 s). On Linux
  the files moved from `~/.local/share/Mega Man 8 Recomp` to `mega-man-8-recomp` with a link, the same checks,
  built again (221 s), `--verify`, and the seven pages drawn. The final package's pages drawn on both systems: the
  Build page lists the four discs and where each was found, one line each. The icon is 0.1.8's, byte for byte.
  Not checked: a play past the first 600 frames with this launcher, the PlayStation movies, Japanese voices or
  Tengu Man's tune started from it, sound, or a controller.
- Tengu Man's stage music, the PlayStation's: with a PlayStation disc of the game (the American or the
  Japanese one), Tengu Man's stage plays the PlayStation's tune for it, which is a different tune from the
  Saturn's. "Tengu Man's stage music" chooses PlayStation (at first) or Saturn: one setting, on the Sound
  page of the game's menu, on the launcher's Audio page and in RecompLauncher's settings
  (`--tengu-music=playstation|saturn`). From the menu it changes during the stage too: the tune not chosen
  goes on silently, so a change picks up where that tune is.
  The tune is the disc's own instruments and score (`SOUND/PBGM05.PAC`), played as the PlayStation's
  sound chip plays them (`games/megaman8/src/tengu_music.cpp`), and follows the game's commands for the
  Saturn's: started, paused, stopped and its volume set with it, while the Saturn's plays at volume 0.
  As loud as the Saturn's tune. (Issue #3.)
- Toolkit: a game's sources can add sound of their own to the sound chip's (`Game::sound`).
- **Every setting in three places** (the shared launcher's `docs/RULES.md`): the game's menu has the standard's
  tabs (Controls, Display, Graphics, Audio) and every setting under the standard's name, and so do the launcher
  and RecompLauncher: Window mode (Windowed, Fullscreen, Borderless), Window size, Scaling mode (Fit, Whole
  pixels, Stretch), Frame rate (smooth motion's rates), Aspect ratio (with Square pixels), VSync, CRT output and
  CRT screen; Scaling filter (Sharp, Smooth and the shaders); Rumble (Off, Low, Medium, High), Run-ahead and
  Touch controls. A `settings.ini` from before is read into the new keys once, by the launcher and by the game.
- Checked again with the final package (shared launcher cff15ae) on 2026-12-23, in test folders on Windows 11 and
  in WSL (Ubuntu 24.04). From the real 0.1.8, a standard installation and a Portable folder, each updated as
  0.1.8's updater starts this version, with full screen, widescreen, smooth motion at 120, the earlier Scaling's
  smooth, PlayStation movies off and Japanese voices on: the settings moved to the standard's names (Window mode
  Fullscreen, Aspect ratio, Frame rate, Scaling filter Smooth, High-quality movies Off, Japanese voices On, the
  last two stored the other way round), the save byte for byte, built again (268 s and 275 s) and `--verify` (the
  first 600 frames). On Linux the same from 0.1.8's own launcher, the files moved to
  `~/.local/share/mega-man-8-recomp` with a link, built again (167 s), `--verify`. From empty folders:
  RecompLauncher's setup (2.7 min, with the build tools this PC keeps for every recomp) and a Portable setup with
  those hidden, so that it downloaded them from their publisher (3.5 min), each `--verify`. Not checked: a play
  past the first 600 frames, the other discs in play, sound, or a controller.
- **The Scaling filter's shaders draw** (issue #2). In a build a launcher made they never did: the game draws
  them with librashader, a library it opens beside itself, from RetroArch's presets in a `shaders` folder there,
  and a setup put neither there, so choosing a shader changed nothing and nothing said why. A setup now gets them
  first: `shader-files-1.zip` (14 MB, a file of this repository's `shader-files-1` pre-release), downloaded by
  the build tools' CMake and checked against its SHA-256. From it the setup puts beside the game the library for
  its system (`librashader.dll` or `librashader.so`), `shaders/` and their licenses in `Notices/`, then opens the
  library as the game will and stops unless it is the version the game is made for. If the files cannot be had,
  the setup stops before anything is built, and a build that is there stays as it was; a finished build without
  the library is made again. `release/shader_files.py` makes the archive from librashader 0.12.1 and RetroArch's
  slang-shaders, both unchanged, at the versions the toolkit names (`docs/LAUNCHER.md`: The shader files;
  `THIRD_PARTY_NOTICES.md`).
  Checked on 2026-12-23 with setups from the disc in test folders, the archive taken from a folder
  (`MM8_TOOL_ARCHIVES`) and the game started with no window shown, its picture saved as the window would show it.
  Windows 11 (155 s): CRT Geom chosen before starting, CRT Royale and CRT Lottes chosen as the menu sets them
  while the game runs, and Sharp, each picture as it should be; every one of the eleven presets drawn once; the
  same in a folder so deep that the shader files' paths reach 323 characters, on a PC with long paths switched
  off; a second setup answers Already built; with no archive to be had, Build again stops at once and the build
  stays and still draws. WSL (Ubuntu 22.04, 152 s): the same setup, and CRT Geom and CRT Royale drawn by the game
  it built. Then, with the archive published the same day: `tests/test_shader_files.py` with
  `MM8_CHECK_DOWNLOADS=1` downloaded it and found the pinned SHA-256, and a setup from the disc that downloaded it
  itself (no `MM8_TOOL_ARCHIVES`) on Windows 11 (155 s) and in WSL (160 s), the game each built drawing Sharp, CRT
  Royale and CRT Geom as before.
  Not checked: by eye in a window, a Linux desktop outside WSL, or a Steam Deck.
- **Voices** (Audio): Japanese or English, in place of Japanese voices, On or Off, as the recomp launchers'
  standard names it, in the game's menu, the launcher and RecompLauncher. The choice a player made stays
  (`settings.ini` keeps `japanese_voices`, 0 Japanese and 1 English). While no Japanese disc is there, the
  launcher's Audio page says that Japanese needs one (shared launcher c7dbab0), and the menu's description, which
  ran past its pane, fits it.
- Checked with Voices and the shader files (`dist/0.1.9-ce2a2066395f27a8`, shared launcher c7dbab0) on
  2026-12-23, in test folders on Windows 11 and in WSL (Ubuntu 24.04). From the real 0.1.8, a Portable folder
  updated as 0.1.8's updater starts this version, and an installation on Linux, each with full screen,
  widescreen, smooth motion at 120, the earlier Scaling's smooth, PlayStation movies off and Japanese voices on:
  the settings moved, Voices Japanese, the save byte for byte, built again (157 s and 165 s), `--verify`.
  RecompLauncher's setup from an empty folder (2.6 min), `--verify`. The Audio page drawn on both systems with
  its note, and on Windows without it once the Japanese Saturn disc was added; the menu's Audio tab drawn, and
  Voices changed there. In runs with no window over the first 4,000 frames, Voices English with that disc is the
  same, frame for frame, as no Japanese disc, and Voices Japanese is not. Not checked: the voices by ear, a play
  past the first 600 frames, or a controller.
- **A check that the menu is the launcher's**, which the recomp launchers' standard asks of a game
  (`docs/IN_GAME_MENU.md`). The game lists its menu's rows with `--list-menu` (toolkit: `port/menu.cpp`), and
  `tests/test_menu_settings.py` holds them against this launcher's settings and `recomplauncher.json`: the
  standard's tabs in its order, each of the fifteen settings on the same tab, at the same place, under the same
  name, with the same choices in the same order, each kept as the same value of `settings.ini`, the same default,
  and every word drawn by the menu's font. It needs a built game (`MM8_PROGRAM`); CI runs it on Linux. A
  developer option only: nothing a player sees changes.
- The Read me and `docs/LAUNCHER.md` no longer say that keys and buttons are changed in the game's menu or on a
  page of the players' launcher, which was never so: only the toolkit's own launcher changes them.
  `docs/LAUNCHER.md` (Not there yet) now lists where the menu does not follow the standard yet: no page for the
  keys, Speed and Mute in the menu alone, the keys the game keeps, the command row's words, and what shows no
  message. `docs/LAUNCHER.md` and the release's notes now name the launcher's Gameplay page.
- Checked again with the menu's check in (`dist/0.1.9-7a5be2f3ae3c9f67`, toolkit copy 903deb9) on 2026-12-23,
  in test folders on Windows 11 and in WSL (Ubuntu 24.04). From the real 0.1.8, a Portable folder updated as
  0.1.8's updater starts this version (built again in 157 s), and an installation on Linux (149 s), with the
  same earlier settings as above: the settings moved, Voices Japanese, the save byte for byte, `--verify`.
  RecompLauncher's setup from an empty folder, which downloaded the shader files (2.7 min), `--verify`. Each of
  the three games has librashader and the 77 shader files beside it; the update's game on Windows and on Linux
  drew Sharp, CRT Royale and CRT Geom in runs with no window. `tests/test_menu_settings.py` passes against both
  of those games (on Linux with the system's Python 3.12, as CI runs it), and the fresh setup's game lists the
  same menu. Windows Defender found nothing in the package's folder. Not checked: by eye in a window, by ear, a
  play past the first 600 frames, a controller; and CI, which has not run on this branch.

## 0.1.8

- The setup no longer leaves the build in the launcher's folder: it builds in a folder of its own
  (on Windows `mm8-<8 digits>` in the temporary folder, on Linux `T-1216H/build/`), deletes that when
  it ends, and keeps only the game program in `Data/Installations`. Before, the build stayed there:
  some 700 files and 80 MB, with paths 170 characters under the folder `Data` was in, so on Windows
  a launcher in a folder more than about 90 characters deep could not build the game, and its folder
  could not be copied to one. Now the deepest path in `Data` is about 135 characters (the build tools,
  when the PC had none to share), or about 85 when it had.
  (Issue #1.)

## 0.1.7

- Rumble for more moments, with lengths matched to the other Mega Man recomps: a light rumble (0.1 s)
  when a fully charged shot is fired, a tap of the small motor when a shot destroys an enemy (one at
  most every 100 ms, so a room cleared at once doesn't buzz), and a tap when a shot hits a boss. A boss
  beaten is now 1.2 s, a life lost 0.6 s, and a hit 0.15 to 0.25 s by the damage. The two new moments
  are caught where the game's code meets them (`mm8.h`: DamageObject, which says when a shot destroys
  what it hit, and PlaySound, called by the full-charged shot's own code), not from its memory.
- `launcher/release_check.py` records RecompLauncher's catalog as it now is: Linux listed, with the
  pattern `Mega-Man-8-Recomp-*-Linux-x64.tar.gz`, which picks the tarball.

## 0.1.6

- Rumble: a gamepad that can rumble shakes when Mega Man is hurt (more for a harder hit), hard when he
  loses a life, briefly when a boss is hit, and long when one is beaten. Read from the player's and the
  boss's life once a frame (`games/megaman8/src/rumble.cpp`), only while the life gauge is shown, and
  not taken for a hit when a save state is loaded. On by default, whatever the preset; Rumble on the
  Controls page of the menu turns it off. The toolkit copy has what it needs: `Rumble()` for a game's sources, the feature, and the
  window giving it to each player's gamepad (`SATRECOMP_RUMBLE_LOG=1` prints each ask).

## 0.1.5

- A launcher for Linux: `Mega-Man-8-Recomp-v0.1.5-Linux-x64.tar.gz` holds one program that does what
  the Windows launcher does, in the same window: it carries the sources, downloads the Linux build-tool
  pack (its own compiler and system root, so nothing from the distribution is needed), builds the game
  from your disc and starts it. It installs for the user (`~/.local/bin`, with an entry in the
  applications menu) or keeps its Data folder beside itself, takes a disc dropped on its window, and
  runs on glibc 2.35 and newer (Ubuntu 22.04 on, SteamOS 3). RecompLauncher gets it from the same
  release. docs/LAUNCHER.md: On Linux.
- The toolkit copy builds with Linux's headers (`video/gpu.cpp` includes `<cstddef>`), and the setup
  turns off CMake's scan for C++ modules, which the Linux pack has no scanner for.
- `launcher/release_check.py`, run by `package.py` on every release folder and by CI: what RecompLauncher
  would install for each system (a port of its file-picking rules, with its catalog's patterns as last
  seen), exactly one file each, archives, programs, run bits and `SHA256SUMS`; `--self-test` has the
  case of a Linux `.tar.xz` that a stale `.zip` pattern misses, and `--live` compares the live catalog,
  in a CI job of its own that doesn't gate. docs/LAUNCHER.md: Which file RecompLauncher installs.
- The player's setup is one script for both systems, `scripts/build_game.py` (it was
  `build_windows.py`), started by `prepare_windows.ps1` on Windows and `prepare_linux.sh` on Linux.
- `recomplauncher.json` names both programs, and its `prepare.done` names the `ready` file alone,
  which the setup writes once the game is built and has started.
- CI builds the Linux launcher as a release does, on Ubuntu 22.04, and has it draw its pages.

## 0.1.4

- Your other discs, and two questions. The launcher's Options page takes any of Mega Man 8 for the
  PlayStation (USA), Rockman 8: Metal Heroes for the PlayStation (Japan) and Rockman 8 for the Saturn
  (Japan) with Add disc…, each recognised by what it is, and asks High-quality movies? and Japanese
  voices?, greying out what the discs added cannot give. RecompLauncher has a line for each disc and
  the two questions. docs/OTHER_DISCS.md.
- Japanese voices from the Japanese Saturn disc too (T-1214G): all of the lines, the shared sounds' and
  the boss rooms' scenes' included, taken from its sound banks as they are; and its movies, the
  Japanese cuts (the opening with its own title and cut).
- With the Japanese PlayStation disc alone, the movies are Japanese too: its pictures, and its sound in
  place of the Saturn's.
- High-quality movies come from whichever PlayStation disc has the cut being shown, the American or the
  Japanese.
- A disc may be named by its .mds or .mdf, or an .iso, as well as a .cue or .bin.
- For scripts: `--play` takes `--other-disc=`, `--movies=` and `--voices=`; the game reads `MM8_DISCS`
  or `discs.txt`. The names of earlier versions still work.

## 0.1.3

- Japanese voices (an undub): with the Japanese PlayStation disc (Rockman 8: Metal Heroes, SLPS-00630),
  the scenes' spoken lines are its Japanese ones and the text stays English. Chosen on the launcher's
  Options page (`--voice-disc=` for `--play`), on RecompLauncher's game page, or by `MM8_VOICE_DISC`;
  "Japanese voices" in the game's Sound menu turns it off. docs/JAPANESE_VOICES.md.

## 0.1.2

- The launcher can be installed for the Windows user (Install: a Start menu shortcut, the game and
  saves in `%LOCALAPPDATA%\Mega Man 8 Recomp`) or kept in its folder as before. A launcher that
  already has its `Data` folder carries on as it was.
- The launcher updates itself: once a day, or on the Build page's Check for updates, it reads the
  newest release's signed update feed, and installs a newer launcher when the player agrees. Never
  under RecompLauncher. This version is the first that checks, so updates are noticed from the
  next one on.
- RecompLauncher shows two more display settings, Scaling (sharp, whole pixels, smooth) and VSync,
  gives a verified badge to a disc that matches Redump's record, and lists Vulkan as what the game
  draws with. The launcher's `--play` takes `--scaling=` and `--vsync=` for them.
- VSync, a new setting of the toolkit's (off by default, as before): on, a picture waits for the
  screen's refresh and does not tear; the game's speed does not change.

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
