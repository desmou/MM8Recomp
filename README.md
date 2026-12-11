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
| Movies | The Capcom logo, the opening movie and the movie a new game starts with play, with sound, and the picture is whole. (It was striped until the toolkit learned vertical cell scroll: see below.) |
| Title and menus | The title screen and the weapon menu look right. |
| The game | The opening stage plays: running, jumping, shooting, enemies, scrolling, the life bar. Not seen past it. |
| Translation | Every block those runs reach is translated; the toolkit's check finds the translated code and the interpreter the same for 9,000 frames, and two runs alike. |
| Sound | Comes out through the movies, the title and the stage. Not checked against a console. |
| Widescreen | Optional (`--widescreen`, or the Display page of the menu that Esc opens). The title and the stages fill a 16:9 picture: see below. |
| PlayStation movie pictures | Optional, for a player who also has the PlayStation disc: the movies show its pictures, which keep more of what moves. See below. |
| Smooth motion | Optional, for a 120 Hz screen: a picture in between each two of the game's 60 a second, with the backgrounds and the sprites part of the way, and what moves at a steady speed going the same distance in every picture. Measured in pictures written to files and in the timing of a real window. By eye, the first version was found better than without; the even steps and the shorter wait came after and have only been measured. See below. |

Known to be missing in the toolkit, and asked for by this game:

