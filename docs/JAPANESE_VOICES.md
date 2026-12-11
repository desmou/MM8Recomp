# Japanese voices

Part of [Mega Man 8 Recomp](../README.md).

If you also have the Japanese PlayStation disc, *Rockman 8: Metal Heroes* (`SLPS-00630`), the port
can give the scenes their Japanese spoken lines in place of the English ones: an "undub". The text
stays English. The movies keep their English voices: they have no subtitles to read.

Name your disc image, by its `.cue`, the `.bin` of its first track or the folder they are in, in any
of:

- the Options page of the Windows launcher ([LAUNCHER.md](LAUNCHER.md)), or RecompLauncher's
  game page;
- the environment variable `MM8_VOICE_DISC`;
- the first line of a file `voice_disc.txt`, in the folder the game is started from (git ignores
  it) or beside `settings.ini`.

Naming a disc is what turns it on. "Japanese voices" on the Sound page of the menu that Esc opens
turns it back to the English (`--features japanese_voices=1` does the same), from the next scene.
Nothing of either disc is in this repository: the Japanese lines are read from your disc as the game
loads each scene.

## How

The Saturn keeps a scene's music and its spoken lines together, as one bank of samples for the sound
chip: the second part of a `.PAC` file of about 166 KB (`ST00A.PAC`, `BS01B.PAC`, ...), which the
game loads to the top of sound memory. The samples come first, and from `0x26000` the scene's music.
The PlayStation does the same (`SOUND/PBGMxx.PAC`), and its English and Japanese discs differ in
those banks in the lines alone: the music, and the sequences that start each line, are the same.

`tools/voices.py` compared the three discs (this Saturn disc, the English PlayStation disc and the
Japanese one): each sample of each Saturn bank against the English PlayStation clips, decoded,
stretched to the Saturn sample's length and correlated in short windows. It found 122 lines in 44
banks, and wrote `games/megaman8/src/voices_table.h`: numbers alone (which sample of which bank,
which clip of which file, lengths and loudness).

When the CD drive reads one of those files, `games/megaman8/src/voices.cpp` gives it the file with
its bank rebuilt. Every sample stays, but each line is the Japanese clip: decoded from the
PlayStation's ADPCM, brought to the rate the Saturn kept the English line at (about half the
PlayStation's), and as loud. The Japanese lines are often longer, up to twice, so the samples are
laid out again below the music and the instruments that play them are pointed at their new places;
the music is not moved. The file keeps its size, and the game loads it by its own file loading,
timing and all. (The toolkit's part is a filter on the sectors the drive reads: `SetDiscSectorFilter`.)

A bank that is not the one the table was made from (another release of the game), or a clip the
Japanese disc does not have as the table says, stays English, and the game's log says so.

## Seen so far

Only in runs with no window, against runs without the Japanese disc:

- Every one of the 44 banks rebuilds with all its lines (`MM8_VOICES_CHECK=1` says so for each).
- The opening stage, its boss, and the scene after the boss (whose dialogue was moved on by pressing a
  button): the sound is the same as the English run's to the sample except while a line is spoken,
  and the lines in sound memory are the Japanese clips (decoded separately and compared: 0.92 to 0.97
  alike).
- The scene after the opening stage's boss has the one bank where the Japanese lines did not fit
  whole: they lose the last 1.7% each (about 15 ms), faded out.
- Lines of the PlayStation release that the Saturn's does not have are not used. A line of the Saturn
  release that the comparison did not find stays English; whether there are any is not known.
- Not yet checked in the game in the robot masters' rooms, the stage select or the ending (their banks
  rebuild, as every one does), and not yet listened to by a person.
