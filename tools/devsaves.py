#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Developer saves: the game at any of a stage's starting points, without playing there.

  python tools/devsaves.py list                       every save there is to make, and which are made
  python tools/devsaves.py make [NAME ...]            make them (none named: each stage's start and the
                                                      three stage select screens; --all: every one)
  python tools/devsaves.py play NAME [-- ARGS]        start the game from one (made first if it is not);
                                                      ARGS go to the game (--widescreen, --fullscreen, ...)
  python tools/devsaves.py slots FOLDER NAME [...]    copy up to nine into the game's save state slots in
                                                      FOLDER (where the game's backup.bin is; the launcher's
                                                      is Data/saves): F6 and F7 choose a slot, F9 loads it
  python tools/devsaves.py saves [FOLDER]             make the game's own save file with three games in it
                                                      (Data 1: the first four stages open; Data 2: the other
                                                      four; Data 3: the tower), and copy it to FOLDER

Options: --disc PATH  your disc image, as for tools/dev.py
         --weapons    (make, play, slots) with every weapon, whatever the stage: the same as "+w" after a name
         --all        (make) every starting point of every stage
         --force      (make) again, though the file is there
         --replace    (saves) put the file in FOLDER though there is one: that one is kept beside it

A save here is one of the toolkit's save states (the menu's Save state and Load state), written by the
game itself in a run with no window. Each starts from a new game in which a few bytes of the game's
memory are set: its mode, to "load a stage"; the stage's number; which of the stage's starting points (the
game keeps a list for each stage: where the player starts again after losing a life); how far the game
has got; and the weapons. The game then loads the stage as it does from its stage select, and the state is
taken when the player can move.

