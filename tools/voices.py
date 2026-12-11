#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Japanese voices: finds which of the Japanese PlayStation disc's voice clips each English voice of the
Saturn disc is, and writes the table games/megaman8/src/voices.cpp rebuilds the Saturn's sound banks from.

  python tools/voices.py SATURN_DISC PLAYSTATION_USA_DISC PLAYSTATION_JAPAN_DISC [--out FILE]

The discs: Mega Man 8 (USA) for the Saturn (T-1216H), Mega Man 8 (USA) for the PlayStation (SLUS-00453) and
Rockman 8: Metal Heroes (Japan) for the PlayStation (SLPS-00630): a .cue, or the .bin of the data track. The
table is numbers alone (which sample of which bank, which clip of which file, lengths and a loudness); nothing
of the discs goes into it. Needs numpy.

How: on both systems a scene's music and its spoken lines are one sound bank. The PlayStation's are
SOUND/PBGMxx.PAC; the clips that differ between its English and Japanese discs are the voices. Each sample of
each Saturn bank is compared with those English clips: decoded, stretched to the Saturn sample's length (the
Saturn keeps its voices at a lower rate), and correlated in short windows, each allowed a small shift (the two
releases' clips are not cut exactly alike). A sample is taken to be a clip when the best correlation is at
least 0.5, or at least 0.33 and three times the next best; the rest stay as they are.
"""
import argparse
import hashlib
import os
import re
import struct
import sys

try:
    import numpy as np
except ImportError:
    sys.exit("voices.py needs numpy (pip install numpy)")

TONE_BANK, SEQUENCE = 0x203, 0x201  # the Saturn PAC's entries (big-endian)
VAB_HEADER, VAB_BODY = 4, 0x201     # the PlayStation's (little-endian)


# --- Disc images ---------------------------------------------------------------------------------------------

class Disc:
    """An ISO 9660 data track: 2048-byte sectors, or raw 2352-byte ones of mode 1 or mode 2 form 1."""

    def __init__(self, path):
        if os.path.isdir(path):
            cues = [f for f in os.listdir(path) if f.lower().endswith(".cue")]
            if not cues:
                sys.exit(f"{path}: no .cue in this folder")
            path = os.path.join(path, cues[0])
        if path.lower().endswith(".cue"):
            text = open(path, encoding="utf-8", errors="replace").read()
            m = re.search(r'FILE\s+"([^"]+)"', text)
            if not m:
                sys.exit(f"{path}: no FILE line")
            path = os.path.join(os.path.dirname(path), m.group(1))
        self.f = open(path, "rb")
        head = self.f.read(16)
        self.raw = head[:12] == b"\x00" + b"\xff" * 10 + b"\x00"
        if self.raw:
            self.f.seek(16 * 2352 + 15)
            self.offset = 24 if self.f.read(1) == b"\x02" else 16
        self.files = {}
        pvd = self.sector(16)
        if pvd[1:6] != b"CD001":
            sys.exit(f"{path}: not an ISO 9660 data track")
        self.system = pvd[8:40].decode("ascii", "replace").strip()
        root = pvd[156:190]
        self._walk(struct.unpack_from("<I", root, 2)[0], struct.unpack_from("<I", root, 10)[0], "", 0)

    def sector(self, n):
        if self.raw:
            self.f.seek(n * 2352 + self.offset)
        else:
            self.f.seek(n * 2048)
        return self.f.read(2048)

    def _walk(self, lba, size, path, depth):
        data = b"".join(self.sector(lba + i) for i in range((size + 2047) // 2048))
        i = 0
        while i < size:
            n = data[i]
            if n == 0:
                i = (i // 2048 + 1) * 2048
                continue
            name = data[i + 33:i + 33 + data[i + 32]].decode("ascii", "replace").split(";")[0]
            at, length = struct.unpack_from("<I", data, i + 2)[0], struct.unpack_from("<I", data, i + 10)[0]
            if name not in ("\x00", "\x01"):
                if data[i + 25] & 2:
                    if depth < 4:
                        self._walk(at, length, path + name + "/", depth + 1)
                else:
                    self.files[path + name] = (at, length)
            i += n

    def read(self, name):
        at, length = self.files[name]
        return b"".join(self.sector(at + i) for i in range((length + 2047) // 2048))[:length]


# --- The banks -----------------------------------------------------------------------------------------------

def pac(data, big):
    """A PAC file's entries: {type: bytes}. A count, a total, then (type, size) pairs; the entries from 0x800,
    each starting on a 0x800 boundary."""
    e = ">I" if big else "<I"
    count = struct.unpack_from(e, data, 0)[0]
    out, at = {}, 0x800
    for k in range(count):
        kind, size = struct.unpack_from(e, data, 8 + 8 * k)[0], struct.unpack_from(e, data, 12 + 8 * k)[0]
        out[kind] = data[at:at + size]
        at += (size + 0x7FF) & ~0x7FF
    return out


def saturn_samples(bank):
    """The samples a Saturn tone bank's layers name: {start: (end-address count, 8-bit, loop mode)}. The bank:
    u16 offsets (mixer, velocity, PEG, PLFO tables, then one per voice); a voice: 4 bytes (byte 2: its layers
    less one), then 0x20 bytes a layer, the SCSP slot's first registers (SA, LSA, LEA) at +2."""
    offsets, i = [], 0
    while not offsets or i < offsets[0]:
        offsets.append(struct.unpack_from(">H", bank, i)[0])
        i += 2
    samples = {}
    for voice in offsets[4:]:
        for layer in range(bank[voice + 2] + 1):
            at = voice + 4 + 0x20 * layer
            r0 = struct.unpack_from(">H", bank, at + 2)[0]
            start = (r0 & 0xF) << 16 | struct.unpack_from(">H", bank, at + 4)[0]
            samples.setdefault(start, (struct.unpack_from(">H", bank, at + 8)[0], (r0 >> 4) & 1, (r0 >> 5) & 3))
    return samples


def vab_clips(data):
    """A PlayStation sound pack's ADPCM clips, as their bytes."""
    p = pac(data, False)
    head, body = p[VAB_HEADER], p[VAB_BODY]
    programs, _, clips = struct.unpack_from("<HHH", head, 0x12)
    sizes = 32 + 128 * 16 + programs * 16 * 32
    out, at = [], 0
    for i in range(1, clips + 1):
        size = struct.unpack_from("<H", head, sizes + 2 * i)[0] << 3
        out.append(body[at:at + size])
        at += size
    return out


FILTERS = [(0, 0), (60, 0), (115, -52), (98, -55), (122, -60)]


def adpcm(data):
    """The PlayStation's sound: 16-byte blocks (shift and filter, flags, 28 four-bit samples)."""
    out, s1, s2 = [], 0, 0
    for k in range(0, len(data) - 15, 16):
        shift, f0, f1 = data[k] & 15, *FILTERS[min(data[k] >> 4, 4)]
        for byte in data[k + 2:k + 16]:
            for nibble in (byte & 15, byte >> 4):
                v = ((nibble - 16 if nibble > 7 else nibble) << 12) >> shift
                v += (s1 * f0 + s2 * f1 + 32) >> 6
                v = max(-32768, min(32767, v))
                s2, s1 = s1, v
                out.append(v)
    return np.array(out, dtype=np.float32) / 32768


def stretch(x, n):
    return np.interp(np.linspace(0, len(x) - 1, n), np.arange(len(x)), x)


def envelope(x, n):
    m = len(x) // n
    e = np.abs(x[:m * n]).reshape(m, n).mean(1)
    return (e - e.mean()) / (e.std() + 1e-9)


def likeness(x, y, win=1024, lag=48):
    """x stretched onto y: over windows of y, the best |correlation| within +-lag samples; the median."""
    xr = stretch(x, len(y))
    scores = []
    for s in range(lag, len(y) - win - lag, win):
        b = y[s:s + win]
        if np.abs(b).max() < 4:
            continue
        b = b - b.mean()
        nb = np.linalg.norm(b)
        best = 0.0
        for shift in range(-lag, lag + 1, 2):
            a = xr[s + shift:s + shift + win]
            a = a - a.mean()
            best = max(best, abs(float(np.dot(a, b))) / (np.linalg.norm(a) * nb + 1e-9))
        scores.append(best)
    return float(np.median(scores)) if scores else 0.0


def fnv(data):
    h = 0xCBF29CE484222325
    for b in data:
        h = ((h ^ b) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return h


# --- Matching ------------------------------------------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("saturn")
    ap.add_argument("psx_usa")
    ap.add_argument("psx_japan")
    ap.add_argument("--out", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "games",
                                                  "megaman8", "src", "voices_table.h"))
    a = ap.parse_args()
    saturn, usa, japan = Disc(a.saturn), Disc(a.psx_usa), Disc(a.psx_japan)
    for disc, system, name in ((saturn, "SEGA", "the Saturn"), (usa, "PLAYSTATION", "the US PlayStation"),
                               (japan, "PLAYSTATION", "the Japanese PlayStation")):
        if not disc.system.startswith(system):
            sys.exit(f"That is not {name} disc (its volume says {disc.system!r})")
    if "SLUS_004.53" not in usa.files or "SLPS_006.30" not in japan.files:
        sys.exit("The PlayStation discs must be SLUS-00453 (USA) and SLPS-00630 (Japan)")

    # The English clips that the Japanese disc has otherwise (one of each, by its bytes)
    clips, seen = {}, set()
    for name in sorted(n for n in usa.files if re.fullmatch(r"SOUND/PBGM[0-9A-F]{2}\.PAC", n)):
        english, japanese = vab_clips(usa.read(name)), vab_clips(japan.read(name))
        number = int(name[10:12], 16)
        for i in range(min(len(english), len(japanese))):
            if english[i] != japanese[i] and hashlib.sha1(english[i]).digest() not in seen:
                seen.add(hashlib.sha1(english[i]).digest())
                clips[(number, i)] = (adpcm(english[i]), len(japanese[i]) // 16 * 28)
    print(f"{len(clips)} English clips that the Japanese disc has otherwise", file=sys.stderr)

    rows, banks = [], []
    for name in sorted(saturn.files):
        if not name.endswith(".PAC"):
            continue
        parts = pac(saturn.read(name), True)
        if TONE_BANK not in parts or SEQUENCE not in parts or len(parts) != 2:
            continue
        bank = parts[TONE_BANK]
        found = []
        for start, (end, eight, loop) in sorted(saturn_samples(bank).items()):
            if not eight or end < 1500 or loop:
                continue
            y = np.frombuffer(bank[start:start + end], dtype=np.int8).astype(np.float32)
            first = []
            for key, (x, _) in clips.items():
                ratio = end / len(x)
                if 0.4 < ratio < 1.05:
                    ex, ey = envelope(x, 64), envelope(y, max(1, round(64 * ratio)))
                    m = min(len(ex), len(ey))
                    if m >= 10:
                        first.append((float(np.dot(ex[:m], ey[:m]) / m), key))
            first.sort(reverse=True)
            scored = sorted(((likeness(clips[k][0], y), k) for _, k in first[:4]), reverse=True)
            if not scored:
                continue
            best, key = scored[0]
            runner = scored[1][0] if len(scored) > 1 else 0.0
            if best >= 0.5 or (best >= 0.33 and best >= 3 * runner):
                x = stretch(clips[key][0], end)
                gain = float(np.sqrt((y ** 2).mean()) / (np.sqrt((x ** 2).mean()) + 1e-9))
                found.append((start, end, key[0], key[1], len(clips[key][0]), clips[key][1], gain, best))
        if found:
            banks.append((name[:-4], len(bank), fnv(bank), len(rows), len(found)))
            rows += found
            print(f"{name}: {len(found)} voices", file=sys.stderr)

    lines = [
        "// SPDX-License-Identifier: GPL-3.0-only",
        "// Written by tools/voices.py (the discs compared: Mega Man 8 for the Saturn, USA; Mega Man 8 for the PlayStation,",
        "// USA; Rockman 8: Metal Heroes for the PlayStation, Japan). Numbers alone: see voices.cpp.",
        "#pragma once",
        "",
        "#include <cstdint>",
        "",
        "namespace mm8::voices {",
        "",
        "// A voice: the sample of the Saturn bank (where its layers start it, and its end address: the English",
        "// sample's length), the Japanese disc's clip (SOUND/PBGMxx.PAC, its number there), the English",
        "// PlayStation clip's length and the Japanese one's in samples, and the loudness to give it (8-bit",
        "// sample per unit of the PlayStation's, to sound as loud as the English line)",
        "struct Voice {",
        "    uint32_t start;",
        "    uint16_t end;",
        "    uint8_t pack, clip;",
        "    uint32_t english, japanese;",
        "    float gain;",
        "};",
        "",
        "// A Saturn file whose bank has voices: its name (without .PAC), its bank's size and hash (LiftHash),",
        "// and its voices in kVoices",
        "struct Bank {",
        "    const char *name;",
        "    uint32_t size;",
        "    uint64_t hash;",
        "    uint16_t first, count;",
        "};",
        "",
        "inline constexpr Voice kVoices[] = {",
    ]
    for start, end, pack_, clip, english, japanese, gain, best in rows:
        lines.append(f"    {{0x{start:05X}, {end}, 0x{pack_:02X}, {clip}, {english}, {japanese}, {gain:.2f}f}}, // {best:.2f}")
    lines += ["};", "", "inline constexpr Bank kBanks[] = {"]
    for name, size, h, first, count in banks:
        lines.append(f'    {{"{name}", 0x{size:X}, 0x{h:016X}ull, {first}, {count}}},')
    lines += ["};", "", "} // namespace mm8::voices", ""]
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print(f"{len(rows)} voices in {len(banks)} banks: {a.out}", file=sys.stderr)


if __name__ == "__main__":
    main()
