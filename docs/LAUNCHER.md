# The launchers, for Windows and Linux

Part of [Mega Man 8 Recomp](../README.md).

One program, `Mega-Man-8-Recomp-Windows-x64.exe` on Windows and `mega-man-8-recomp` on Linux, that carries this
repository's sources, has the game built from your own disc on your PC, and starts it. Nothing of the game is in it.
Since v0.1.9 it is the launcher the maintainer's recomps share, desmou/recomp-launcher (version 2, GPL-3.0-only;
[`src/recomp-launcher.txt`](../src/recomp-launcher.txt) records the commit), taken whole into `src/recomp-launcher` by
`scripts/update_launcher.py` and never edited here. What is this port's is [`release/game.json`](../release/game.json):
its names, colours, the title MEGA MAN over a gold 8, the sidebar's corner and stripes, the ringed planet on the Home
page, the icon, the table of the Saturn's buttons on Controls, the discs, and its own settings. The Saturn's part (how a
Saturn game is built, started and set) is the shared launcher's `consoles/saturn.json`.

## Building it

```sh
python release/package.py --fetch-windows-tools
```

builds from the committed files (it stops while a tracked file has changes) and writes
`dist/<version>-<sixteen digits>/`: `Mega-Man-8-Recomp-Windows-x64.exe`, `Mega-Man-8-Recomp-v<version>-Windows-x64.zip`
(the same program with `recomplauncher.json`, for RecompLauncher), `Mega-Man-8-Recomp-v<version>-Linux-x64.tar.gz` (the
folder `Mega-Man-8-Recomp/` with the Linux program, `recomplauncher.json`, the Read me, the changelog, the notes and the
notices) and `SHA256SUMS`. `--fetch-windows-tools` downloads the pinned LLVM-MinGW and WinSparkle the first time; the
Linux program is cross-compiled with the same clang against the Linux build-tool pack. `python release/package.py
--help` lists the rest. What each program carries is the files the profile names (`carried`: `scripts/`, `games/`,
`satrecomp/` but its Android part, `docs/`, `tools/dev.py`, `VERSION` and the documents), as Git keeps them; never a
disc image, a save, an archive or a program, nor a file over 2 MiB. `python release/package.py --check` checks without
building, and `python release/check_release.py dist/<folder>` checks a release folder as RecompLauncher would pick from
it (`--live` also reads RecompLauncher's catalog and says what it would pick).

Then `python release/update_tools.py sign dist/<folder>` signs the update feed, with the private half of this
project's key (kept outside the repository: `MM8_UPDATE_KEY` names it, or
`%USERPROFILE%\.config\mega-man-8-recomp\update-signing.key`).

## What a player does

1. Starts the program, and chooses **Choose disc…**: the image of their Mega Man 8 (USA) Saturn disc, its `.cue`
   file with the `.bin` files beside it, or an `.iso`.
2. A downloaded launcher asks where it is to live: installed for this Windows user (with a Start menu shortcut), or
   portable (everything in a `Data` folder beside it).
3. Waits while the game is built: two to three minutes on a fast PC once the build tools are there.
4. Clicks **Play**.

The player's other discs of the game, if they have them ([OTHER_DISCS.md](OTHER_DISCS.md)), are found beside the
Saturn disc (in the same folder, in the folders inside it or in the folders beside it), or added on the Build & updates
page with **Add disc…** (**Forget added** forgets those). Each is told by what it is: Mega Man 8 for the PlayStation
(USA, SLUS-00453), Rockman 8: Metal Heroes for the PlayStation (Japan, SLPS-00630) and Rockman 8 for the Saturn
(Japan, T-1214G). The page lists the four discs and where each was found. The launcher keeps the Saturn disc and those
added by hand in `launcher.ini`, and gives the game the others in the environment variable `MM8_DISCS` as it starts
(clearing the variables earlier versions used, `MM8_PSX_DISC` and `MM8_VOICE_DISC`, so the game is given only these).
The Saturn disc is a `.cue` or an `.iso`, as the setup reads it; the other discs may also be the `.bin` of the first
track, an `.mds` or an `.mdf`, as the game and RecompLauncher take them.

