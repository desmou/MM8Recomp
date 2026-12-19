# The launchers, for Windows and Linux

Part of [Mega Man 8 Recomp](../README.md).

One program, `Mega-Man-8-Recomp-Windows-x64.exe` on Windows and `Mega-Man-8-Recomp-Linux-x64` on
Linux, that carries this repository's sources, has the game built from your own disc on your PC, and
starts it. Nothing of the game is in it. It is the kind of launcher
[Command Mission Recomp](https://github.com/desmou/MMXCMRecomp) has, and the Windows one's window and
packaging code came from there. The Linux one has the same window, pages and files; what is its own is
in [On Linux](#on-linux).

## Building it

With the build tools on the search path (clang++ of an LLVM-MinGW toolchain with its windres, and
zlib; the `cmake-clang-v1` pack's `env` script sets all of it):

```sh
python launcher/package.py
```

writes `dist/<version>-<sixteen digits>/Mega-Man-8-Recomp-Windows-x64.exe`, about 6 MB (half of it the updater, WinSparkle), and beside
it `Mega-Man-8-Recomp-v<version>-Windows-x64.zip`: the same program with `recomplauncher.json`, for
RecompLauncher (below). It also writes `Mega-Man-8-Recomp-v<version>-Linux-x64.tar.gz`: the Linux
program, about 7 MB, with `recomplauncher.json` and `THIRD-PARTY-LICENSES.txt`. The same clang makes it
(clang is a cross-compiler for Linux as it is), with the system root, SDL 3 and zlib of the Linux
build-tool pack, which `package.py` downloads once (about 830 MB, pinned by its SHA-256) and unpacks only
those parts of; Dear ImGui and the Inter typeface come pinned too, as the toolkit's launcher pins them.
`--system windows` or `--system linux` builds one of them. What goes
into each is the files git tracks here that a player's build or the Read me button needs
(`launcher/package.py` lists them, and refuses the file types of disc images, saves and programs);
`python launcher/package.py --check` says how many without building.

## What a player does

1. Starts the program, and chooses where it lives: **Install** (for this Windows user, with a Start
   menu shortcut) or **Keep it in this folder** (portable: a `Data` folder beside the program). A
   program with a `Data` folder beside it already is portable and does not ask.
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

Everything is in one folder: `Data` beside the program when it is portable, and
`%LOCALAPPDATA%\Mega Man 8 Recomp` when it is installed. The installed program itself is
`%LOCALAPPDATA%\Programs\Mega Man 8 Recomp\Mega Man 8 Recomp.exe`, and the Start menu shortcut
is `Mega Man 8 Recomp`. Neither needs administrator rights, and nothing goes in the registry. To
remove an installed launcher, delete those two folders and the shortcut (back up `saves` first). The
folder, named `Data` below for both:

| Path | What |
| --- | --- |
| `Data/Source/<16 digits>/` | The sources, unpacked from the program |
| `Data/Tools/` | The build tools, if the PC had none to share |
| `Data/Installations/<16 digits>/T-1216H/` | What is built from the disc: `native/megaman8.exe`, and `ready` once it has been built and started |
| `Data/launcher.ini` | The discs chosen, and the Options page's choices |
| `Data/settings.ini`, `Data/saves/` | The game's own settings, and its saves |
| `Data/logs/` | `setup.log` and `play.log` |
| `Data/Updater/` | The updater (`WinSparkle.dll` and its license) and `updates.ini` |

The digits under `Installations` name what a build is made from (the game's sources, the toolkit,
the recordings, the build scripts). A launcher made from other sources builds the game again and
then removes the older build.

The building itself is done elsewhere, in `mm8-<8 digits>` in Windows' temporary folder (`%TEMP%`,
or the folder `MM8_BUILD_TEMP` names). That's because the build's paths go some 120 characters deeper
than the folder it is in, and Windows limits a path to 259. That folder is deleted when the setup ends,
and only the game program is kept in `Installations`. So the deepest path in `Data` is the build tools' (`Data\Tools`,
some 135 characters under the folder `Data` is in), and only when the PC had no tools to share; a
`Data` folder can be copied or moved, launcher and all, to wherever its paths fit. Before v0.1.8 the
whole build stayed in `Installations`, 170 characters deep.

## On Linux

From v0.1.5 on, the release's `Mega-Man-8-Recomp-v<version>-Linux-x64.tar.gz` holds the program. Unpack it into a
folder of your own and start `Mega-Man-8-Recomp-Linux-x64`. The first time, it asks where it is to
live, as the Windows one does: **Install** copies it to `~/.local/bin/mega-man-8-recomp`, with an entry
in your applications menu (`~/.local/share/applications/mega-man-8-recomp.desktop` and its icon), and
keeps its `Data` folder in `~/.local/share/Mega Man 8 Recomp`; **Keep it in this folder** puts `Data`
beside the program. Then **Choose disc…**, as on Windows; you can also drop a disc image on the window
(the Saturn disc is chosen, any of your other discs added), or start the program with its path.

It runs on any 64-bit x86 Linux with glibc 2.35 or newer: Ubuntu 22.04 and later, Fedora 36 and later,
Debian 12, Arch, SteamOS 3 (in desktop mode on a Steam Deck). It needs no packages of its own. SDL opens
X11 or Wayland, and the sound system, itself. Choose disc… uses the desktop's own file chooser (through
xdg-desktop-portal, or zenity where that is missing); with neither, drop the disc on the window.

