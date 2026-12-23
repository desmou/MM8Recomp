# Widescreen

> **Experimental.** Widescreen is not finished. The game was made for a 4:3 picture, and parts of it
> are drawn wrongly or off-centre in a wide one: see [Known issues](#known-issues). The launcher and
> the game's menu mark the option "experimental". With it off the game is drawn as on the Saturn.

Part of [Mega Man 8 Recomp](../README.md). Off unless asked for: Aspect ratio on the Display tab of
the launcher, of the menu that Esc opens or of RecompLauncher, or `--widescreen` when the game is
started by hand. The title and the stages then fill a 16:9 picture, with more of the stage at both
sides.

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
  which follow more slowly, are held at their own ends, and both by as much as the one held more:
  what is drawn across the two fits together where the game shows it (the machine behind the start
  of Grenade Man's stage). A layer that moves as fast as the camera, or faster, is not scenery
  behind but part of the stage or in front of it (the junk on the floor of the mini boss's room in
  Grenade Man's stage, the girders that pass in front there): it is never held.
- **A room the camera is locked in** (a boss's). The picture is where the 4:3 one is, and shows a
  margin of what is beside the room at each side. Where the stage has less than a margin at one
  side, the picture is held towards the other side, as far as the stage has something there (the
  scene with Dr. Wily after the opening stage's boss fills the picture this way). When the game
  shakes the picture by taking the camera a few dots from its place, the wide picture shakes too.
- **Where the slopes of Frost Man's stage start**, the camera waits at a wall with the room before
  it at the left and the open air at the right. The room's dark backdrop ends behind that wall and
  the sky starts a few dots left of it, so the wide picture's left side showed black. There the
  backdrop is left out beside the 4:3 picture and the sky is held a margin inside its end. This
  rule names the stage and the two places.
- **The player.** The game keeps the player 16 dots inside the 4:3 picture and takes his life 8 dots
  left of it. Both are counted from the edges of what the wide picture shows of the stage, in a
  locked room too: the player can walk a margin further to each side there than the game allowed.
- **Everything else in the stage.** The game draws a sprite up to 32 dots outside the 4:3 picture,
  removes most objects 56 dots outside it, and brings enemies out 16 to 48 dots outside it: all
  inside a wide picture. Those distances are counted from the wide picture's sides.
- **Objects with a test of their own.** Some objects test by code of their own whether they are
  near the 4:3 picture, and go when they are not (the platform that rises at the first gap of Tengu
  Man's stage). Brought out a margin further away, such an object goes again at once and is not
  there when the player arrives. So the place where a 4:3 picture would bring objects out is looked
  at as well: such an object comes out there, as it does with a 4:3 picture, which is inside the
  wide picture's edge.
- **A stage's start.** While the player beams in, only the objects come out that a 4:3 picture would
  bring out and those the wide picture shows; the rest come out when the player can move. And
  nothing hurts the player before that. The game has no routine for it then: one hit while beaming
  in sent the player off across the stage for good (Frost Man's stage, whose first enemy a wide
  picture brings out at once).
- **The birds of the opening stage** are placed by the camera, 10 dots outside the 4:3 picture.
  They are placed 10 dots outside the wide one.
- **The title screen** is a stage too, a short one that repeats under a camera the game puts back
  every 93 frames. The picture is drawn from where the camera is there, and the columns at the
  sides are taken from a repeat away where the stage has none. The screen that shows the weapon
  got from a boss is made the same way, with a longer repeat, and is drawn the same way.
- **The wipes** that close and open a screen are black polygons over the 4:3 picture. They are
  stretched sideways to cover the wide one.
- **The gauges.** The life and weapon gauges are sprites at places in the 4:3 picture. They are drawn
  a margin further left, and the boss's gauge a margin further right: as far from the wide picture's
  sides as they were from the 4:3 picture's. What a stage writes on the picture stays in the middle,
  and so does READY when a stage starts.

## Known issues

- **A locked room with less of the stage at one side is not in the middle of the picture.** The
  mini boss's room of Clown Man's stage is shown with the fight left of the middle, and that of
  Grenade Man's stage right of it, because the picture is held towards the side the stage has more
  at. A rule that kept such a room in the
  middle, with black beyond what the stage has at both sides, was tried on 2026-12-11 and taken out
  again: it also put the scene with Dr. Wily after the opening stage's boss into a 4:3 picture,
  which had filled the wide one. It looked only at the stage's front layer, not at the scenery
  behind, and could not tell a fight from a scene. A rule that keeps a room in the middle only when
  it has a wall at both sides has not been tried.
- **Black at the left when Clown Man's stage starts.** The camera is held there, with 24 dots to
  move in, until the player goes on; the picture is held towards the side the stage has something
  at, but the layers behind are less than a margin inside their own ends and show nothing beyond
  them. A rule that held those layers inside their ends where the camera's limits are that close
  together removed the strip; it was tried on 2026-12-11 and taken out again at the player's wish.
- **The machine behind the start of Grenade Man's stage comes apart.** It is drawn across the two
  layers behind, which move at different speeds. Near the stage's left end the wide picture needs
  each held inside its own end; both are now held by the same amount, but the player still reports
  the front part moving with Mega Man and out of step with the part behind until he is at the
  right of the screen. Not reproduced in pictures taken with no window since that change.
- **The girders in front of Grenade Man's stage shake** instead of passing smoothly as the player
  moves, as reported by the player. Not reproduced: in runs with no window the layer moved evenly,
  with and without smooth motion. One cause was removed (near a camera limit, a layer with gaps was
  put back and forth by the rule that holds a layer at its end); whether that was it is not known.

So a wide picture changes the game a little: enemies are awake a margin earlier, and a shot flies a
margin further before it is gone.

Seen so far, in runs with no window: the opening stage from its start to the scene after its boss,
and the starts of Frost Man's and Tengu Man's stages.

- The tiles, the backgrounds and the sprites fill the picture, to its edges and at the stage's left
  end. The title screen is wide too, and its background runs on evenly. Movies, the loading screen
  and the weapon menu keep to 4:3, with black at the sides.
- The life gauge is at the wide picture's left side, the boss's at its right, and READY in its
  middle.
- The pinwheel wipe covers the whole picture. There are nine more wipes, made the same way and
  stretched the same way, that have not been seen.
- An object that tests where it is by itself still does so against the 4:3 picture: it appears
  inside the wide picture's edge, not outside it, and goes inside the other edge. The game's two
  programs read the camera's place about 240 times; which of those are such tests has not been
  sorted out.
- An object that places itself, or what it makes, by the camera does so still: it is up to a margin
  off while the picture is not drawn from the camera (near the ends of a stage), and what it makes
  outside a 4:3 picture may appear inside a wide one. Only READY and the opening stage's birds are
  changed.
- In a locked room the player can go a margin beyond where the game kept them. In the opening
  stage's boss room that is open ground. A room entered through a shutter has not been seen: whether
  anything there minds the player standing a margin outside the room is not known.
- The second screen whose stage repeats (its routine is beside the title's; which screen it is, is
  not known) is not dealt with.
- Not seen: the weapon's gauge, the right end of a stage that does not end in a locked room, a
  stage whose camera moves by itself, and every other stage.
