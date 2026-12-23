# Your other discs: high-quality movies, Japanese voices and Tengu Man's music

Part of [Mega Man 8 Recomp](../README.md).

The game runs from your *Mega Man 8* (USA) Saturn disc. If you have other discs of it as well, add
them, and two settings say what is made of them, High-quality movies (On or Off) and Voices (English or
Japanese):

- **High-quality movies**: the PlayStation's pictures of the five animated scenes, which keep much
  more of what moves than the Saturn's ([PSX_MOVIES.md](PSX_MOVIES.md)).
- **Voices**: the Japanese spoken lines, and the movies in Japanese; the text stays English
  ([JAPANESE_VOICES.md](JAPANESE_VOICES.md)).

Each disc is recognised by what it is, so it does not matter where or in what order you add them.
What each gives:

| Disc | High-quality movies | Japanese voices |
| --- | --- | --- |
| *Mega Man 8* for the PlayStation (USA, `SLUS-00453`) | Yes, the English cuts | No |
| *Rockman 8: Metal Heroes* for the PlayStation (Japan, `SLPS-00630`) | Yes, the Japanese cuts | The scenes' lines (107 of the 173 sounds in which the two Saturn discs differ), and the movies in Japanese, its own pictures and sound |
| *Rockman 8* for the Saturn (Japan, `T-1214G`) | No: its movies are the Saturn's pictures | Every line, and the movies' Japanese cuts |

So:

| High-quality movies | Japanese voices | You need |
| --- | --- | --- |
| No | No | Nothing more |
| Yes | No | The American PlayStation disc |
| No | Yes | The Japanese Saturn disc |
| Yes | Yes | The Japanese PlayStation disc; with the Japanese Saturn disc as well, every line |

What the game does with the discs there are:

- Japanese voices come from the Japanese Saturn disc if you added it, or else from the Japanese
  PlayStation disc.
- With the Japanese Saturn disc, the movies are its Japanese cuts, picture and sound. With
  high-quality movies their pictures are the PlayStation's: the Japanese PlayStation disc's, or the
  American one's for the four movies the two cuts share (the opening then keeps the Japanese Saturn
  disc's picture: its Japanese cut is on the Japanese PlayStation disc alone).
- With the Japanese PlayStation disc and not the Japanese Saturn disc, the movies' Japanese sound is
  that PlayStation disc's, so their pictures are its own too, whatever the movies question says: the
  opening's Japanese cut is not on the American Saturn disc.
- With English voices and high-quality movies, the pictures are the American PlayStation disc's, or the
  Japanese one's for the four shared movies (the opening then keeps the Saturn picture).

A choice your discs cannot give changes nothing until they can: without a PlayStation disc the movies are the
Saturn's, and without a Japanese disc the voices are English; the launcher's Audio page says so while there is none.
(The launcher before v0.1.9 greyed such a choice out on its Options page; this one offers it, as the game's menu does.)

## Tengu Man's stage music

The Saturn and the PlayStation have different tunes for Tengu Man's stage. With either PlayStation
disc added, the stage plays the PlayStation's. "Tengu Man's stage music" chooses PlayStation (at
first) or Saturn, in three places that are one setting, kept in `settings.ini`: the Audio tab of the
game's menu, of the launcher and of RecompLauncher. From the menu it changes during the stage too:
the tune not chosen goes on silently, so a change picks up where that tune is.

The tune is the disc's own instruments and score (`SOUND/PBGM05.PAC`), played as the PlayStation's
sound chip plays them (`games/megaman8/src/tengu_music.cpp`). It starts, pauses and stops when the
game asks that of the Saturn's tune, and takes the volume the game gives it, while the Saturn's plays
at volume 0. Two things come from the Saturn game's timing: the stage's music first starts under its
NOW LOADING screen and starts again as the stage appears, and the PlayStation's tune begins with
1.7 seconds of rest each time.

## Where to add them

- **The launcher** (Windows and Linux): beside the Saturn disc (in its folder, the folders inside it or the folders
  beside it), or **Add disc…** on the Build & updates page for each ([LAUNCHER.md](LAUNCHER.md)). The two questions
  are High-quality movies on its Graphics page and Voices on its Audio page, with Tengu Man's stage music;
  all three are kept in `settings.ini`, as the game's menu keeps them. Its `--play` takes the discs as
  `--other-disc=DISC`, the questions as `--movies=playstation|saturn` and `--voices=japanese|english`, and Tengu Man's
  stage music as `--tengu-music=playstation|saturn`.
- **RecompLauncher**: the game's page has a line for each disc, High-quality movies under "Graphics", and Voices
  and Tengu Man's stage music under "Audio". Any disc may go on any of the three lines.
- **Running the game yourself**: the environment variable `MM8_DISCS` (the paths, one to a line or
  between `|` signs), or the lines of a file `discs.txt` beside `settings.ini` or in the folder the game
  is started from (git ignores it). The questions are "High-quality movies" (Graphics tab) and "Voices"
  (Audio tab), or `--features movie_pictures=1,japanese_voices=1` for the Saturn's movies and English voices; Tengu Man's
  is "Tengu Man's stage music" (Audio tab), or `--features tengu_music=1` for the Saturn's. The names of
  earlier versions (`MM8_PSX_DISC`, `psx_disc.txt`, `MM8_VOICE_DISC`, `voice_disc.txt`) still work.

A disc is named by its `.cue`, the `.bin` of its first track, its `.mds` or `.mdf`, an `.iso`, or the
folder they are in. Nothing of any disc is in this repository: what is used is read from your discs as
the game plays. (A PlayStation disc as an `.iso` gives no movies: they are in sectors an `.iso`
does not keep whole.)
