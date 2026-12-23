# PlayStation movies

Part of [Mega Man 8 Recomp](../README.md).

Both releases have the same five movies, from the same 320 by 240 pictures, 15 a second. The Saturn
disc has their middle 224 rows in Cinepak, which at these movies' rate (about 1.7 megabits a second)
breaks what moves fast into blocks of 4 by 4 dots. The PlayStation disc has them in its own format
at about the same rate and keeps much more of a moving picture; pictures that stand still are much
the same on both.

If you also have a PlayStation disc, the port can show its movies in place of the Saturn disc's:
the USA release (`SLUS-00453`) or the Japanese one (`SLPS-00630`). Their movies are the same pictures,
but for the opening, which is the English cut on the one and the Japanese cut on the other: the
game uses the disc whose cut it is showing (the Japanese one with Japanese voices,
[JAPANESE_VOICES.md](JAPANESE_VOICES.md)), and shows the Saturn's opening when the disc with that
cut is not there. How to add your discs, and what each gives: [OTHER_DISCS.md](OTHER_DISCS.md).

The picture comes from the PlayStation disc; the sound stays the Saturn disc's, but where the
Japanese voices come from the Japanese PlayStation disc alone: then the movies are that disc's,
pictures and sound, whatever this option says.

Adding a PlayStation disc is what turns it on. "High-quality movies" on the Graphics tab of the
launcher, of the menu that Esc opens or of RecompLauncher turns it back to the Saturn's (`--features
movie_pictures=1` does the same). Nothing of any disc is in this repository, and nothing is copied
from the PlayStation disc: its frames are read and decoded as the movie plays.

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
  it as it is needs a way for a game's sources to play a sound stream of their own, which the toolkit
  does not have. (For the Japanese voices it is brought to the Saturn's rate and given in place of the
  Saturn's: [JAPANESE_VOICES.md](JAPANESE_VOICES.md).)
- The PlayStation's 16 rows above and below the Saturn's picture are not shown.
