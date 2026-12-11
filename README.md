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

Played in a window on Windows through the opening stage, where it runs well. Everything else here
is from runs with no window, driven by the input recordings in `games/megaman8/movies/`.

| | |
| --- | --- |
| Start-up | Starts with no BIOS image; reads the disc's files; both CPUs run. |
| Movies | The Capcom logo and the opening movie play, with sound, and the picture is whole. (It was striped until the toolkit learned vertical cell scroll: see below.) |
| Title and menus | The title screen and the weapon menu look right. |
| The game | The opening stage plays: running, jumping, shooting, enemies, scrolling, the life bar. Not seen past it. |
| Translation | Every block those runs reach is translated; the toolkit's check finds the translated code and the interpreter the same for 9,000 frames, and two runs alike. |
| Sound | Comes out through the movies, the title and the stage. Not checked against a console. |
| Widescreen | Optional (`--widescreen`, or the Display page of the menu that Esc opens). The title and the stages fill a 16:9 picture: see below. |

Known to be missing in the toolkit, and asked for by this game:

- Colour calculation (transparency between the VDP2's layers), asked for on most lines of the stage.

Added to the toolkit for this game, and not in satrecomp's own repository yet:

- Vertical cell scroll on NBG0 and NBG1 (2026-12-10). The movies keep their picture sheared in video
  memory and straighten it with this and line scroll. It is written from how the hardware is
  documented and from what this game's tables hold; it has not been compared with a console or with
  the toolkit's reference build.

- Widescreen without a 3D floor (2026-12-10): a game can say a 2D scene is wide, the margins fit a
  picture 320 dots across, and a polygon the game clears the sprite framebuffer with is widened.

A pull request for vertical cell scroll is open at satrecomp
([#49](https://github.com/tmcleroy/satrecomp/pull/49)). The widescreen change has not been offered.

Not looked at yet: saves, the CD audio track, every stage after the first.

### Widescreen

The first code here that is about the game itself (`games/megaman8/src/`; `mm8.h` has what was found
out about the game's routines). With a 4:3 picture none of it runs. With a wide one:

- **The stage's layers.** A stage is drawn on three of the VDP2's scroll screens; every frame the
  game draws the 22 columns of 16-dot tiles that a 4:3 picture shows of each. The seven more columns
  that the sides show are drawn the same way.
- **The ends of a stage.** The camera stops where the 4:3 picture reaches the end of the stage,
  which would leave black beyond the end at one side. The camera is left as the game works it out,
  because a stage's own code waits for it to be at exact places. It is the picture that is drawn
  from somewhere else: a margin (54 dots at 16:9) inside the camera's limits, and never more than a
  margin from the camera, so everything a 4:3 picture would show is in it. The two layers behind,
  which follow more slowly, are held at their own ends. In a room the camera is locked in the
  picture is where the 4:3 one is, and shows what is beside the room.
- **The player.** The game keeps the player 16 dots inside the 4:3 picture and takes his life 8 dots
  left of it. Both are counted from the edges of what the wide picture shows of the stage.
- **Everything else in the stage.** The game draws a sprite up to 32 dots outside the 4:3 picture,
  removes most objects 56 dots outside it, and brings enemies out 16 to 48 dots outside it: all
  inside a wide picture. Those distances are counted from the wide picture's sides.
- **The gauges.** The life and weapon gauges are sprites at places in the 4:3 picture. They are drawn
  a margin further left, and the boss's gauge a margin further right: as far from the wide picture's
  sides as they were from the 4:3 picture's. What a stage writes on the picture stays in the middle,
  and so does READY when a stage starts.

So a wide picture changes the game a little: enemies are awake a margin earlier, and a shot flies a
margin further before it is gone.

Seen so far, in the opening stage only, and only in runs with no window:

- The tiles, the backgrounds and the sprites fill the picture, to its edges and at the stage's left
  end. The title screen is wide too. Movies and the weapon menu keep to 4:3, with black at the sides.
- The life gauge is at the wide picture's left side and READY in its middle.
- An object that tests where it is by itself, not by the routines all share, still does so against
  the 4:3 picture. None has been looked for.
- An object that places itself by the camera is up to a margin off while the picture is not drawn
  from the camera (near the ends of a stage). About two dozen routines do; only READY's is changed.
- Not seen: the boss's gauge and the weapon's, the right end of a stage, a room the camera is locked
  in, a stage whose camera moves by itself, and every other stage.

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
| `games/megaman8/` | `game.cfg` (the disc this is made from), `movies/` (input recordings for the checks) and `src/` (what has been found out about the game's code, and the widescreen) |
| `satrecomp/` | A copy of the toolkit, made by its `tools/sync-toolkit.sh`. Never changed here: changes go to a clone of the toolkit's repository and are copied in. `satrecomp/COMMIT` says which commit it is: at present satrecomp `0a17107` and two commits on top of it (vertical cell scroll, widescreen without a 3D floor) that are not in satrecomp's repository yet. |
| `tools/dev.py` | The build steps for a system without make |

## License

GPL-3.0-only (see [LICENSE](LICENSE)); third-party code is listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

This project is not affiliated with, endorsed by or sponsored by Capcom or Sega. *Mega Man* is a
trademark of Capcom and *Sega Saturn* a trademark of Sega. Developed with AI assistance (Claude).