The first build needs the internet: for the build tools (one pinned pack, about 200 MB, checked against its SHA-256;
a copy of the same version another recomp project put on the PC is used instead). Every build needs it a little: for
the shader files (14 MB, checked the same: [The shader files](#the-shader-files)) and for the sources of two small
libraries the toolkit's build fetches. About 1 GB of disk is used, most of it the tools. The disc images are only ever
read, and are needed every time the game is played.

## Where things are kept

| | Installed (Windows) | Portable | Linux, installed |
| --- | --- | --- | --- |
| The launcher | `%LOCALAPPDATA%\Programs\Mega Man 8 Recomp\<build>\Mega Man 8 Recomp.exe` | the program's folder | `~/.local/bin/mega-man-8-recomp` |
| Your files: `launcher.ini` (the discs, the window), `settings.ini` (the game's settings), `saves/` | `%APPDATA%\Mega Man 8 Recomp` | `Data` beside the program | `~/.local/share/mega-man-8-recomp` |
| What can be made again: `Installations/<16 digits>/T-1216H/` (the build), `Tools/`, `Source/`, `logs/` | `%LOCALAPPDATA%\Mega Man 8 Recomp` | `Data` | the same as your files |

An installed launcher records its folder and version under `HKCU\Software\Mega Man 8 Recomp`; it has no entry in
Windows' list of installed apps, and is removed by deleting its three folders and the Start menu shortcut (back up
`saves` first). The digits under `Installations` name what a build is made from (the setup scripts, the game's
sources, the toolkit, the recordings, `VERSION`): a launcher made from other sources builds the game again, keeps the
previous build, and removes older ones. The building itself is done in `mm8-<8 digits>` in Windows' temporary folder
(`%TEMP%`, or the folder `MM8_BUILD_TEMP` names), as the build's paths go some 120 characters deeper than the folder
it is in; only the game program is kept in `Installations`.

A launcher before v0.1.9 kept everything in `%LOCALAPPDATA%\Mega Man 8 Recomp` (Linux: `~/.local/share/Mega Man 8
Recomp`), with the installed launcher alone in `%LOCALAPPDATA%\Programs\Mega Man 8 Recomp`. The first start of v0.1.9
moves your files to their new place, leaves a link where the old folder was, writes every step to `logs\moved.log`,
and says once where they went. Its Options page's choices move into the game's `settings.ini`: widescreen, smooth
motion, and the two questions (high-quality movies; Japanese voices, now Voices); its full screen choice becomes Window mode; the
discs it kept are read as they are. A v0.1.8 launcher takes v0.1.9 through its own updater; a v0.1.9 launcher
downloaded and opened by hand asks to update the installed one.

## On Linux

The `Mega-Man-8-Recomp-v<version>-Linux-x64.tar.gz` file holds the folder `Mega-Man-8-Recomp/`. Unpack it and start
`mega-man-8-recomp` in it: the first time, it asks where it is to live. **Install** copies it to
`~/.local/bin/mega-man-8-recomp`, with an entry in your applications menu, and keeps its files in
`~/.local/share/mega-man-8-recomp`; **Keep it here** puts everything beside the program. `mega-man-8-recomp help`
lists what it does from a terminal (`setup`, `play`, `verify`, `folders`, ...). A launcher of an earlier version found
installed is offered the update.

It runs on any 64-bit x86 Linux with glibc 2.35 or newer: Ubuntu 22.04 and later, Fedora 36 and later, Debian 12,
Arch, SteamOS 3 (in desktop mode on a Steam Deck). SDL opens X11 or Wayland, and the sound system, itself. The setup
(`scripts/prepare_linux.sh`) needs the internet the first time, for the Linux build-tool pack: about 830 MB to download
and 2.6 GB unpacked, with its own compiler and system root, so nothing from your distribution is needed but `curl` or
`wget` and something to unpack it. A copy of the same pack another recomp project put on the PC is used instead.

## The pages

- **Home**: Choose disc…, Build game or Play, whichever is next, and how far a build is.
- **Gameplay**: where the game saves, Open saves folder, and the keys the game keeps while playing. None of this
  game's settings is there.
- **Controls**: Rumble (Off, Low, Medium, High), Run-ahead (Off, 1 frame, 2 frames), Touch controls (Automatic, On,
  Off), and what each Saturn button is on a keyboard and on a gamepad.
- **Display**: Window mode (Windowed, Fullscreen, Borderless), Window size (2x to 6x), Scaling mode (Fit, Whole
  pixels, Stretch), Frame rate (Original (60 fps), 120, 180 or 240 fps: [SMOOTH_MOTION.md](SMOOTH_MOTION.md)), Aspect
  ratio (Original (4:3), Widescreen (16:9, experimental) or Square pixels: [WIDESCREEN.md](WIDESCREEN.md)), VSync,
  CRT output (Off, TV, Arcade monitor) and CRT screen (Auto, Main, Second, Third, Fourth).
- **Graphics**: Scaling filter (Sharp, Smooth, or one of RetroArch's shaders: CRT Geom, CRT Lottes, CRT Royale, CRT
  Guest, CRT Light, four kinds of scanlines, xBRZ, ScaleFX, Your own) and High-quality movies (On or Off): a
  PlayStation disc's movies in place of the Saturn's.
- **Audio**: Voices (Japanese or English), and Tengu Man's stage music (PlayStation or Saturn)
  ([OTHER_DISCS.md](OTHER_DISCS.md)). While no Japanese disc is there, the page says that Japanese needs one.
- **Build & updates**: Build again, Set up from disc…, Choose installation folder…, the log, the Read me, the version,
  the four discs with Add disc… and Forget added, and on Windows Check for Updates… and Check for launcher updates
  automatically.

Every setting is kept in the game's own `settings.ini`, so the launcher, the game's menu (Esc while playing) and
RecompLauncher show and change the same choice. Window mode is there too (an earlier launcher kept it in
`launcher.ini`); F11 and Alt+Enter switch it while playing, and keep it. Window size, CRT output and CRT screen take
effect when the game next starts. The keys and a gamepad's buttons are shown on Controls as the game first has
them; neither this launcher nor the game's menu changes them yet ([Not there yet](#not-there-yet)). A choice the
discs cannot give changes nothing until they can: without a PlayStation disc the movies and Tengu Man's tune are the Saturn's, and
without a Japanese disc the voices are English.

## Settings in three places

Every setting a player can change is in three places, under the same name, choices and default: the game's menu, this
launcher and RecompLauncher (the shared launcher's `docs/RULES.md` and `docs/SETTINGS.md`), all three reading and
writing the same key of `settings.ini`. The menu's tabs are the standard's: the Saturn runtime gives each setting its
tab, name and choices (`satrecomp/port/settings_standard.cpp`), and the shared launcher's `consoles/saturn.json`
offers the same. `tests/test_menu_settings.py` checks it on a built game, which lists its menu's rows with
`--list-menu`: each setting on the same tab, at the same place, under the same name, with the same choices in the
same order, each kept as the same value of `settings.ini`, and the same default, in the menu, in this launcher and
(but the values, which it gives as Play options) in `recomplauncher.json`; and every word of the menu drawn by its
font.

Window size's choices are written 2x to 6x, not 2× to 6×, in all three places: the menu's dot font has no ×, and
the standard (`docs/SETTINGS.md`) writes x then, alike in all three.

A `settings.ini` from an earlier version is read into today's keys once, by the launcher (the profile's `moves`) and
by the game as it starts: Scaling's Whole pixels and Picture shape's whole window become Scaling mode, Scaling's
Smooth and the Shader become Scaling filter, Picture shape's square pixels become Aspect ratio's Square pixels, and
Full screen as borderless becomes Window mode's Borderless. `launcher.ini`'s `fullscreen` line becomes Window mode.

## Updates

The Windows launcher updates itself through [WinSparkle](https://github.com/vslavik/winsparkle) 0.9.4. Each release
carries an update feed, `appcast.xml`, signed with this project's own Ed25519 key; the launcher checks the feed and the
program it names with the public half, [`release/update-public-key.txt`](../release/update-public-key.txt), built into
it. The launchers from v0.1.0 on take an update the same way (the new program is started with `--apply-update` and
takes the old one's place). A launcher RecompLauncher manages leaves its updates to RecompLauncher. On Linux,
download the new tarball and start the program in it: it offers to update the installed one.

## For RecompLauncher, and for scripts

```text
--prepare-content --game=DISC [--other-disc=DISC ...]
--play [--game=DISC] [--other-disc=DISC ...] [--windowed|--fullscreen|--borderless] [--window-size=2x|3x|4x|5x|6x]
       [--scaling-mode=fit|whole|stretch] [--smooth-motion=menu|off|120|180|240] [--aspect=4:3|16:9|square]
       [--vsync=off|on] [--crt-output=off|tv|arcade] [--crt-screen=auto|main|second|third|fourth]
       [--rumble=off|low|medium|high] [--run-ahead=off|1|2] [--touch-controls=automatic|on|off]
       [--scaling-filter=sharp|smooth|crt-geom|crt-lottes|crt-royale|crt-guest|crt-light|scanlines-light|scanlines-strong|scanlines-ossc|scanlines-dark|xbrz|scalefx|your-own]
       [--movies=playstation|saturn] [--voices=japanese|english] [--tengu-music=playstation|saturn]
--verify [--game=DISC] [--other-disc=DISC ...]
```

`--game` is the Saturn disc (`--disc=DISC` too); each `--other-disc` is told by what it is, any of the three on any
line, and an empty one, a disc RecompLauncher was not given, is passed over. `--prepare-content` builds with no
window and prints `progress <0..1> <text>` lines. `--play` starts the game and waits for it; the discs given are for
that start alone. A setting given to `--play` is written to the game's `settings.ini` (the window for that start
alone; the word `menu` RecompLauncher's earlier profile passed leaves it as it is). `--verify` runs the built game's
first 600 frames with no window. With `RECOMPLAUNCHER=1` or `RECOMPLAUNCHER_DATA` set, the folder RecompLauncher
names takes the place of both of yours.

[`recomplauncher.json`](../recomplauncher.json) tells [RecompLauncher](https://recomplauncher.com) all of this: what
to ask the player for (the Saturn disc, and on three lines of their own the other discs, any on any line, as a `.cue`,
the `.bin` of the first track, an `.mds` or `.mdf`, or an `.iso`), the setup step, how to start the game, where saves,
settings and logs are, and its settings (window, aspect ratio, smooth motion, scaling, VSync on Display; high-quality
movies on Graphics; Voices and Tengu Man's stage music on Audio), each of the game's with In-game setting
first. Its `dumps` entry is Redump's record of the disc's data track (Track 1 of T-1216H, the Anniversary Collector's
Edition), for RecompLauncher's verified badge. Its `prepare.done` names the folder a build is made in: `python
release/package.py --write-manifest` rewrites it when what a build is made from changes, and the packager refuses to
package while it is behind.

### Which file RecompLauncher installs

| System | File | What it is |
| --- | --- | --- |
| Windows x64 | `Mega-Man-8-Recomp-Windows-x64.exe` | The launcher alone: what players download, and what its own updater names, so its name never changes |
| Windows x64 | `Mega-Man-8-Recomp-v<version>-Windows-x64.zip` | The same program with `recomplauncher.json` beside it |
| Linux x64 | `Mega-Man-8-Recomp-v<version>-Linux-x64.tar.gz` | The folder `Mega-Man-8-Recomp/`: the Linux program (mode 755), `recomplauncher.json`, the documents and the notices |

Beside them are `SHA256SUMS` and the update feed `appcast.xml`, which RecompLauncher never takes for a build. Only
stable releases are made.

RecompLauncher picks a file for a PC from the words in the names, unless the game's entry in its catalog has a pattern
for that system, `assets.<system>`. These patterns live in the catalog on recomplauncher.com; nothing in this
repository sets them. On 2026-12-15 the entry (`mm8recomp`) had `{"windows": "Mega-Man-8-Recomp-Windows-x64.exe",
"linux": "Mega-Man-8-Recomp-*-Linux-x64.tar.gz"}`: both still pick this version's files. The shared launcher's
releases are installed from the zip, whose pattern ([`release/launcher-catalogs.json`](../release/launcher-catalogs.json))
is to be asked for.

## The shader files

The Scaling filter's shaders are drawn by [librashader](https://github.com/SnowflakePowered/librashader), a library the
game opens beside itself, from RetroArch's presets in a `shaders` folder there. With neither beside the game, choosing
a shader changes nothing and nothing says why (v0.1.8 and earlier: issue 2). The build tools a setup brings cannot make
the library (it is written in Rust), and a launcher carries no programs, so both are one more pinned download:
`shader-files-1.zip`, a file of this repository's `shader-files-1` release (a pre-release, so it is never the latest
one, which the update feed and the catalogs read). `scripts/build_game.py` downloads it with the build tools' CMake
before anything is built, checks it against its SHA-256, and puts beside the game the library for its system
(`librashader.dll` or `librashader.so`), `shaders/` and their licenses in `Notices/`; then it opens the library as the
game will and stops unless it is the version the game is made for. If the archive cannot be had, the setup stops there,
before anything is built, and a build that is already there stays as it was. `MM8_TOOL_ARCHIVES`, a folder that already
has the archive, is used in place of the download and checked the same. A developer's build (`tools/dev.py`) gets none
of this: unpack the archive's `shaders` folder and its system's library beside `build/megaman8-dev/megaman8.exe`.

`release/shader_files.py` makes the archive, from the versions the toolkit names (`satrecomp/tools/librashader.sh`):
librashader's C API with its OpenGL runtime alone, built once on Windows (Rust, MinGW-w64's GCC) and once on Linux
(Rust, the Linux build-tool pack's compiler and system root, so it asks for no newer C library than the game), and
the eleven presets with every file they use. It refuses a library that needs anything its system does not have of its
own, that does not load, or that still has a path of the PC it was built on. When the toolkit moves to another
librashader or its presets change: make the archive again under the next number, publish it as that number's
pre-release, and give `scripts/build_game.py` its name, size and SHA-256.

## Checks

`python -B -m unittest discover -s tests -p "test_*.py"` runs the shared launcher's checks of this game
(`tests/test_shared_launcher.py`): the copy of the launcher, the profile, `recomplauncher.json`, what the packages
carry, the release check and the update feed. `tests/test_shader_files.py` checks what a setup takes from the shader
files' archive and what it refuses; with `MM8_CHECK_DOWNLOADS=1` it also downloads the published archive and checks it
against its SHA-256, as this repository's CI does. `tests/test_menu_settings.py` checks the game's menu against
this launcher's settings and RecompLauncher's ([Settings in three places](#settings-in-three-places)); it needs a
built game, named by `MM8_PROGRAM`, and is skipped without one (CI builds one on Linux). The shared launcher's own
tests (in its repository) build both launchers for a made-up Saturn game and draw their pages.

## Not there yet

- The Windows program is not signed (Windows SmartScreen may warn about it).
- A `.chd` image is refused by the setup's disc check, though the game itself reads one.
- The game program is not a Unicode program, so Windows gives it its paths in the PC's code page for such programs.
  Accented letters in a folder's name are fine on a Western PC. With letters that code page lacks, a disc image is
  given to the game by its folder's short name, where the drive keeps short names, and refused with a message where
  it does not.
- No entry in Windows' list of installed apps: an installed launcher is removed by hand (above).

Where the game's menu does not follow the shared launcher's `docs/IN_GAME_MENU.md` and `docs/RULES.md` yet. The menu
is the Saturn toolkit's, drawn by recomp-common, a library of someone else's that the standard says is changed at its
source and never in a copy; all of this is the same in the maintainer's other Saturn recomps, and was so in v0.1.8:

- **Keys and buttons cannot be changed** by a player: not on this launcher's Controls page, which shows them, and not
  in the menu, which has no Keyboard keys or Controller buttons page. The game reads them from `settings.ini`
  (`[keyboard1]`, `[gamepad1]`: `satrecomp/port/bindings.h`), where only the toolkit's own launcher (`python
  tools/dev.py launcher`) writes them. Under the rules that is a hidden setting. The shared launcher's Controls page,
  and its help on Linux, say they are set in the game's menu, which is not so.
- **Rows of the menu alone.** Speed and Mute (Gameplay) are for one run and in no other place; the standard's are
  Game speed and Volume, kept, in all three places. Set reset point and Go to reset point (Gameplay) and CRT
  picture (Display: the picture's size and place on a CRT, set on the CRT itself) are commands, not settings.
  `tests/test_menu_settings.py` names these rows, so that another one fails the check.
- **The keys the game keeps.** F2 and F3 set the reset point and go back to it, F4 (or P) stops the game, F8 (or O)
  goes on a frame, F9 loads a state, − and = change the speed, and Tab opens the menu as F1 and Esc do. The
  standard has F2 for the next scaling filter, F8 for Quick load and F9 for a problem report, keeps F3 and F4 free,
  and puts a port's own actions on Ctrl or Shift.
- **Words.** The command row says Save state, Load state, Reset game and Quit game (Save, Load, Reset and Quit where
  it is narrow), without their keys; the standard says Quick save and Quick load. The texts call it the game's menu,
  not the quick menu. Aspect ratio's "Widescreen (16:9, experimental)" has a word the standard's "Widescreen (16:9)"
  has not.
- **Messages.** A state saved or loaded shows no line over the game, and what fails (a state, a shader that does not
  load) is written to the log only. The reset point's lines are in capitals.
