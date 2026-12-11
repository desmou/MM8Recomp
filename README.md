# Mega Man 8 Recomp

An unofficial native PC port, in progress, of the Sega Saturn version of *Mega Man 8* (USA, 1997),
made by static recompilation on [satrecomp](https://github.com/tmcleroy/satrecomp). The game's SH-2
code is translated to C++ ahead of time and runs on satrecomp's own machine: no emulator and no BIOS
image is part of the port.

> **Early work. There is nothing to download and play yet.** The game starts, its movies, title and
> menus run and the opening stage plays, on translated code. See [Status](#status) for what is wrong
> and what has not been looked at.

**No game files are included.** You need a disc image you made from your own *Mega Man 8* (USA)
Saturn disc. This project cannot help you find game files.

## The disc

| Header field | Value |
| --- | --- |
| Product number | `T-1216H` |
| Version | `V1.000` |
| Release date | `19970109` |
| Area | `U` |
| Tracks | track 1 data (MODE1/2352), track 2 audio |

Other releases (Japan's *Rockman 8*, Europe) are not what this is made from and have not been tried.

## Status

Seen in runs with no window, driven by the input recordings in `games/megaman8/movies/`. Nobody has
played it in a window or listened to it yet.

| | |
| --- | --- |
| Start-up | Starts with no BIOS image; reads the disc's files; both CPUs run. |
| Movies | The Capcom logo and the opening movie play, with sound, and the picture is whole. (It was striped until the toolkit learned vertical cell scroll: see below.) |
| Title and menus | The title screen and the weapon menu look right. |
| The game | The opening stage plays: running, jumping, shooting, enemies, scrolling, the life bar. Not seen past it. |
| Translation | Every block those runs reach is translated; the toolkit's check finds the translated code and the interpreter the same for 9,000 frames, and two runs alike. |
| Sound | Comes out through the movies, the title and the stage. Not listened to. |

Known to be missing in the toolkit, and asked for by this game:

- Colour calculation (transparency between the VDP2's layers), asked for on most lines of the stage.

Added to the toolkit for this game, and not in satrecomp's own repository yet:

- Vertical cell scroll on NBG0 and NBG1 (2026-12-10). The movies keep their picture sheared in video
  memory and straighten it with this and line scroll. It is written from how the hardware is
  documented and from what this game's tables hold; it has not been compared with a console or with
  the toolkit's reference build.

Not looked at yet: saves, the CD audio track, the picture drawn by the graphics card, every stage
after the first.

## Building

You need CMake, Ninja, Python 3, a GCC or clang C++20 compiler (MinGW-w64 on Windows; not MSVC),
SDL 3 and zlib. Tell the build where your disc image is, in a file `local.mk` that git ignores:

```make
DISC = C:/path/to/Mega Man 8 (USA).cue
```

A fresh tree has no translated code, because that is made from your disc. The first build runs
everything in the interpreter; running it records the code that runs, and the next build has that
translated.

With make (Linux, macOS, MSYS2):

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

Generated files go to `work/megaman8/` (the block database, the translated C++, saves) and builds
to `build/megaman8/`. Both are made from the game and are never committed.

## Layout

| Path | What |
| --- | --- |
| `games/megaman8/` | `game.cfg` (the disc this is made from) and `movies/` (input recordings for the checks) |
| `satrecomp/` | A copy of the toolkit, made by its `tools/sync-toolkit.sh`. Never changed here: changes go to a clone of the toolkit's repository and are copied in. `satrecomp/COMMIT` says which commit it is: at present satrecomp `0a17107` and one commit on top of it (vertical cell scroll) that is not in satrecomp's repository yet. |
| `tools/dev.py` | The build steps for a system without make |

## License

GPL-3.0-only (see [LICENSE](LICENSE)); third-party code is listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

This project is not affiliated with, endorsed by or sponsored by Capcom or Sega. *Mega Man* is a
trademark of Capcom and *Sega Saturn* a trademark of Sega. Developed with AI assistance (Claude).