NAME is a stage (opening, frost, clown, tengu, grenade, sword, aqua, astro, search, duo, tower1 to tower4),
with "-N" for its starting point N (frost-3; 0, the stage's start, when left out) and "+w" for every
weapon (frost-3+w); or select1, select2 or select3, the stage select with the first four stages open,
the other four, or the tower; or opening-boss (the opening stage's boss as the fight begins) or
opening-scene (the scene after that boss). Without "+w" the player has what a stage needs at least: nothing
in the first four stages, their four weapons in the next four and in the middle stage, all in the tower.

The files are made from the game, so they are kept in work/ (never committed): work/megaman8/devsaves/.
A state is promised only for the build that wrote it; these have loaded in every build since, and in the
game the launcher builds. When one is refused, make them again (--force).

Not set: the bolts, what Dr. Light's lab sells, and Rush's parts.

Not reached: nine starting points, the last ones of five stages (the rooms at their bosses' doors) among
them: tengu-5, tengu-6, grenade-5, sword-4, sword-5, aqua-5, aqua-6, astro-5 and search-3. Entered this way
the room has no floor: the player falls out of it, or never arrives. What the game sets up on the way
there in play is not known yet, so they are not offered: start from the point before and walk.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dev  # noqa: E402

ROOT = dev.ROOT
OUT = os.path.join(ROOT, "work", dev.GAME, "devsaves")

# What is set, in the game's memory (found by reading its code: the routine at 0x0020914C starts a stage,
# the one at 0x06019252 fills the game's save, the one at 0x00278740 is the stage select's choice)
MODE = 0x0602DA5A      # word: the mode (1 title, 2 stage select, 3 a stage, 4 a stage cleared: the save screen) and its step
PROGRESS = 0x0602DA84  # byte: 0 a new game, 1 the opening stage done, 3 the middle stage next, 4 it is done, 6 the tower open
TOWER = 0x0602DA85     # byte: which of the tower's four stages (the stage's number less 10)
STAGE = 0x0602DA86     # byte
START = 0x0602DA89     # byte: which of the stage's starting points (its list: the long at 0x0027D6F0 + 4 * stage)
WEAPONS = 0x060361E0   # four bytes a weapon: 1 when the player has it, 0, its energy (40 is full), 0. The first is the buster
PLAYER = 0x0602FF98    # the player's record: its second byte is 2 when the player can move
BOSS = 0x0602DA98      # long: the boss's record, when there is one
BOSS_LIFE = 0x47       # in it, a byte: 40 is full
HAS_WEAPON = 0x01002800

# The stage select's weapon for each of the eight stages (its table at 0x0029AB61): a stage is cleared when
# the player has that weapon
FIRST_FOUR = (4, 3, 5, 2)
EVERY_WEAPON = tuple(range(1, 10))

# name, what it is, its number of starting points, the progress it is played at, the weapons had by then
STAGES = [
    ("opening", "The opening stage", 3, 0, ()),
    ("frost", "Frost Man's stage", 6, 1, ()),
    ("clown", "Clown Man's stage", 6, 1, ()),
    ("tengu", "Tengu Man's stage", 7, 1, ()),
    ("grenade", "Grenade Man's stage", 6, 1, ()),
    ("sword", "Sword Man's stage", 6, 4, FIRST_FOUR),
    ("aqua", "Aqua Man's stage", 7, 4, FIRST_FOUR),
    ("astro", "Astro Man's stage", 6, 4, FIRST_FOUR),
    ("search", "Search Man's stage", 6, 4, FIRST_FOUR),
    ("duo", "The middle stage (Duo)", 2, 3, FIRST_FOUR),
    ("tower1", "The tower's first stage", 3, 6, EVERY_WEAPON),
    ("tower2", "The tower's second stage", 3, 6, EVERY_WEAPON),
    ("tower3", "The tower's third stage", 4, 6, EVERY_WEAPON),
    ("tower4", "The tower's fourth stage", 2, 6, EVERY_WEAPON),
]
# Starting points that do not work entered this way (the room has no floor: see the top of this file)
NOT_REACHED = {"tengu": (5, 6), "grenade": (5,), "sword": (4, 5), "aqua": (5, 6), "astro": (5,), "search": (3,)}
SELECTS = [
    ("select1", "The stage select: the first four stages open", 1, ()),
    ("select2", "The stage select: the other four open (Down twice and a button turns its page)", 4, FIRST_FOUR),
    ("select3", "The stage select: the tower open (on the second page)", 6, EVERY_WEAPON),
]

# Saves that take playing to get to: the save each starts from, the buttons pressed from there, and whether
# the boss is first left one point of life (in stages B jumps and A shoots)
JUMP_AND_SHOOT = "B*6 B+A*3 B*3 B+A*3 B*3 A*3 -*3 A*3 -*9"
EXTRAS = {
    "opening-boss": ("The opening stage's boss, as the fight begins", "opening-2", "R*200 -*912", False),
    "opening-scene": ("The scene after the opening stage's boss, which is beaten as it begins", "opening-boss",
                      "R*90 " + " ".join([JUMP_AND_SHOOT] * 18), True),
}

# The buttons of an input recording (games/megaman8/movies has two): Start is 0x0800
BUTTONS = {"R": 0x8000, "L": 0x4000, "D": 0x2000, "U": 0x1000, "S": 0x0800, "A": 0x0400, "C": 0x0200, "B": 0x0100, "-": 0}
# From switching on to a new game: Start through the logos, the movie, the title and its menu
BOOT = "-*1600 S*8 -*292 S*8 -*292 S*8 -*292 S*8 -*292 S*8 -*8"


def say(text):
    print(f"devsaves.py: {text}", flush=True)


def stop(text):
    sys.exit(f"devsaves.py: {text}")


class Kit:
    def __init__(self, disc):
        self.disc = os.path.abspath(os.path.join(ROOT, dev.find_disc(disc)))  # (the game is run from a folder of its own)
        self.exe = os.path.join(ROOT, dev.Build("satrecomp").port)
        if not os.path.exists(self.exe):
            stop("the game is not built yet: python tools/dev.py prepare")
        os.makedirs(OUT, exist_ok=True)
        self.high = self.low = None

    def path(self, name):
        return os.path.join(OUT, name + ".state")

    # A run of the game with no window: `inputs` as "S*8 -*20 D+A*2" (buttons held for so many frames). The
    # state is loaded before the first frame and saved after the last. Returns what the game printed.
    def run(self, inputs, load=None, save=None, peek=None, extra=()):
        frame, lines, last = 0, [], None
        for part in inputs.split():
            keys, _, count = part.partition("*")
            mask = 0
            for key in keys.split("+"):
                mask |= BUTTONS[key]
            if mask != last:
                lines.append("%d %04x 0000" % (frame, mask))
                last = mask
            frame += int(count or 1)
        with tempfile.TemporaryDirectory() as scratch:
            movie = os.path.join(scratch, "inputs.txt")
            with open(movie, "w", encoding="utf-8") as f:
                f.write("\n".join(lines) + "\n")
            cmd = [self.exe, "--disc", self.disc, "--headless", "--frames", str(frame), "--movie", movie, *extra]
            if load:
                cmd += ["--state-load", "0:" + load]
            if save:
                cmd += ["--state-save", "%d:%s" % (frame - 1, save)]
            env = dict(os.environ)
            for name in ("MM8_DISCS", "MM8_PSX_DISC", "MM8_VOICE_DISC"):  # (the Saturn disc alone)
                env.pop(name, None)
            if peek is not None:
                env["SATRECOMP_PEEK"] = "%08X" % peek
            done = subprocess.run(cmd, cwd=scratch, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                                  errors="replace")
        if done.returncode != 0:
            stop("the game stopped with %d:\n%s" % (done.returncode, done.stdout[-2000:]))
        if save and not os.path.exists(save):
            stop("the game wrote no state:\n" + done.stdout[-2000:])
        return done.stdout

    # Where the two work RAMs are in a state file. Found, not assumed: the game writes them out beside a
    # state, and each megabyte is looked for in the file.
    def find_memory(self):
        if self.high is not None:
            return
        base = self.base()
        with tempfile.TemporaryDirectory() as scratch:
            state = os.path.join(scratch, "probe.state")
            self.run("-*2", load=base, save=state, extra=["--dump-ram", os.path.join(scratch, "ram_")])
            with open(state, "rb") as f:
                data = f.read()
            found = []
            for name in ("ram_high.bin", "ram_low.bin"):
                with open(os.path.join(scratch, name), "rb") as f:
                    ram = f.read()
                # (a piece of the program is the key: it does not change, and is nowhere else in the file)
                keys = [at for at in range(0, len(ram), 0x1000) if len(set(ram[at:at + 0x1000])) > 64]
                where = None
                for key in keys[:64]:
                    at = data.find(ram[key:key + 0x1000])
                    start = at - key
                    if at < 0 or start < 0 or start + len(ram) > len(data):
                        continue
                    same = sum(data[start + i:start + i + 0x400] == ram[i:i + 0x400] for i in range(0, len(ram), 0x400))
                    if same >= 0.9 * (len(ram) // 0x400):
                        where = start
                        break
                if where is None:
                    stop("the work RAM is not where it was looked for in a state file: the toolkit's states have changed")
                found.append(where)
        self.high, self.low = found

    def offset(self, address):
        self.find_memory()
        if 0x06000000 <= address < 0x06100000:
            return self.high + address - 0x06000000
        if 0x00200000 <= address < 0x00300000:
            return self.low + address - 0x00200000
        stop("not in work RAM: %08X" % address)

    def poke(self, source, target, values):
        with open(source, "rb") as f:
            data = bytearray(f.read())
        for address, size, value in values:
            at = self.offset(address)
            data[at:at + size] = value.to_bytes(size, "big")
        with open(target, "wb") as f:
            f.write(data)

    def peek(self, state, address, size):
        at = self.offset(address)
        with open(state, "rb") as f:
            f.seek(at)
            return int.from_bytes(f.read(size), "big")

    # The new game everything starts from: the stage mode has just begun (its step is 1)
    def base(self):
        path = self.path("new-game")
        if not os.path.exists(path):
            say("a new game, from switching on (once)")
            self.run(BOOT, save=path)
            if self.peek(path, MODE, 2) != 0x0301:
                os.remove(path)
                stop("the recording of Start presses did not reach a new game (the mode is not a stage's)")
        return path

    def setting(self, progress, weapons):
        values = [(PROGRESS, 1, progress)]
        values += [(WEAPONS + 4 * n, 4, HAS_WEAPON if n in weapons else 0) for n in EVERY_WEAPON]
        return values

    def make_stage(self, target, number, start, progress, weapons):
        with tempfile.TemporaryDirectory() as scratch:
            poked = os.path.join(scratch, "poked.state")
            self.poke(self.base(), poked, [(MODE, 2, 0x0300), (STAGE, 1, number), (START, 1, start),
                                           (TOWER, 1, max(number - 10, 0)), *self.setting(progress, weapons)])
            # (when the player can move: looked for in one run, saved in a second)
            seen = self.run("-*2400", load=poked, peek=PLAYER)
            at = None
            for frame, value in re.findall(r"peek\s+(\d+): ([0-9A-Fa-f]{8})", seen):
                if at is None and int(frame) > 60 and (int(value, 16) >> 16) & 0xFF == 2:
                    at = int(frame)
                if at is not None and int(frame) < at + 240 and (int(value, 16) >> 16) & 0xFF != 2:
                    at = None  # (lost as soon as play began: there is no floor there)
                    break
            if at is None:
                return False
            self.run("-*%d" % (at + 2), load=poked, save=target)
        if self.peek(target, STAGE, 1) != number:
            os.remove(target)
            stop("the stage did not load")
        return True

    def make_extra(self, target, source, inputs, beaten):
        boss = self.peek(source, BOSS, 4)
        with tempfile.TemporaryDirectory() as scratch:
            if beaten:
                if not 0x06000000 <= boss < 0x06100000 - BOSS_LIFE:
                    stop("there is no boss in the save this starts from")
                poked = os.path.join(scratch, "poked.state")
                self.poke(source, poked, [(boss + BOSS_LIFE, 1, 1)])
                source = poked
            self.run(inputs, load=source, save=target)
        if beaten:
            fits = self.peek(target, boss + BOSS_LIFE, 1) == 0
        else:  # (a boss, at full life, and the player free to move)
            boss = self.peek(target, BOSS, 4)
            fits = (0x06000000 <= boss < 0x06100000 - BOSS_LIFE and self.peek(target, boss + BOSS_LIFE, 1) == 40 and
                    self.peek(target, PLAYER + 1, 2) == 0x0200)
        if not fits:
            os.remove(target)
            stop("the buttons pressed no longer lead there: the game does not run as it did when they were found")

    def make_select(self, target, progress, weapons):
        with tempfile.TemporaryDirectory() as scratch:
            poked = os.path.join(scratch, "poked.state")
            self.poke(self.base(), poked, [(MODE, 2, 0x0200), *self.setting(progress, weapons)])
            self.run("-*600", load=poked, save=target)
        if self.peek(target, MODE, 1) != 2:
            os.remove(target)
            stop("the stage select did not come up")

    # The game's own save file, written by its save screen: three games
    def make_saves(self, target):
        if os.path.exists(target):
            os.remove(target)
        for slot, (name, about, progress, weapons) in enumerate(SELECTS):
            say("Data %d: %s" % (slot + 1, about.partition(": ")[2]))
            with tempfile.TemporaryDirectory() as scratch:
                poked = os.path.join(scratch, "poked.state")
                self.poke(self.base(), poked, [(MODE, 2, 0x0400), *self.setting(progress, weapons)])
                # Stage clear: Save; System memory; down to the data; yes; any button
                self.run("-*300 A*2 -*298 A*2 -*148 " + "D*2 -*38 " * slot + "A*2 -*148 A*2 -*398 A*2 -*198", load=poked,
                         extra=["--backup", target])
        with open(target, "rb") as f:
            games = saved_games(f.read())
        if [game and game[0] for game in games] != [select[2] for select in SELECTS]:
            stop("the save screen did not write the three games (found: %s)" % games)


# The games in the game's save file: for each of its three, None or (progress, the weapons had). The file is
# the Saturn's backup memory (blocks of 64 bytes: a save's first has its name, its size and the list of its
# other blocks, each of which starts with four bytes that are not the save's); the game's save is three
# blocks of 0x34 bytes, each a sum of its bytes and then the bytes (and all three a second time).
def saved_games(data):
    for at in range(0x80, len(data) - 0x40, 0x40):
        if data[at:at + 4] != b"\x80\x00\x00\x00" or data[at + 4:at + 15] != b"MEGAMAN_8__":
            continue
        size = int.from_bytes(data[at + 0x1E:at + 0x22], "big")
        stream, pos = bytearray(data[at + 4:at + 0x40]), 0x1E
        while pos + 2 <= len(stream):
            block = int.from_bytes(stream[pos:pos + 2], "big")
            pos += 2
            if block == 0:
                break
            stream += data[block * 0x40 + 4:(block + 1) * 0x40]
        save, games = stream[pos:pos + size], []
        for n in range(3):
            game = save[n * 0x34:(n + 1) * 0x34]
            whole = len(game) == 0x34 and any(game) and int.from_bytes(game[:2], "big") == sum(game[2:]) & 0xFFFF
            games.append((game[2], tuple(w for w in EVERY_WEAPON if game[6 + w])) if whole else None)
        return games
    return [None, None, None]


def parse(name, weapons):
    if name in EXTRAS:
        return ("extra", name, 0, False)
    m = re.fullmatch(r"([a-z]+\d?)(?:-(\d+))?(\+w)?", name)
    if not m:
        stop("not a save's name: %s (see: python tools/devsaves.py list)" % name)
    stage, start, every = m.group(1), int(m.group(2) or 0), bool(m.group(3)) or weapons
    for select in SELECTS:
        if select[0] == stage and not m.group(2):
            return ("select", select, 0, every)
    for number, entry in enumerate(STAGES):
        if entry[0] == stage:
            if start >= entry[2]:
                stop("%s has starting points 0 to %d" % (stage, entry[2] - 1))
            if start in NOT_REACHED.get(stage, ()):
                stop("%s-%d is not reached this way (the top of this file says why): start from the point before"
                     % (stage, start))
            return ("stage", (number, entry), start, every)
    stop("not a save's name: %s (see: python tools/devsaves.py list)" % name)


def filename(name, weapons):
    kind, what, start, every = parse(name, weapons)
    if kind == "extra":
        return what
    base = what[0] if kind == "select" else what[1][0] + ("-%d" % start if start else "")
    return base + ("+w" if every else "")


def make(kit, name, weapons, force=False):
    kind, what, start, every = parse(name, weapons)
    full = filename(name, weapons)
    target = kit.path(full)
    if os.path.exists(target) and not force:
        return target
    if kind == "extra":
        about, parent, inputs, beaten = EXTRAS[what]
        source = make(kit, parent, False)
        say("%s: %s" % (full, about))
        kit.make_extra(target, source, inputs, beaten)
    elif kind == "select":
        _, about, progress, has = what
        say("%s: %s" % (full, about))
        kit.make_select(target, progress, EVERY_WEAPON if every else has)
    else:
        number, (_, about, _, progress, has) = what
        say("%s: %s, starting point %d%s" % (full, about, start, ", every weapon" if every else ""))
        if not kit.make_stage(target, number, start, progress, EVERY_WEAPON if every else has):
            stop("the player is lost as soon as play begins there, or never arrives: not reached this way")
    return target


def listing():
    def made(name):
        return "made" if os.path.exists(os.path.join(OUT, name + ".state")) else "    "
    print("Stages (NAME, or NAME-N for starting point N, with +w for every weapon):")
    for name, about, starts, _, _ in STAGES:
        points = [n for n in range(starts) if n not in NOT_REACHED.get(name, ())]
        have = [str(n) for n in points if os.path.exists(os.path.join(OUT, name + ("-%d" % n if n else "") + ".state"))]
        print("  %-8s %-26s starting points %-14s%s" % (name, about, " ".join(str(n) for n in points),
                                                      "  made: " + " ".join(have) if have else ""))
    print("Stage select screens, and places that take playing to get to:")
    for name, about in [(select[0], select[1]) for select in SELECTS] + [(name, EXTRAS[name][0]) for name in EXTRAS]:
        print("  %-13s %s  %s" % (name, made(name), about))
    print("They are kept in " + OUT)


def slots(kit, folder, names, weapons):
    if not os.path.isdir(folder):
        stop("no such folder: " + folder)
    if len(names) > 9:
        stop("there are nine slots")
    lines = []
    for slot, name in enumerate(names, 1):
        source = make(kit, name, weapons)
        shutil.copyfile(source, os.path.join(folder, "state%d.bin" % slot))
        lines.append("slot %d: %s" % (slot, filename(name, weapons)))
    with open(os.path.join(folder, "devsaves-slots.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    print("\n".join(lines))
    say("in the game: F6 and F7 choose the slot, F9 loads it (or the menu that Esc opens)")


def saves(kit, folder, replace):
    made = os.path.join(OUT, "backup.bin")
    kit.make_saves(made)
    say("the game's save file with three games: " + made)
    if not folder:
        return
    if not os.path.isdir(folder):
        stop("no such folder: " + folder)
    target = os.path.join(folder, "backup.bin")
    if os.path.exists(target):
        if not replace:
            stop("there is a save file in that folder already (%s): --replace keeps it as backup.bin.before-devsaves" % target)
        kept = target + ".before-devsaves"
        if os.path.exists(kept):
            stop("a save file was kept there before, and would be lost: " + kept)
        shutil.move(target, kept)
        say("the save file that was there is kept as " + kept)
    shutil.copyfile(made, target)
    say("copied to " + target + ": Continue, on the title's menu, loads a game from it")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--disc")
    parser.add_argument("--weapons", action="store_true")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--force", action="store_true")
    parser.add_argument("--replace", action="store_true")
    parser.add_argument("command", choices=["list", "make", "play", "slots", "saves"])
    parser.add_argument("rest", nargs="*")
    argv = sys.argv[1:]
    extra = []
    if "--" in argv:
        extra = argv[argv.index("--") + 1:]
        argv = argv[:argv.index("--")]
    args = parser.parse_args(argv)

    if args.command == "list":
        listing()
        return
    kit = Kit(args.disc)
    if args.command == "make":
        names = args.rest
        if args.all:
            names = [name + ("-%d" % n if n else "") for name, _, starts, _, _ in STAGES for n in range(starts)
                     if n not in NOT_REACHED.get(name, ())]
            names += [select[0] for select in SELECTS] + list(EXTRAS)
        elif not names:
            names = [stage[0] for stage in STAGES] + [select[0] for select in SELECTS]
        for name in names:
            make(kit, name, args.weapons, args.force)
        say("%d made, in %s" % (len(names), OUT))
    elif args.command == "play":
        if len(args.rest) != 1:
            stop("play takes one name")
        state = make(kit, args.rest[0], args.weapons)
        backup = os.path.join(ROOT, "work", dev.GAME, "backup.bin")
        sys.exit(subprocess.run([kit.exe, "--disc", kit.disc, "--backup", backup, "--state-load", "0:" + state, *extra],
                                cwd=ROOT).returncode)
    elif args.command == "slots":
        if len(args.rest) < 2:
            stop("slots takes the folder and the names")
        slots(kit, args.rest[0], args.rest[1:], args.weapons)
    elif args.command == "saves":
        saves(kit, args.rest[0] if args.rest else None, args.replace)


if __name__ == "__main__":
    main()
