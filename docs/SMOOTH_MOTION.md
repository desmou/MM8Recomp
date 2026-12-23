# Smooth motion on a 120 Hz screen

Part of [Mega Man 8 Recomp](../README.md).

Off unless asked for. The game makes 60 pictures a second, as the Saturn did. With Frame rate's
120 fps on the Display tab of the launcher, of the menu that Esc opens or of RecompLauncher, or
`--features smooth_motion=1`, a picture is shown in between each two, so a 120 Hz screen gets a
new picture every refresh (180 and 240 fps, `smooth_motion=2` and `=3`, make two and three in
between, for 180 and 240 Hz screens):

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
  picture is half a frame (8 ms) later. Run-ahead (the Controls tab) takes a frame back. Outside
  Windows the pictures still wait their turn for the screen; how long, on another system, has not
  been tried.
- A steady speed is told from what has been. For a few frames after a speed changes the steps are
  not yet even (in the log, a layer going from 0.375 to 0.5 dots a frame was shown at 0.2, 0.4,
  0.54 and 0.43 before it settled), and a thing that has just come into the picture is at its
  whole-dot place for its first frames, up to a dot from the ground it stands on.
- The movies and anything the game draws 30 times a second get no in-between movement.
- Anything drawn without `DrawSprite` stands still for the in-between picture; if it belonged to
  the scrolling stage it would shake against the background. The opening stage has nothing of the
  kind; other stages have not been looked at.
- No shader (Scaling filter's, on the Graphics tab) at the same time, and none while the menu or
  a readout is on the picture.