- Colour calculation (transparency between the VDP2's layers), asked for on most lines of the stage.

Added to the toolkit for this game, and not in satrecomp's own repository yet:

- Vertical cell scroll on NBG0 and NBG1 (2026-12-10). The movies keep their picture sheared in video
  memory and straighten it with this and line scroll. It is written from how the hardware is
  documented and from what this game's tables hold; it has not been compared with a console or with
  the toolkit's reference build.

- Widescreen without a 3D floor (2026-12-10): a game can say a 2D scene is wide, the margins fit a
  picture 320 dots across, and a polygon the game clears the sprite framebuffer with is widened.

- Pictures in between the game's frames (2026-12-11, two commits), for Smooth motion below: the
  renderer works out how far each background has moved, takes from the game's sources which
  sprites are which, tells a steady speed from places given in whole dots, and the window shows
  the extra pictures in time with the screen. One of the toolkit's shaders changed for it; its
  compiled form was made again with glslang and SPIRV-Cross built from their public source.

A pull request for vertical cell scroll is open at satrecomp
([#49](https://github.com/tmcleroy/satrecomp/pull/49)). The widescreen and smooth motion changes
have not been offered.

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

### The movies' pictures from a PlayStation disc

Both releases have the same five movies, from the same 320 by 240 pictures, 15 a second. The Saturn
disc has their middle 224 rows in Cinepak, which at these movies' rate (about 1.7 megabits a second)
breaks what moves fast into blocks of 4 by 4 dots. The PlayStation disc has them in its own format
at about the same rate and keeps much more of a moving picture; pictures that stand still are much
the same on both.

If you also have the PlayStation disc (the USA release, `SLUS-00453`), the port can show its
pictures in the Saturn game's movies. Name your disc image, by its `.cue`, the `.bin` of its first
track or the folder they are in, in either of:

- the environment variable `MM8_PSX_DISC`;
- the first line of a file `psx_disc.txt`, in the folder the game is started from (git ignores it)
  or beside `settings.ini`.

Naming a disc is what turns it on. "Movie pictures" on the Display page of the menu that Esc opens
turns it back to the Saturn's (`--features movie_pictures=1` does the same). Nothing of either disc
is in this repository, and nothing is copied from the PlayStation disc: its frames are read and
decoded as the movie plays.

How: when the game is about to show a frame it has decoded (`ShowFrame` in
`games/megaman8/src/mm8.h`), the same frame of the PlayStation's movie is decoded
(`games/megaman8/src/psx_movie.cpp`, written from the formats' public descriptions) and its rows 8
to 231 are put in the game's buffer in the frame's place. The game still reads and decodes its own
movie, keeps time by it, plays its own sound and ends it as it does. Which frame goes with which was
found by decoding both discs' movies and comparing them: the opening's frames have the same numbers
in both, and the other four movies' are one further on in the PlayStation's files. A PlayStation
file that does not have the number of frames these were matched on is another cut of the movie, and
is left alone.

Seen so far, only in runs with no window:

- The opening movie and the one a new game starts with show the PlayStation's pictures, each the
  frame of the same moment as the Saturn's would be (looked at every 100 or 200 frames). The game
  runs as before: the toolkit's two checks pass with it on, for 3,000 frames.
- The other three movies were matched from the two discs' files, at two moments each; they have not
  been reached in the game.
- The Capcom logo stays the Saturn's: the PlayStation's is cut a little differently.
- The sound stays the Saturn's (8 bits, 22 kHz). The PlayStation's is better (37.8 kHz), but playing
  it needs a way for a game's sources to play a sound stream of their own, which the toolkit does
  not have.
- The PlayStation's 16 rows above and below the Saturn's picture are not shown.

### Smooth motion on a 120 Hz screen

Off unless asked for. The game makes 60 pictures a second, as the Saturn did. With
`--features smooth_motion=1`, or Smooth motion on the Display page of the menu that Esc opens, a
picture is shown in between each two, so a 120 Hz screen gets a new picture every refresh
(`smooth_motion=2` and `=3` make two and three in between, for 180 and 240 Hz):

```sh
python tools/dev.py run -- --features smooth_motion=1
```

Nothing is guessed from the pictures, as a television's motion smoothing does. The game runs
exactly as before, and the port knows what moved:

- **Backgrounds.** The toolkit compares where each of the VDP2's scroll screens starts in its map in
  two frames running, and in the in-between picture draws it part of the way. This game writes its
  tile maps anew every 16 dots and sets the scroll 16 back, so the scroll alone says "14 dots left"
  on a frame where the picture went 2 right; the toolkit checks the movement against the screen's
  picture and takes the one that fits.
- **Sprites.** Every object's sprite is a group of pieces drawn from one origin, where the object is
  in the picture (`DrawSprite`, `mm8.h`). `games/megaman8/src/motion.cpp` gives each origin the
  object's address for a name, in four bytes of the drawing command that the Saturn's hardware
  does not read; the toolkit follows each name from frame to frame and draws the object part of
  the way. An object drawn every other frame (the game's way of flickering) is followed across the
  frames it misses. The gauges have no name and stay put.
- **Even steps.** The game's places are whole dots. The stage scrolls a dot and a half a frame, as
  steps of 1 and 2, and pictures half-way would make that a half, a half, one and one: finer, not
  even. From the last places of a background or an object (up to 17 of them) the toolkit tells the
  steady speed behind such steps, and shows the thing on the line of that speed: less than a dot
  behind where the game has it, and three quarters of a dot on in every picture. For this the
  frame's own picture changes too, by less than a dot. Where the places allow no steady speed (a
  start, a stop, a jump) everything is where the game has it.
- **Showing them.** On a screen whose rate is twice the game's, within a hundredth, the screen sets
  the pace: the game then runs 0.4% faster than the Saturn (60.00 frames a second for 59.77), and
  the sound with it. On Windows each picture goes up at the refresh the system tells of, so none
  waits behind another. On any other screen the pictures go up by the clock, evenly apart, and may
  tear.

What was measured, in the opening stage's recording:

- In pictures written to files at 8 pixels a dot, five frames running and the pictures in between
  them: the ground, at a dot and a half a frame, is 6 pixels on in every one of the eight steps;
  the layer behind it 3; the far one 2 and 1 by turns (a pixel and a half). The same with
  run-ahead. In widescreen the recording plays out differently and the ground goes 2 dots a frame
  where it was measured: 8 pixels in each of four steps. On the title screen the streaks, at 11
  and 5.5 dots a frame, are half-way in the in-between picture.
- Sprites fixed to the ground stay on it. In an in-between picture gone through dot by dot, all
  that was not simply the next frame moved three quarters of a dot back was the gauge, the player,
  leaves in flight and the layers further back, as it should be.
- Scrolling up and down does not happen in the recording. With a change made for the test only,
  which scrolled the stage's layers down as well: 6 pixels across and 6 down in each of six steps
  (5 down in one of them).
- Over the stage's 5,550 frames no background was shown moving more than two and a half dots in a
  frame (before the check against the picture, a jump of 14 or 15 dots came up every eleventh
  frame).
- Everything the stage draws without a name was listed for the whole recording: the gauge's pieces,
  one polygon over the lower half of the picture, and for 260 frames four thin pieces of an effect
  that meet in the middle of the picture. None of it belongs to the scrolling ground.
- In a real window on a 120 Hz screen: 120.00 pictures a second, 597 to 600 of every 600 within a
  millisecond of evenly apart. Of twelve pictures put up one after another without waiting, the
  first three or four went straight in: nothing was waiting for the screen. The earlier way, each
  of the twelve had to wait its turn: four were waiting, 33 ms.
- All 9,000 frames run through with it on: plain, with three in between, with run-ahead, and in
  widescreen with two in between.
- With it off, the toolkit's check passes for 9,000 frames as before, and a frame's picture is
  byte for byte what it was before any of this (one compared).

What it does not do, and what is not known:

- By eye, only the first version has been judged, on a 120 Hz screen: better than without. The
  even steps and the shorter wait came after it and have only been measured.
- What is seen is later than without it: the in-between picture comes first, so the frame's own
  picture is half a frame (8 ms) later. Run-ahead (the menu's Game page) takes a frame back.
  Outside Windows the pictures still wait their turn for the screen; how long, on another system,
  has not been tried.
- A steady speed is told from what has been. For a few frames after a speed changes the steps are
  not yet even (in the log, a layer going from 0.375 to 0.5 dots a frame was shown at 0.2, 0.4,
  0.54 and 0.43 before it settled), and a thing that has just come into the picture is at its
  whole-dot place for its first frames, up to a dot from the ground it stands on.
- The movies and anything the game draws 30 times a second get no in-between movement.
- Anything drawn without `DrawSprite` stands still for the in-between picture; if it belonged to
  the scrolling stage it would shake against the background. The opening stage has nothing of the
  kind; other stages have not been looked at.
- No shader (the Display page's Shader) at the same time, and none while the menu or a readout is
  on the picture.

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
| `games/megaman8/` | `game.cfg` (the disc this is made from), `movies/` (input recordings for the checks) and `src/` (what has been found out about the game's code, the widescreen, the movies' pictures from a PlayStation disc, and the sprites' names for smooth motion) |
| `satrecomp/` | A copy of the toolkit, made by its `tools/sync-toolkit.sh`. Never changed here: changes go to a clone of the toolkit's repository and are copied in. `satrecomp/COMMIT` says which commit it is: at present satrecomp `0a17107` and four commits on top of it (vertical cell scroll, widescreen without a 3D floor, and two for smooth motion) that are not in satrecomp's repository yet. |
| `tools/dev.py` | The build steps for a system without make |

## License

GPL-3.0-only (see [LICENSE](LICENSE)); third-party code is listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

This project is not affiliated with, endorsed by or sponsored by Capcom or Sega. *Mega Man* is a
trademark of Capcom and *Sega Saturn* a trademark of Sega. Developed with AI assistance (Claude).