The setup (`scripts/prepare_linux.sh`) needs the internet the first time, for the Linux build-tool
pack: about 830 MB to download and 2.6 GB unpacked, with its own compiler and system root, so nothing
from your distribution is needed but `curl` or `wget` and `unzip`, `bsdtar` or `python3` to unpack it.
A copy of the same pack that another recomp project put in `~/.local/share/retcomm/toolchains/` is
used instead. The game it builds is `Data/Installations/<16 digits>/T-1216H/native/megaman8`; it is
built in `T-1216H/build/`, which is deleted when the setup ends.

The Linux launcher has no updater: the Build page has **Releases page** in place of the update
buttons. RecompLauncher finds it in a release by its name (see [Which file RecompLauncher
installs](#which-file-recomplauncher-installs)).

## The pages

- **Home**: Choose disc…, Build game or Play, whichever is next, and how far a build is.
- **Options**: widescreen (marked experimental: [WIDESCREEN.md](WIDESCREEN.md)), starting in full screen, smooth motion
  ([SMOOTH_MOTION.md](SMOOTH_MOTION.md)), and your other discs of the game: **Add disc…** for each (it is
  recognised, and shown on its line), two questions, **High-quality movies** and **Japanese voices**, and
  **Tengu Man's stage music**, PlayStation or Saturn ([OTHER_DISCS.md](OTHER_DISCS.md)). A choice the discs
  cannot give is greyed out, and the line under them says what it needs or leaves out. They are used the
  next time the game starts. Tengu Man's stage music is the game's own setting, the one on its menu's
  Sound page, so the page shows what the menu last chose, and a choice here is written to `settings.ini`.
  The rest of the game's options are in its own menu, which Esc opens while playing.
- **Controls**: what each Saturn button is on a keyboard and on a gamepad.
- **Build**: Build again, Choose another disc…, the log, the Data folder, the Read me, and the
  launcher's updates: Check for updates, and Check for updates once a day (on at first).

## Updates

The launcher updates itself through [WinSparkle](https://github.com/vslavik/winsparkle) 0.9.4
(pinned by its SHA-256, as Command Mission Recomp pins it). Once a day, and when Check for updates is
clicked, it reads `appcast.xml` from the newest release; when that names a newer version, WinSparkle
shows its notes and, if the player agrees, downloads the new launcher and checks its Ed25519
signature against the public key the launcher was built with. Only then does the new launcher wait
for the old one to close, take its place (installed or portable, wherever it is), and start. The
`Data` folder is kept, and the game is built again from the disc the next time, as for any new
version. The check runs in a process of its own, so a slow connection never holds up Play.

There are no updates under RecompLauncher, which installs every release itself: `--install`,
`--check-release` and `--apply-update` refuse to run there, and the Build page says RecompLauncher
keeps the game up to date. A launcher built without `launcher/update-key.pub` has no updates either.

Making a release with updates, after packaging:

```sh
python launcher/appcast.py keygen PATH/mm8-update.key   # once: the key (its public half: launcher/update-key.pub)
python launcher/appcast.py feed dist/<version>-<digits> PATH/mm8-update.key
```

and upload `appcast.xml` with the release. The private key stays out of this repository (`keygen`
refuses a path inside it; `.gitignore` and `tools/audit.sh` refuse `*.key`). Whoever has it can sign
an update that every launcher installs, and a lost key means a launcher that can only be updated by
downloading it again.

## For RecompLauncher, and for scripts

```text
--install
--prepare-content [--game=DISC] [--rebuild]
--play [--game=DISC] [--fullscreen|--windowed] [--aspect=16:9|4:3]
       [--smooth-motion=menu|off|120|180|240] [--scaling=menu|sharp|whole|smooth]
       [--vsync=off|on] [--other-disc=DISC]... [--movies=playstation|saturn]
       [--voices=japanese|english] [--tengu-music=playstation|saturn]
```

`--install` installs the program for this Windows user (on Linux, for this user as Install does), with no
window, and prints where. The Linux program takes all of these but `--check-release` and `--apply-update`.
`--prepare-content` builds with no window and prints `progress <0..1> <text>` lines; a disc that is
not the right one gets `wrong-input game <reason>` and exit code 2. `--play` starts the game and
waits for it; `--scaling` and `--vsync` are for that start alone (the game's own settings are
left as they are when they are not given), and `--tengu-music` changes the game's own setting, as the
Options page does. Each `--other-disc` is recognised as the Options page's
Add disc… does it (an empty one is left out); given at all, they are the discs for that start, in place
of the Options page's, and `--psx-disc=` and `--voice-disc=` of earlier versions count as such too. With `RECOMPLAUNCHER=1` or `RECOMPLAUNCHER_DATA` set, the folder RecompLauncher names
takes the place of `Data`.

[`recomplauncher.json`](../recomplauncher.json), at the top of this repository, tells
[RecompLauncher](https://recomplauncher.com) all of this: what to ask the player for (the Saturn
disc, and on three lines of their own the other discs, any on any line), the setup step, how to start the game,
where saves, settings and logs are, and the options it shows (the two questions, Tengu Man's stage
music, window, aspect ratio, smooth motion, scaling, VSync). Its `dumps` entry is Redump's record of the disc's data track (Track 1 of
T-1216H, the Anniversary Collector's Edition), for RecompLauncher's verified badge.
It reaches players only in the release zip and the Linux tarball, so all three files go in every release.
Its `start` and `prepare` name both programs, and each system runs its own.
Its `prepare.done` names the folder a build is made in, which changes whenever what a build is made
from does: `launcher/package.py` refuses to package while the file is behind, and says what to
write. To try it, unpack the zip into a folder and add that folder in RecompLauncher under
Settings → Developers → Developer tools → Add a build.

This program does not update itself, with RecompLauncher or without.

### Which file RecompLauncher installs

Every release file says its system and processor, in one scheme:

| System | File | What it is |
| --- | --- | --- |
| Windows x64 | `Mega-Man-8-Recomp-Windows-x64.exe` | The launcher alone: what players download, and what its own updater and RecompLauncher's catalog both name, so its name never changes |
| Windows x64 | `Mega-Man-8-Recomp-v<version>-Windows-x64.zip` | The same program with `recomplauncher.json` beside it |
| Linux x64 | `Mega-Man-8-Recomp-v<version>-Linux-x64.tar.gz` | The Linux program (mode 755), `recomplauncher.json` and the licenses; from v0.1.5 |

Beside them are `SHA256SUMS` and the update feed `appcast.xml`, which RecompLauncher never takes for a
build. Only stable releases are made: no pre-releases or early-access builds.

RecompLauncher picks a file for a PC from the words in the names (`src-tauri/src/assets.rs` in its
repository), unless the game's entry in its catalog has a pattern for that system, `assets.<system>`.
A pattern that matches nothing in a release means "no build for this system here", and the launcher
falls back to an older release or says there is none, however current the release looks. These
patterns live in the catalog on recomplauncher.com. Nothing in this repository sets them, and
editing `recomplauncher.json` doesn't change them. On 2026-12-15 the entry (`mm8recomp`) had
`tag` v0.1.5, `systems` `["windows", "linux"]` and `assets`
`{"windows": "Mega-Man-8-Recomp-Windows-x64.exe", "linux": "Mega-Man-8-Recomp-*-Linux-x64.tar.gz"}`
(until 2026-12-13 it listed Windows alone, with no Linux pattern). The Linux pattern matches the
tarball, `Mega-Man-8-Recomp-v<version>-Linux-x64.tar.gz`, and nothing else in a release: keep this
format, not `.zip` or `.tar.xz`. A change of format here (say to `.tar.xz`) comes after the
catalog's pattern is changed to match, never before.

`launcher/release_check.py` checks all of this. `package.py` runs it on every folder it makes, and CI
on the Linux build: exactly one file for each system by each way the launcher may pick, the right
ending, archives that open, the programs `start` and `prepare` name present and of their system's
kind (the Linux one executable), and `SHA256SUMS` matching. It carries a port of RecompLauncher's
rules at a pinned commit, and `--self-test` runs them on known cases (a Linux `.tar.xz` fails a stale
`*-Linux-x64.zip` pattern while the Windows zip still passes). `--live` reads the live entry and
compares it with the latest release (or a folder you give it); CI reports that in a job of its own
that never fails the build. By hand: download `https://recomplauncher.com/pc-catalog.json`, find
the entry whose `repo` is `desmou/MM8Recomp`, and read its `tag`, `linux_tag`, `systems` and `assets`.

Starting the program with the path of a disc image (or dropping the image on it) opens the window
and sets the game up from that disc.

## Trying it without a window

```text
--screenshot PREFIX [PERCENT] [building]    each page as PREFIX-<page>.png
--selftest PREFIX DISC                      a whole setup, as a click on Choose disc… starts it
```

Neither shows a window. `MM8_DATA` names another folder than `Data` for a test,
`MM8_TOOL_CACHE` another place for the tools, and `MM8_BUILD_TEMP` another place to build in.

## Not there yet

On Linux:

- Nobody has played with the Linux launcher yet. On Ubuntu 22.04 under WSL it drew its pages, downloaded
  and unpacked the tools (with Python, as that system has no unzip) and set the game up from the US
  Saturn disc, and the game ran its opening movie with no window; its window, the file chooser, a dropped
  disc, Install and playing with a gamepad have not been tried.
- Letters the Inter typeface lacks (Japanese, say) in a disc's path are drawn as boxes, though the path
  works.
- No update check of its own.

On Windows:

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
- Keys and buttons are changed in the game's own menu (Esc while playing), not in this launcher.
- No artwork of its own beyond what it draws, and the program is not signed (Windows SmartScreen may
  warn about it).
- No entry in Windows' list of installed apps: an installed launcher is removed by hand (above).
- The setup's `prepare_windows.ps1` shows no progress while the tools download.
