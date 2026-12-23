# Mega Man 8 Recomp

[![GitHub stars](https://img.shields.io/github/stars/desmou/MM8Recomp?style=flat)](https://github.com/desmou/MM8Recomp)
[![Windows and Linux preview](https://img.shields.io/github/v/release/desmou/MM8Recomp?label=Windows%20%26%20Linux%20preview&color=blue)](https://github.com/desmou/MM8Recomp/releases/latest)
[![GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue)](LICENSE)
[![CI](https://github.com/desmou/MM8Recomp/actions/workflows/ci.yml/badge.svg)](https://github.com/desmou/MM8Recomp/actions/workflows/ci.yml)

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

An unofficial native PC port, in progress, of the Sega Saturn version of *Mega Man 8* (USA, 1997),
made by static recompilation on [satrecomp](https://github.com/tmcleroy/satrecomp). The game's SH-2
code is translated to C++ ahead of time and runs on satrecomp's own machine: no emulator and no BIOS
image is part of the port.

> **An early preview, built on your own computer.** The game starts, its movies, title and menus
> run, and the opening stage and the first four robot masters' stages have been played, to a boss
> beaten and its weapon got. The other stages have only been seen at their starts, in runs with no
> window. Widescreen is experimental. No game is downloaded: on Windows and Linux,
> [the launcher](https://github.com/desmou/MM8Recomp/releases/latest) builds the port on your own
> computer from this source and your own disc; elsewhere you build it yourself
> ([Playing](#playing)). See [Status](#status) for what is wrong
> and what has not been looked at.

**No game files are included.** You need a disc image you made from your own *Mega Man 8* (USA)
Saturn disc. This project cannot help you find game files.

## What the port adds

All of it is optional and off until asked for. With everything off the game runs as it did on the
Saturn.

- **Widescreen (experimental).** The title and the stages fill a 16:9 picture, with more of the
  stage at both sides. It is not finished: some rooms are not in the middle of the picture, and
  some scenery is drawn wrongly at a stage's ends. The known issues are listed in
  [docs/WIDESCREEN.md](docs/WIDESCREEN.md).
- **Smooth motion on a 120 Hz screen.** A picture in between each two of the game's 60 a second,
  made from what the port knows has moved and not guessed from the pictures. Original by default:
  Frame rate on the Display tab, 120, 180 or 240 fps ([docs/SMOOTH_MOTION.md](docs/SMOOTH_MOTION.md)).
- **Rumble.** The Saturn's pad had no motor, so this is new: a gamepad that can rumble shakes when Mega
  Man is hurt, harder when he loses a life, lightly when he fires a fully charged shot, with a tap when a
  shot destroys an enemy or hits a boss, and long when a boss is beaten. High by default; Rumble on the
  Controls tab makes it Medium, Low or Off.
- **High-quality movies and Japanese voices**, for a player who has other discs of the game too: add
  them, and choose each on its tab ([docs/OTHER_DISCS.md](docs/OTHER_DISCS.md)). A PlayStation disc's movies
  keep more of what moves fast ([docs/PSX_MOVIES.md](docs/PSX_MOVIES.md)); a Japanese disc, the Saturn's
  or the PlayStation's, gives the spoken lines and the movies in Japanese, with the English text (an
  undub: [docs/JAPANESE_VOICES.md](docs/JAPANESE_VOICES.md)). A PlayStation disc also gives Tengu Man's
  stage the PlayStation's tune for it, a different one from the Saturn's; Tengu Man's stage music on the
  Audio tab switches between the two.
- **What satrecomp gives every port:** a menu in the game (Esc), run-ahead against input lag, save
  states, pause and speed ([satrecomp/docs/FEATURES.md](satrecomp/docs/FEATURES.md)). Its own
  launcher also sets the keys and a gamepad's buttons; the launcher of the releases does not yet
  ([Controls](#controls)).

## Settings

Every setting is in three places, under the same name, with the same choices and default: the launcher's
tabs, the game's menu (Esc while playing) and RecompLauncher's settings. A change takes effect at once,
but Window size, CRT output and CRT screen take effect when the game next starts, and Voices from the
next scene or movie.

| Tab | Settings |
| --- | --- |
| Controls | Rumble (Off, Low, Medium, High), Run-ahead, Touch controls |
| Display | Window mode (Windowed, Fullscreen, Borderless), Window size (2x to 6x), Scaling mode (Fit, Whole pixels, Stretch), Frame rate (Original (60 fps), 120, 180 or 240 fps), Aspect ratio (Original (4:3), Widescreen (16:9, experimental), Square pixels), VSync, CRT output, CRT screen |
| Graphics | Scaling filter (Sharp, Smooth, CRT and scanline shaders, xBRZ, ScaleFX, your own), High-quality movies |
| Audio | Voices (Japanese, English), Tengu Man's stage music (PlayStation, Saturn) |

Window size counts times the Saturn's 240 lines, written 2x to 6x: the menu's letters have no ×,
and the standard writes x then.

## The disc

| Header field | Value |
| --- | --- |
| Product number | `T-1216H` |
| Version | `V1.000` |
| Release date | `19970109` |
| Area | `U` |
| Tracks | track 1 data (MODE1/2352), track 2 audio |

Other releases (Japan's *Rockman 8*, Europe) are not what this is made from and have not been tried.

## Playing

You need:

- Your disc as an image file: a `.cue` with its `.bin` files, or a `.chd`.
- The tools to build with: Git, CMake, Ninja, Python 3, a GCC or clang C++20 compiler (MinGW-w64
  on Windows; not MSVC), SDL 3 and zlib.
  - Windows: [MSYS2](https://www.msys2.org/) has all of it. In its MINGW64 shell:
    `pacman -S --needed make git mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja mingw-w64-x86_64-python mingw-w64-x86_64-sdl3 mingw-w64-x86_64-zlib`
  - macOS: `brew install cmake ninja sdl3`
  - Linux: your distribution's packages; SDL 3 built from its source where there is no package.

Then, on Windows:

```sh
git clone https://github.com/desmou/MM8Recomp
cd MM8Recomp
python tools/dev.py --disc "C:/path/to/Mega Man 8 (USA).cue" prepare
python tools/dev.py launcher
```

On Linux and macOS, with make (which MSYS2 has too). `local.mk` says where your disc image is; git
ignores it:

```sh
git clone https://github.com/desmou/MM8Recomp
cd MM8Recomp
echo 'DISC = /path/to/Mega Man 8 (USA).cue' > local.mk
make
make record ARGS="--headless --frames 9000 --movie games/megaman8/movies/title_and_menu.txt"
make record ARGS="--headless --frames 9000 --movie games/megaman8/movies/opening_stage.txt"
make
make launcher
build/megaman8/megaman8-launcher
```

What these do: a fresh tree has no translated code, because that is made from your disc. The first
build runs all of the game's code in an interpreter. The two recordings in
`games/megaman8/movies/` (button presses, nothing of the game's) are then played with no window,
and the code they reach is recorded; the next build has that code translated. `prepare` does all of
it and builds the launcher, in about three minutes on a fast PC. Code that no recording reached
still runs, in the interpreter.

In the launcher, choose your disc image (it is checked against the disc this port is made from, and
only ever read), switch on what you like, and press Play. The launcher keeps your settings and
saves in a folder of your own, which its first page shows; they stay when you build again.

What has been tried: the Windows steps, with clang, from a fresh clone to a game that passes the
toolkit's checks, and both programs started with nothing but Windows on the search path. With
MSYS2's GCC, and on Linux and macOS, only the building is tried, by this repository's CI, which has
no disc. Nobody has played there yet.

On Windows and Linux there is also a launcher, the one the maintainer's recomps share (from v0.1.9): one program
that does the build for a player, in a window, from nothing but their disc. From the
[latest release](https://github.com/desmou/MM8Recomp/releases/latest), download
**Mega-Man-8-Recomp-Windows-x64.exe** on Windows, or on Linux
**Mega-Man-8-Recomp-v&lt;version&gt;-Linux-x64.tar.gz** and unpack it (any distribution with glibc 2.35 or
newer, SteamOS included; new in v0.1.5). Open it and click **Choose disc…**; [docs/LAUNCHER.md](docs/LAUNCHER.md) says
what it does and how it is built. On Linux it has set the game up from a disc on Ubuntu 24.04 (under WSL), and the
game it built ran its first 600 frames with no window, but nobody has played with it on Linux yet.

### Controls

| | Keyboard | Gamepad |
| --- | --- | --- |
| Directions | Arrow keys | D-pad |
| Start | Enter | Start |
| A, B, C | Z, X, C | West, south and east buttons |
| X, Y, Z | A, S, D | Left shoulder, north button, right shoulder |
| L, R | Q, E | Triggers |

The game's own Option Mode says what each Saturn button does. Keys and buttons are changed on the
Controllers page of the toolkit's own launcher (`python tools/dev.py launcher`), which keeps them in
`settings.ini`; the launcher of the releases and the game's menu have no page for them yet
([docs/LAUNCHER.md](docs/LAUNCHER.md#not-there-yet)). While playing: Esc opens the menu, F11 switches
full screen, F12 saves a picture; F5 and F9 save and load a state, and P pauses.

### Starting the game by hand

```sh
python tools/dev.py run -- --widescreen --features smooth_motion=1    # or: make run ARGS="..."
```

This way saves go to `work/megaman8/backup.bin` and what you choose in the menu is not kept.
`build/megaman8/megaman8 --help` lists every option.

## Status

Played in a window on Windows through the opening stage, where it runs well. Everything else here
is from runs with no window, driven by the input recordings in `games/megaman8/movies/`.

| | |
| --- | --- |
| Start-up | Starts with no BIOS image; reads the disc's files; both CPUs run. |
| Movies | The Capcom logo, the opening movie and the movie a new game starts with play, with sound, and the picture is whole. (It was striped until the toolkit learned vertical cell scroll: see below.) |
| Title and menus | The title screen and the weapon menu look right. |
| The game | The opening stage and the first four robot masters' stages (Frost Man, Clown Man, Tengu Man, Grenade Man) have been played by hand in a window, up to a boss beaten, the weapon got and the stage clear screen. The other stages have been seen at their starting points only, in runs with no window. Transparency between the layers (water, glass, light) is drawn. |
| Translation | Every block those runs reach is translated; the toolkit's check finds the translated code and the interpreter the same for 9,000 frames, and two runs alike. |
| Sound | Comes out through the movies, the title and the stage. Not checked against a console. |
| Widescreen | **Experimental**, optional. The title and the stages fill a 16:9 picture. Played by hand in the first four robot masters' stages, with faults found there; four are open: [docs/WIDESCREEN.md](docs/WIDESCREEN.md#known-issues). |
| PlayStation movies | Optional, for a player who also has a PlayStation disc: its movies are shown in place of the Saturn disc's, and keep more of what moves. Two of the five movies seen in the game: [docs/PSX_MOVIES.md](docs/PSX_MOVIES.md). |
| Japanese voices | Optional, for a player who also has a Japanese disc: the spoken lines and the movies in Japanese. Seen in runs with no window in the opening, the opening stage's scenes and the second movie; not yet listened to by a person: [docs/JAPANESE_VOICES.md](docs/JAPANESE_VOICES.md). |
| Tengu Man's music | Optional, for a player who also has a PlayStation disc: its tune for Tengu Man's stage in place of the Saturn's, played from the disc's instruments and score. Checked in runs with no window (its notes and timing, its loudness against the Saturn's, a life lost, save states, run-ahead, a change of choice during the stage); not yet listened to by a person: [docs/OTHER_DISCS.md](docs/OTHER_DISCS.md#tengu-mans-stage-music). |
| Smooth motion | Optional, for a 120 Hz screen: a picture in between each two of the game's 60 a second, with the backgrounds and the sprites part of the way, and what moves at a steady speed going the same distance in every picture. Measured in pictures written to files and in the timing of a real window. By eye, the first version was found better than without; the even steps and the shorter wait came after and have only been measured: [docs/SMOOTH_MOTION.md](docs/SMOOTH_MOTION.md). |
| Rumble | On by default, and can be turned off. Hurt, a life lost, a boss hit and beaten: read from Mega Man's and the boss's life once a frame. A full charged shot and an enemy destroyed: caught in the game's code where they happen. Each moment checked in runs with no window in the opening stage and at its boss. The first four were felt on a real gamepad in that fight (v0.1.6); the lengths have since been matched to the other Mega Man recomps, and the charged shot and enemy taps are not yet felt. |

Not played by hand yet: the second four robot masters' stages, the middle stage and the tower.
The game writes its save file and the toolkit's save states load (both are how
`tools/devsaves.py` makes its test saves), but saving from the stage clear screen and Continue
have not been played by hand. Not looked at: the CD audio track, and the pause and speed keys.

## Working on the port

The steps of [Playing](#playing) one by one, and the checks:

```sh
make                                          # build/megaman8/megaman8 (interpreter only at first)
make record ARGS="--headless --frames 9000 --movie games/megaman8/movies/opening_stage.txt"
make                                          # translate what was recorded, and rebuild
make check FRAMES=9000 MOVIE=games/megaman8/movies/opening_stage.txt
make run                                      # play, in a window
```

Without make (plain Windows), `tools/dev.py` does the same steps:

```sh
python tools/dev.py build
python tools/dev.py record -- --headless --frames 9000 --movie games/megaman8/movies/opening_stage.txt
python tools/dev.py build
python tools/dev.py check 9000 games/megaman8/movies/opening_stage.txt
python tools/dev.py run
```

`record` without `--headless` records while you play, so that more of the game is translated by the
next build. `check` runs the recording in the interpreter and on the translated code and wants the
same state after every frame, and two runs alike. Generated files go to `work/megaman8/` (the block
database, the translated C++, saves) and builds to `build/megaman8/`. Both are made from the game
and are never committed. [CONTRIBUTING.md](CONTRIBUTING.md) has the rules for changes, and
`tools/audit.sh` checks the files for what must not be in them.

### The toolkit

`satrecomp/` is a copy of the toolkit, made by its `tools/sync-toolkit.sh` and never changed here.
Added to the toolkit for this game, and not in satrecomp's own repository yet:

- Vertical cell scroll on NBG0 and NBG1 (2026-12-10). The movies keep their picture sheared in video
  memory and straighten it with this and line scroll. It is written from how the hardware is
  documented and from what this game's tables hold; it has not been compared with a console or with
  the toolkit's reference build.

- Widescreen without a 3D floor (2026-12-10): a game can say a 2D scene is wide, the margins fit a
  picture 320 dots across, and a polygon the game clears the sprite framebuffer with is widened.

- Pictures in between the game's frames (2026-12-11, two commits), for smooth motion: the
  renderer works out how far each background has moved, takes from the game's sources which
  sprites are which, tells a steady speed from places given in whole dots, and the window shows
  the extra pictures in time with the screen. One of the toolkit's shaders changed for it; its
  compiled form was made again with glslang and SPIRV-Cross built from their public source.

- Rumble (2026-12-14): a game's sources can ask for a player's gamepad to shake, the port offers it
  as a feature, and the window passes it to the gamepad.

A pull request for vertical cell scroll is open at satrecomp
([#49](https://github.com/tmcleroy/satrecomp/pull/49)). The widescreen and smooth motion changes
have not been offered.

## Layout

| Path | What |
| --- | --- |
| `games/megaman8/` | `game.cfg` (the disc this is made from), `movies/` (input recordings for the checks) and `src/` (what has been found out about the game's code, the widescreen, the PlayStation movies, Tengu Man's PlayStation tune, and the sprites' names for smooth motion) |
| `satrecomp/` | A copy of the toolkit, made by its `tools/sync-toolkit.sh`. Never changed here: changes go to a clone of the toolkit's repository and are copied in. `satrecomp/COMMIT` says which commit it is: at present satrecomp `0a17107` with commits on top of it for this project that are not in satrecomp's repository (THIRD_PARTY_NOTICES.md lists them). |
| `docs/` | How widescreen, smooth motion, the PlayStation movies and the Japanese voices work, and what has been seen of each; what the player's other discs give |
| `tools/dev.py` | The build steps for a system without make, `prepare` for a fresh tree, and `launcher` |
| `scripts/` | A player's setup, with no window and no questions: `prepare_windows.cmd` (Windows) and `prepare_linux.sh` (Linux) find or fetch the build tools, and `build_game.py` builds the game from a disc image |
| `release/` | This port's part of the shared launcher (`game.json`: names, colours, the Home page's picture, the discs, the settings), the release notes, the update key's public half, and `package.py`, which builds the launchers ([docs/LAUNCHER.md](docs/LAUNCHER.md)) |
| `src/recomp-launcher/` | A copy of the shared launcher (version 2), taken by `scripts/update_launcher.py`; never changed here. `src/recomp-launcher.txt` says which commit |
| `tools/audit.sh` | Checks that nothing from the game, and no personal path, is among the tracked files; CI runs it |

## License

GPL-3.0-only (see [LICENSE](LICENSE)); third-party code is listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

This project is not affiliated with, endorsed by or sponsored by Capcom or Sega. *Mega Man* is a
trademark of Capcom and *Sega Saturn* a trademark of Sega. Developed with AI assistance (Claude).
