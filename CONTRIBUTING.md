# Contributing

Bug reports and pull requests are welcome. The port is early: the README's Status says what is
known to be wrong and what nobody has looked at yet.

## The hard rules

- **Nothing from the game.** No disc image and no file from a disc, no picture, sound or text taken
  out of the game, no memory dump, no block list and no translated code. `work/` and `build/` are
  made from your disc on your computer and git ignores them. The input recordings in
  `games/megaman8/movies/` are lists of button presses and are fine.
- **No BIOS image**, nothing from Sega's or Sony's development kits, nothing from leaked material.
- **No code from an emulator**, and none from another project unless its license allows it and
  `THIRD_PARTY_NOTICES.md` says where it came from. What is here about the game's routines and the
  discs' formats was found out from the running game and from public descriptions; say in a pull
  request where yours comes from.
- **No personal paths, names or addresses** in the files.
- **`satrecomp/` is not changed here.** It is a copy of the toolkit. A change to the toolkit goes
  to a clone of [satrecomp](https://github.com/tmcleroy/satrecomp), by its own CONTRIBUTING.md, and
  is copied in with `sh satrecomp/tools/sync-toolkit.sh`.

`sh tools/audit.sh` looks for the first and fourth of these and for a changed toolkit copy. CI runs
it on every push and pull request.

## Reporting a problem

Say which system you are on, what you did and what you saw. A picture of what is wrong helps, and
so does an input recording that leads to it (`--record FILE` when the game is started by hand;
`--movie FILE` plays it back). Please attach nothing else from the game.

## Checking a change

The game cannot run in CI, which has no disc: CI only builds the program, with no translated code,
on Linux, macOS and Windows, and starts it and the launcher. On your own computer, with your disc:

```sh
python tools/dev.py check 9000 games/megaman8/movies/opening_stage.txt
# or: make check FRAMES=9000 MOVIE=games/megaman8/movies/opening_stage.txt
```

It must say OK twice: the interpreter and the translated code give the same state for every frame,
and two runs are alike. A change that is meant to leave the game as it was with every feature off
must still pass it.

## Getting to a stage

Nobody should have to play from the beginning to look at one room. `tools/devsaves.py` makes save
states of the game at any of a stage's starting points (where the game puts the player after a life
is lost: the stage's start, places along it, the boss's door), at the stage select with the first
four stages open, the other four, or the tower, and at the opening stage's boss and the scene after
it. It needs the game built and your disc, as `tools/dev.py` does.

```sh
python tools/devsaves.py list                        # the names, and which are made
python tools/devsaves.py make                        # each stage's start and the stage selects
python tools/devsaves.py play tengu -- --widescreen  # start the game there
python tools/devsaves.py play sword-3+w              # Sword Man's stage, its starting point 3, every weapon
python tools/devsaves.py slots FOLDER frost clown tengu grenade
python tools/devsaves.py saves FOLDER
```

`slots` copies the named saves into save state slots 1 to 9 of the game whose `backup.bin` is in
FOLDER (`work/megaman8` for `tools/dev.py run`; `Data/saves` beside the launcher for a game it
built): F6 and F7 choose a slot and F9 loads it. `saves` makes the game's own save file, with three
games for Continue on the title's menu, and copies it to FOLDER; it will not take the place of a
save file that is there unless told to, and then keeps that one beside it.

The saves are made from the game, so they stay in `work/`: they are not for a commit, a pull request
or an issue. The top of the script says how they are made, what is not set in them, and which nine
starting points it does not reach (the rooms at five bosses' doors among them: start from the point
before and walk).

## License

What you contribute is given under GPL-3.0-only, as the rest is.
