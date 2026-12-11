# The Windows launcher

Part of [Mega Man 8 Recomp](../README.md).

One program, `Mega-Man-8-Recomp-Windows-x64.exe`, that carries this repository's sources, has the
game built from your own disc on your PC, and starts it. Nothing of the game is in it. It is the
kind of launcher [Command Mission Recomp](https://github.com/desmou/MMXCMRecomp) has, and its window
and packaging code came from there.

There is no download of it yet: the port is not released. This page is for building and trying it.

## Building it

With the build tools on the search path (clang++ of an LLVM-MinGW toolchain with its windres, and
zlib; the `cmake-clang-v1` pack's `env` script sets all of it):

```sh
python launcher/package.py
```

writes `dist/<version>-<sixteen digits>/Mega-Man-8-Recomp-Windows-x64.exe`, about 3 MB, and beside
it `Mega-Man-8-Recomp-v<version>-Windows-x64.zip`: the same program with `recomplauncher.json`, for
RecompLauncher (below). What goes
into it is the files git tracks here that a player's build or the Read me button needs
(`launcher/package.py` lists them, and refuses the file types of disc images, saves and programs);
`python launcher/package.py --check` says how many without building.

## What a player does

1. Puts the program in a folder of its own, such as `C:\Games\Mega Man 8`, and starts it.
2. Clicks **Choose disc…** and picks the image of their Mega Man 8 (USA) Saturn disc: its `.cue`
   file with the `.bin` files beside it, or an `.iso`.
3. Waits while the game is built: two to three minutes on a fast PC. The window shows how far it is.
4. Clicks **Play**.

The first build needs the internet: for the build tools (one pinned pack, about 200 MB, checked
against its SHA-256; a copy of the same version that another recomp project already put on the PC is
used instead), and for the sources of two small libraries the toolkit's build fetches, each pinned
the same way. About 1 GB of disk is used, most of it the tools.

The disc image is only ever read, and is needed every time the game is played.

## Where things are kept

Everything is in `Data`, beside the program:

| Path | What |
| --- | --- |
| `Data/Source/<16 digits>/` | The sources, unpacked from the program |
| `Data/Tools/` | The build tools, if the PC had none to share |
| `Data/Installations/<16 digits>/T-1216H/` | What is built from the disc: `native/megaman8.exe`, and `ready` once it has been built and started |
| `Data/launcher.ini` | The disc chosen, and the Options page's choices |
| `Data/settings.ini`, `Data/saves/` | The game's own settings, and its saves |
| `Data/logs/` | `setup.log` and `play.log` |

The digits under `Installations` name what a build is made from (the game's sources, the toolkit,
the recordings, the build scripts). A launcher made from other sources builds the game again and
then removes the older build.

## The pages

- **Home**: Choose disc…, Build game or Play, whichever is next, and how far a build is.
- **Options**: widescreen (marked experimental: [WIDESCREEN.md](WIDESCREEN.md)), starting in full screen, smooth motion
  ([SMOOTH_MOTION.md](SMOOTH_MOTION.md)), and PlayStation movies, from your PlayStation disc
  ([PSX_MOVIES.md](PSX_MOVIES.md)). They are used the next time the game starts. The rest of the
  game's options are in its own menu, which Esc opens while playing.
- **Controls**: what each Saturn button is on a keyboard and on a gamepad.
- **Build**: Build again, Choose another disc…, the log, the Data folder and the Read me.

## For RecompLauncher, and for scripts

```text
--prepare-content [--game=DISC] [--rebuild]
--play [--game=DISC] [--fullscreen|--windowed] [--aspect=16:9|4:3]
       [--smooth-motion=menu|off|120|180|240] [--psx-disc=DISC]
```

`--prepare-content` builds with no window and prints `progress <0..1> <text>` lines; a disc that is
not the right one gets `wrong-input game <reason>` and exit code 2. `--play` starts the game and
waits for it. With `RECOMPLAUNCHER=1` or `RECOMPLAUNCHER_DATA` set, the folder RecompLauncher names
takes the place of `Data`.

[`recomplauncher.json`](../recomplauncher.json), at the top of this repository, tells
[RecompLauncher](https://recomplauncher.com) all of this: what to ask the player for (the Saturn
disc, and the PlayStation disc if they want its movies), the setup step, how to start the game,
where saves, settings and logs are, and the options it shows (window, aspect ratio, smooth motion).
It reaches players only in the release zip, so both the zip and the program go in every release.
Its `prepare.done` names the folder a build is made in, which changes whenever what a build is made
from does: `launcher/package.py` refuses to package while the file is behind, and says what to
write. To try it, unpack the zip into a folder and add that folder in RecompLauncher under
Settings → Developers → Developer tools → Add a build.

This program does not update itself, with RecompLauncher or without.

Starting the program with the path of a disc image (or dropping the image on it) opens the window
and sets the game up from that disc.

## Trying it without a window

```text
--screenshot PREFIX [PERCENT] [building]    each page as PREFIX-<page>.png
--selftest PREFIX DISC                      a whole setup, as a click on Choose disc… starts it
```

Neither shows a window. `MM8_DATA` names another folder than `Data` for a test, and
`MM8_TOOL_CACHE` another place for the tools.

## Not there yet

- A `.chd` image is refused by the setup's disc check, though the game itself reads one.
- The game program is not a Unicode program, so Windows gives it its paths in the PC's code page for
  such programs. Accented letters in the launcher's folder or the disc's are fine on a Western PC.
  With letters that code page lacks (Japanese on a Western PC, say), a disc image is given to the
  game by its folder's short name, where the drive keeps short names, and refused with a message
  where it does not; a launcher folder with such letters is refused by the setup, with a message
  that says to move it. The toolkit also reads part of the settings path as UTF-8, and stops on an
  accented one: the launcher starts the game in its Data folder and names `settings.ini` from
  there, which avoids it. Both want mending in the toolkit (a UTF-8 code page for the game program
  would do it).
- Keys and buttons cannot be changed in this launcher. The toolkit's own launcher (`make launcher`,
  or `python tools/dev.py launcher`) has a page for it.
- No updater, no Start menu installation, no artwork of its own beyond what it draws: those wait
  for a release.
- The setup's `prepare_windows.ps1` shows no progress while the tools download.
