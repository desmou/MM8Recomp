// SPDX-License-Identifier: GPL-3.0-only
// Tengu Man's stage music, the PlayStation's: with a PlayStation disc of the game, its tune for the stage
// (SOUND/PBGM05.PAC) is played here in place of the Saturn's, which is another tune (the first song of
// ST03A.PAC).
//
// The Saturn's music is sequence 0 of Sega's sound library (SND), which the game drives through five routines:
// StartSeq starts a song of a bank in sound memory, SetSeqVl sets a sequence's volume, PauseSeq, ContSeq and
// StopSeq do what they say. Each is caught here for sequence 0. When StartSeq starts the Saturn's Tengu song
// (told by its bytes in sound memory, not by the stage: the boss's room starts the first song of the same bank
// number, its own), the PlayStation's starts with it, and while that one is heard the Saturn's goes on at
// volume 0. The game's own volume, pauses and stops for sequence 0 are the PlayStation tune's too. The two play
// side by side, so the choice can be changed at any time and the tune chosen goes on where it is. A change of
// choice reaches the Saturn's volume from the sound queue routine the game runs each frame.
//
// The PlayStation's file holds a VAB, the instruments (programs of tones: each a sample of its sound chip's ADPCM,
// with a key range, a centre key, a volume, a pan and an envelope), and a SEQ, the score (MIDI-like; 9 channels
// here, looped by the Sony sound library's marks, controller 99 = 20 where the loop starts and 30 where it goes
// back). Played as the PlayStation's sound chip (the SPU) plays a voice: its ADPCM decoding, pitch counter,
// 4-point Gaussian interpolation and ADSR envelope, written from the psx-spx documentation, at its 44,100 samples
// a second, which is the Saturn's rate too. None of this tune's tones asks for reverb.
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <vector>

#include "game.h"
#include "lift.h"
#include "parts.h"
#include "psx_movie.h"
#include "state.h"

namespace mm8 {

namespace {
    constexpr char kTenguMusic[] = "tengu_music"; // 0: the PlayStation's, 1: the Saturn's

    // Sega's sound library (each starts with mov.l r14,@-r15). r4: the sequence; StartSeq r5 the bank, r6 the
    // song, r7 the priority; SetSeqVl r5 the volume (0-127), r6 the rate (the game's always 0). r0: 0 done,
    // 1 busy (nothing done).
    constexpr uint32_t kStartSeq = 0x0601713C, kStartSeqSize = 0x84;
    constexpr uint64_t kStartSeqHash = 0x1971014209E694E2ull;
    constexpr uint32_t kStopSeq = 0x060171C0, kStopSeqSize = 0x50;
    constexpr uint64_t kStopSeqHash = 0x137ABFA10828A850ull;
    constexpr uint32_t kPauseSeq = 0x06017210, kPauseSeqSize = 0x50;
    constexpr uint64_t kPauseSeqHash = 0x6D2E6601CFAB6493ull;
    constexpr uint32_t kContSeq = 0x06017260, kContSeqSize = 0x50;
    constexpr uint64_t kContSeqHash = 0xAC525E2DD61F5F51ull;
    constexpr uint32_t kSetSeqVl = 0x060172B0, kSetSeqVlSize = 0x76;
    constexpr uint64_t kSetSeqVlHash = 0x4EC2DD5DC2568B2Bull;
    // The game's sound queue, once or twice a frame (no arguments; it starts the music asked for)
    constexpr uint32_t kSoundQueue = 0x0600BC8C, kSoundQueueSize = 0x22A;
    constexpr uint64_t kSoundQueueHash = 0xF4908EC11E974368ull;

    // Bank 1's songs as the stages load them, in sound memory: a count (16 bits), then where each starts (32 bits,
    // from here). The Saturn's Tengu song is the first of ST03A.PAC's: so long, with that LiftHash.
    constexpr uint32_t kBankOneSongs = 0x05A7D400;
    constexpr uint32_t kTenguSongSize = 6018;
    constexpr uint64_t kTenguSongHash = 0xE08C264EBAC092A9ull;

    // Loudness, in 65536ths: the PlayStation tune's RMS made the Saturn's (measured in the stage, standing:
    // about 11,500 as played here, against 4,000)
    constexpr int32_t kGain = 0x5A00;

    // The SPU's interpolation (psx-spx, "4-Point Gaussian Interpolation")
    constexpr int16_t kGauss[512] = {
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
        0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 3, 3,
        3, 4, 4, 5, 5, 6, 7, 7, 8, 9, 9, 10, 11, 12, 13, 14,
        15, 16, 17, 18, 19, 21, 22, 24, 25, 27, 28, 30, 32, 33, 35, 37,
        39, 41, 44, 46, 48, 51, 53, 56, 58, 61, 64, 67, 70, 73, 77, 80,
        84, 87, 91, 95, 99, 103, 107, 111, 116, 120, 125, 130, 135, 140, 145, 150,
        156, 161, 167, 173, 179, 186, 192, 199, 205, 212, 219, 227, 234, 242, 250, 257,
        266, 274, 283, 291, 300, 309, 319, 328, 338, 348, 358, 369, 379, 390, 401, 412,
        424, 436, 448, 460, 473, 485, 498, 512, 525, 539, 553, 567, 582, 597, 612, 627,
        643, 659, 675, 692, 708, 726, 743, 761, 779, 797, 816, 835, 854, 874, 894, 914,
        935, 956, 977, 999, 1020, 1043, 1066, 1089, 1112, 1136, 1160, 1184, 1209, 1234, 1260, 1286,
        1312, 1339, 1366, 1394, 1422, 1450, 1479, 1508, 1537, 1567, 1598, 1628, 1660, 1691, 1723, 1756,
        1789, 1822, 1856, 1890, 1924, 1959, 1995, 2031, 2067, 2104, 2141, 2179, 2217, 2256, 2295, 2334,
        2374, 2415, 2456, 2497, 2539, 2582, 2624, 2668, 2712, 2756, 2801, 2846, 2892, 2938, 2985, 3032,
        3079, 3128, 3176, 3225, 3275, 3325, 3376, 3427, 3479, 3531, 3584, 3637, 3691, 3745, 3799, 3855,
        3910, 3967, 4023, 4081, 4138, 4197, 4255, 4315, 4374, 4435, 4495, 4557, 4619, 4681, 4744, 4807,
        4871, 4935, 5000, 5065, 5131, 5197, 5264, 5332, 5399, 5468, 5536, 5606, 5676, 5746, 5817, 5888,
        5959, 6032, 6104, 6177, 6251, 6325, 6400, 6475, 6550, 6626, 6702, 6779, 6856, 6934, 7012, 7091,
        7170, 7249, 7329, 7409, 7490, 7571, 7653, 7735, 7817, 7900, 7983, 8066, 8150, 8234, 8319, 8404,
        8489, 8575, 8661, 8748, 8834, 8922, 9009, 9097, 9185, 9273, 9362, 9451, 9541, 9630, 9720, 9811,
        9901, 9992, 10083, 10174, 10266, 10358, 10450, 10542, 10635, 10727, 10820, 10913, 11007, 11100, 11194, 11288,
        11382, 11476, 11571, 11665, 11760, 11855, 11950, 12045, 12140, 12236, 12331, 12427, 12522, 12618, 12714, 12809,
        12905, 13001, 13097, 13193, 13289, 13385, 13481, 13577, 13673, 13769, 13865, 13961, 14056, 14152, 14248, 14343,
        14439, 14534, 14630, 14725, 14820, 14915, 15010, 15104, 15199, 15293, 15387, 15481, 15575, 15669, 15762, 15855,
        15948, 16041, 16133, 16226, 16317, 16409, 16500, 16592, 16682, 16773, 16863, 16953, 17042, 17131, 17220, 17308,
        17396, 17484, 17571, 17658, 17744, 17830, 17916, 18001, 18086, 18170, 18254, 18337, 18420, 18502, 18584, 18665,
        18746, 18826, 18905, 18985, 19063, 19141, 19219, 19295, 19372, 19447, 19522, 19597, 19671, 19744, 19816, 19888,
        19959, 20030, 20100, 20169, 20238, 20306, 20373, 20439, 20505, 20570, 20634, 20698, 20760, 20822, 20884, 20944,
        21004, 21063, 21121, 21178, 21235, 21290, 21345, 21399, 21452, 21505, 21556, 21607, 21657, 21706, 21754, 21801,
        21848, 21893, 21938, 21982, 22025, 22066, 22107, 22148, 22187, 22225, 22262, 22299, 22334, 22369, 22402, 22435,
        22467, 22498, 22527, 22556, 22584, 22611, 22637, 22662, 22686, 22709, 22731, 22752, 22772, 22791, 22809, 22826,
        22842, 22857, 22872, 22885, 22897, 22908, 22918, 22927, 22935, 22942, 22948, 22953, 22957, 22960, 22962, 22963,
    };
    // ADPCM: the two filters' weights for the sample before and the one before that (in 64ths)
    constexpr int32_t kFilterNew[5] = {0, 60, 115, 98, 122};
    constexpr int32_t kFilterOld[5] = {0, 0, -52, -55, -60};

    // --- The PlayStation's file

    struct Tone {
        uint8_t volume, pan, center, shift, low, high;
        uint16_t adsr1, adsr2; // as the SPU's registers take them
        uint32_t start;        // its sample, in Music::samples
    };
    struct Program {
        uint8_t volume = 0, pan = 64;
        std::vector<Tone> tones;
    };
    struct Music {
        bool tried = false, loaded = false;
        uint8_t volume = 127;           // the VAB's
        std::vector<Program> programs; // 128
        std::vector<uint8_t> samples;  // the SPU's ADPCM, 16-byte blocks
        std::vector<uint8_t> score;    // the SEQ
        uint32_t resolution = 48;      // ticks a quarter note
        uint32_t tempo = 500000;       // microseconds a quarter note, at the start
    };
    Music g_music;

    uint32_t Le16(const std::vector<uint8_t> &d, size_t at) {
        return at + 2 <= d.size() ? d[at] | d[at + 1] << 8 : 0;
    }
    uint32_t Le32(const std::vector<uint8_t> &d, size_t at) {
        return at + 4 <= d.size() ? Le16(d, at) | Le16(d, at + 2) << 16 : 0;
    }

    // PBGM05.PAC: a count of parts and their total, then each one's type and size (32 bits each); the parts from
    // 0x800 on, each at a multiple of 0x800. Type 4 the VAB's header, 0x201 its samples, 1 the SEQ.
    bool Read(PsxDisc &disc) {
        std::vector<uint8_t> pac, header;
        if (!disc.ReadFile("SOUND/PBGM05.PAC", pac)) {
            return false;
        }
        const uint32_t count = Le32(pac, 0);
        if (count > 250) {
            return false;
        }
        size_t at = 0x800;
        for (uint32_t k = 0; k < count; k++) {
            const uint32_t type = Le32(pac, 8 + 8 * k), size = Le32(pac, 12 + 8 * k);
            if (at + size > pac.size()) {
                return false;
            }
            std::vector<uint8_t> part(pac.begin() + at, pac.begin() + at + size);
            if (type == 4) {
                header = std::move(part);
            } else if (type == 0x201) {
                g_music.samples = std::move(part);
            } else if (type == 1) {
                g_music.score = std::move(part);
            }
            at += (size + 0x7FF) & ~size_t{0x7FF};
        }
        // The VAB's header: 32 bytes ("pBAV", ... the programs used at 18, the master volume at 24); 128 programs of
        // 16 bytes (their tones, volume, pan at 0, 1, 4); each program used's 16 tones of 32 bytes; then 256 sample
        // sizes (16 bits, in 8 bytes; the first is no sample's)
        const std::vector<uint8_t> &h = header;
        const uint32_t used = Le16(h, 18);
        const size_t tonesAt = 32 + 2048, sizesAt = tonesAt + used * 512;
        if (Le32(h, 0) != 0x56414270 || used > 128 || h.size() < sizesAt + 512) {
            return false;
        }
        g_music.volume = h[24];
        uint32_t starts[256] = {}; // (sample n starts where those before it end)
        for (int n = 1; n < 256; n++) {
            starts[n] = starts[n - 1] + Le16(h, sizesAt + 2 * (n - 1)) * 8;
        }
        g_music.programs.assign(128, Program{});
        uint32_t slot = 0;
        for (int p = 0; p < 128 && slot < used; p++) {
            const size_t at = 32 + 16 * p;
            const uint32_t tones = std::min<uint32_t>(h[at], 16);
            if (tones == 0) {
                continue;
            }
            Program &program = g_music.programs[p];
            program.volume = h[at + 1];
            program.pan = h[at + 4];
            for (uint32_t t = 0; t < tones; t++) {
                // (priority, mode, volume, pan, centre key, its fine tuning, lowest key, highest key at 0-7;
                // ADSR at 16 and 18, the sample's number at 22)
                const size_t a = tonesAt + (slot * 16 + t) * 32;
                const uint32_t sample = Le16(h, a + 22);
                if (sample == 0 || sample > 255 || starts[sample] >= g_music.samples.size()) {
                    continue;
                }
                program.tones.push_back({h[a + 2], h[a + 3], h[a + 4], h[a + 5], h[a + 6], h[a + 7],
                                         static_cast<uint16_t>(Le16(h, a + 16)), static_cast<uint16_t>(Le16(h, a + 18)),
                                         starts[sample]});
            }
            slot++;
        }
        // The SEQ: "pQES", a version, the resolution (16 bits) at 8 and the tempo (24 bits) at 10, both big-endian;
        // the events from 15
        const std::vector<uint8_t> &s = g_music.score;
        if (s.size() < 16 || memcmp(s.data(), "pQES", 4) != 0) {
            return false;
        }
        g_music.resolution = s[8] << 8 | s[9];
        g_music.tempo = s[10] << 16 | s[11] << 8 | s[12];
        return g_music.resolution != 0 && g_music.tempo != 0;
    }

    bool Loaded() {
        if (!g_music.tried) {
            g_music.tried = true;
            for (OtherDisc which : {OtherDisc::UsaPlayStation, OtherDisc::JapanPlayStation}) {
                if (PsxDisc *disc = Disc(which); disc && Read(*disc)) {
                    g_music.loaded = true;
                    break;
                }
            }
        }
        return g_music.loaded;
    }

    // --- Playing it (all of this is saved with the game's state)

    enum : uint8_t { kOff, kAttack, kDecay, kSustain, kRelease };

    struct Voice {
        uint8_t phase, channel, key, flags; // flags: the current block's (1 its last, 2 go back, 4 come back here)
        bool decoded;                       // the current block is in `samples`
        uint16_t adsr1, adsr2;
        uint32_t pitch;                     // 0x1000: a sample of the voice's for each one heard
        uint32_t address, repeat;           // in Music::samples: the current block, and where "go back" goes
        uint32_t counter, envelopeCounter;
        int32_t level;                      // the envelope's, 0-0x7FFF
        int32_t loudness, pan;              // the note's, before the channel's volume and pan
        int32_t left, right;                // 0-0x7FFF
        int32_t history[2];
        int16_t samples[3 + 28];            // the block before's last three, then the current block's
        uint32_t age;
    };
    struct Channel {
        uint8_t program, volume, pan;
    };
    struct Player {
        bool playing;          // the Saturn's Tengu song is sequence 0's (so this one plays, heard or not)
        bool paused;
        uint32_t at;           // the next event's in the score
        uint32_t wait;         // ticks before it
        uint8_t status;        // (running status)
        uint32_t tempo;
        uint64_t clock;        // toward the next tick
        uint32_t loopAt;       // where the loop goes back to (0: none)
        Channel channels[16];
        Voice voices[24];
        uint32_t ages;
        uint8_t gameVolume;    // what the game last gave sequence 0
        uint8_t saturnVolume;  // what sequence 0 has (the game's, or 0 while this one is heard)
        int32_t heard;         // 0-0x10000, toward the choice's
    };
    Player g_player = {};
    int g_choice = 0;
    void (*g_frameBefore)() = nullptr;
    void (*g_stateBefore)(satrecomp::Archive &) = nullptr;

    bool Heard() {
        return g_player.playing && g_choice == 0 && g_music.loaded;
    }
    uint8_t SaturnVolume() {
        return Heard() ? 0 : g_player.gameVolume;
    }

    void Volumes(Voice &v) {
        const Channel &c = g_player.channels[v.channel & 15];
        // (the pans' distances from the middle add up; then the far side is turned down, as the Sony library does)
        const int32_t loud = v.loudness * c.volume / 127, pan = std::clamp<int32_t>(v.pan + c.pan - 64, 0, 127);
        v.left = pan < 64 ? loud : loud * (127 - pan) / 63;
        v.right = pan < 64 ? loud * pan / 64 : loud;
    }

    void KeyOff(uint8_t channel, uint8_t key) {
        for (Voice &v : g_player.voices) {
            if (v.channel == channel && v.key == key && v.phase != kOff && v.phase != kRelease) {
                v.phase = kRelease;
            }
        }
    }

    void KeyOn(uint8_t channel, uint8_t key, uint8_t velocity) {
        KeyOff(channel, key);
        const Program &program = g_music.programs[g_player.channels[channel].program & 127];
        for (const Tone &tone : program.tones) {
            if (key < tone.low || key > tone.high) {
                continue;
            }
            // A free voice, else the quietest in release, else the oldest
            Voice *voice = nullptr;
            for (Voice &v : g_player.voices) {
                if (v.phase == kOff) {
                    voice = &v;
                    break;
                }
            }
            for (Voice &v : g_player.voices) {
                if (!voice && v.phase == kRelease) {
                    voice = &v;
                } else if (voice && voice->phase == kRelease && v.phase == kRelease && v.level < voice->level) {
                    voice = &v;
                }
            }
            if (!voice) {
                voice = &g_player.voices[0];
                for (Voice &v : g_player.voices) {
                    voice = v.age < voice->age ? &v : voice;
                }
            }
            Voice &v = *voice;
            memset(&v, 0, sizeof(v));
            v.phase = kAttack;
            v.channel = channel;
            v.key = key;
            v.adsr1 = tone.adsr1;
            v.adsr2 = tone.adsr2;
            v.address = v.repeat = tone.start;
            // (the centre key plays the sample at 0x1000, 44,100 a second; its fine tuning, in 128ths of a key,
            // raises that, as the Sony library's SsPitchFromNote has it)
            const double semitones = key - tone.center + tone.shift / 128.0;
            v.pitch = std::min<uint32_t>(static_cast<uint32_t>(std::lround(4096.0 * std::exp2(semitones / 12.0))), 0x4000);
            v.loudness = static_cast<int32_t>(int64_t{0x7FFF} * velocity * tone.volume * program.volume * g_music.volume /
                                              (int64_t{127} * 127 * 127 * 127));
            v.pan = std::clamp<int32_t>(tone.pan + program.pan - 64, 0, 127);
            v.age = ++g_player.ages;
            Volumes(v);
        }
    }

    void Silence() {
        for (Voice &v : g_player.voices) {
            if (v.phase != kOff) {
                v.phase = kRelease;
            }
        }
    }

    // --- The score

    struct Reader {
        uint32_t &at;
        bool ok = true;
        uint8_t Byte() {
            if (at >= g_music.score.size()) {
                ok = false;
                return 0;
            }
            return g_music.score[at++];
        }
        uint32_t Delta() {
            uint32_t value = 0;
            for (int n = 0; n < 4; n++) {
                const uint8_t b = Byte();
                value = value << 7 | (b & 0x7F);
                if (!(b & 0x80)) {
                    break;
                }
            }
            return value;
        }
    };

    void Start() {
        const uint8_t gameVolume = g_player.gameVolume, saturnVolume = g_player.saturnVolume;
        const int32_t heard = g_player.heard;
        const uint32_t ages = g_player.ages;
        Voice voices[24];
        memcpy(voices, g_player.voices, sizeof(voices));
        memset(&g_player, 0, sizeof(g_player)); // (padding too: a state's bytes are the same for the same play)
        memcpy(g_player.voices, voices, sizeof(voices)); // (what still sounds dies away)
        Silence();
        g_player.gameVolume = gameVolume;
        g_player.saturnVolume = saturnVolume;
        g_player.heard = heard;
        g_player.ages = ages;
        g_player.tempo = g_music.tempo;
        for (Channel &c : g_player.channels) {
            c = {0, 127, 64};
        }
        g_player.at = 15;
        Reader r{g_player.at};
        g_player.wait = r.Delta(); // (the first event's)
        g_player.playing = r.ok;
    }

    // One event; false: the score's end (or what this does not read)
    bool Event(Reader &r) {
        Player &p = g_player;
        if (p.at < g_music.score.size() && g_music.score[p.at] & 0x80) {
            p.status = r.Byte();
        }
        const uint8_t channel = p.status & 15;
        switch (p.status & 0xF0) {
        case 0x90: {
            const uint8_t key = r.Byte() & 127, velocity = r.Byte() & 127;
            if (velocity) {
                KeyOn(channel, key, velocity);
            } else {
                KeyOff(channel, key);
            }
            break;
        }
        case 0x80: {
            const uint8_t key = r.Byte() & 127;
            r.Byte();
            KeyOff(channel, key);
            break;
        }
        case 0xB0: {
            const uint8_t control = r.Byte(), value = r.Byte() & 127;
            if (control == 7 || control == 10) {
                (control == 7 ? p.channels[channel].volume : p.channels[channel].pan) = value;
                for (Voice &v : p.voices) {
                    if (v.phase != kOff && v.channel == channel) {
                        Volumes(v);
                    }
                }
            } else if (control == 99 && value == 20) {
                p.loopAt = p.at; // (this score's loop never ends: its count, controller 6 after it, is 127)
            } else if (control == 99 && value == 30 && p.loopAt) {
                p.at = p.loopAt;
            }
            break;
        }
        case 0xC0:
            p.channels[channel].program = r.Byte() & 127;
            break;
        case 0xA0:
        case 0xE0: // (pitch bends: this score has none)
            r.Byte();
            r.Byte();
            break;
        case 0xD0:
            r.Byte();
            break;
        case 0xF0:
            if (p.status == 0xFF) {
                const uint8_t meta = r.Byte();
                if (meta == 0x51) {
                    const uint32_t a = r.Byte(), b = r.Byte(), c = r.Byte();
                    p.tempo = std::max<uint32_t>(a << 16 | b << 8 | c, 1);
                    break;
                }
            }
            return false;
        default:
            return false;
        }
        return r.ok;
    }

    void Tick() {
        Player &p = g_player;
        Reader r{p.at};
        while (p.playing && p.wait == 0) {
            if (!Event(r)) {
                p.playing = false; // (its end)
                Silence();
                return;
            }
            p.wait = r.Delta();
        }
        p.wait--;
    }

    // --- A voice, as the SPU plays it

    bool Decode(Voice &v) {
        if (v.address + 16 > g_music.samples.size()) {
            return false;
        }
        const uint8_t *block = &g_music.samples[v.address];
        const int shift = (block[0] & 15) > 12 ? 9 : block[0] & 15;
        const int filter = std::min(block[0] >> 4 & 7, 4);
        v.flags = block[1];
        if (v.flags & 4) {
            v.repeat = v.address;
        }
        for (int k = 0; k < 28; k++) {
            const int nibble = block[2 + k / 2] >> (k & 1) * 4 & 15;
            int32_t s = static_cast<int16_t>(static_cast<uint16_t>(nibble << 12)) >> shift;
            s += (v.history[0] * kFilterNew[filter] + v.history[1] * kFilterOld[filter] + 32) >> 6;
            s = std::clamp<int32_t>(s, -32768, 32767);
            v.history[1] = v.history[0];
            v.history[0] = s;
            v.samples[3 + k] = static_cast<int16_t>(s);
        }
        v.decoded = true;
        return true;
    }

    // One step of the ADSR envelope (psx-spx, "Envelope Operation depending on Shift/Step/Mode/Direction")
    void Envelope(Voice &v) {
        bool exponential = true, decrease = true;
        int shift = 0, step = 0;
        switch (v.phase) {
        case kAttack:
            exponential = v.adsr1 >> 15 & 1;
            decrease = false;
            shift = v.adsr1 >> 10 & 31;
            step = v.adsr1 >> 8 & 3;
            break;
        case kDecay:
            shift = v.adsr1 >> 4 & 15;
            break;
        case kSustain:
            exponential = v.adsr2 >> 15 & 1;
            decrease = v.adsr2 >> 14 & 1;
            shift = v.adsr2 >> 8 & 31;
            step = v.adsr2 >> 6 & 3;
            break;
        case kRelease:
            exponential = v.adsr2 >> 5 & 1;
            shift = v.adsr2 & 31;
            break;
        default:
            return;
        }
        const bool never = v.phase == kRelease ? shift == 31 : (step | shift << 2) == 0x7F;
        if (!never) {
            int32_t adsrStep = decrease ? -8 + step : 7 - step;
            adsrStep *= 1 << std::max(0, 11 - shift);
            uint32_t increment = 0x8000u >> std::max(0, shift - 11);
            if (exponential && !decrease && v.level > 0x6000) {
                if (shift < 10) {
                    adsrStep /= 4;
                } else if (shift >= 11) {
                    increment /= 4;
                } else {
                    adsrStep /= 2;
                    increment /= 2;
                }
            } else if (exponential && decrease) {
                adsrStep = adsrStep * v.level >> 15; // (rounded down: a release always reaches 0)
            }
            v.envelopeCounter += std::max<uint32_t>(increment, 1);
            if (v.envelopeCounter & 0x8000) {
                v.envelopeCounter = 0;
                v.level = decrease ? std::max(v.level + adsrStep, 0) : std::clamp(v.level + adsrStep, -0x8000, 0x7FFF);
            }
        }
        if (v.phase == kAttack && v.level >= 0x7FFF) {
            v.phase = kDecay;
        } else if (v.phase == kDecay && v.level <= ((v.adsr1 & 15) + 1) * 0x800) {
            v.phase = kSustain;
        } else if (v.phase == kRelease && v.level <= 0) {
            v.phase = kOff;
        }
    }

    int32_t Sample(Voice &v) {
        if (!v.decoded && !Decode(v)) {
            v.phase = kOff;
            return 0;
        }
        const uint32_t i = v.counter >> 4 & 0xFF;
        const int16_t *s = &v.samples[v.counter >> 12]; // (the oldest of four, the newest at s[3])
        int32_t out = kGauss[0xFF - i] * s[0] >> 15;
        out += kGauss[0x1FF - i] * s[1] >> 15;
        out += kGauss[0x100 + i] * s[2] >> 15;
        out += kGauss[i] * s[3] >> 15;
        out = out * v.level >> 15;
        Envelope(v);
        v.counter += v.pitch;
        if (v.counter >> 12 >= 28) {
            v.counter -= 28 << 12;
            memmove(v.samples, v.samples + 28, 3 * sizeof(int16_t));
            v.decoded = false;
            if (v.flags & 1) {
                v.address = v.repeat;
                if (!(v.flags & 2)) {
                    v.phase = kOff; // (its end, not looped)
                    v.level = 0;
                }
            } else {
                v.address += 16;
            }
        }
        return out;
    }

    // Game::sound: one sample, added to the Saturn's
    void Sound(int32_t &left, int32_t &right) {
        Player &p = g_player;
        if (!g_music.loaded || (!p.playing && p.heard == 0)) {
            return;
        }
        if (p.playing && !p.paused) {
            // (a tick each tempo / resolution microseconds)
            p.clock += uint64_t{g_music.resolution} * 1000000;
            const uint64_t tick = uint64_t{p.tempo} * 44100;
            while (p.playing && p.clock >= tick) {
                p.clock -= tick;
                Tick();
            }
        }
        int32_t l = 0, r = 0;
        for (Voice &v : p.voices) {
            if (v.phase != kOff) {
                const int32_t s = Sample(v);
                l += s * v.left >> 15;
                r += s * v.right >> 15;
            }
        }
        // (toward the choice's loudness in about 10 ms, so a change does not click)
        const int32_t target = Heard() ? p.gameVolume * 0x10000 / 127 : 0;
        p.heard = target > p.heard ? std::min(target, p.heard + 150) : std::max(target, p.heard - 150);
        const int64_t gain = int64_t{p.heard} * kGain >> 16;
        left += static_cast<int32_t>(l * gain >> 16);
        right += static_cast<int32_t>(r * gain >> 16);
    }

    // --- The game's side

    // The Saturn's Tengu song is the one bank 1 has first in sound memory
    bool TenguSong(satrecomp::Guest &guest, uint32_t bank, uint32_t song) {
        if (bank != 1 || song != 0 || guest.Read16(kBankOneSongs) < 2) {
            return false;
        }
        const auto offset = [&](uint32_t at) { return uint32_t{guest.Read16(at)} << 16 | guest.Read16(at + 2); };
        const uint32_t from = offset(kBankOneSongs + 2), to = offset(kBankOneSongs + 6);
        if (to < from || to - from != kTenguSongSize) {
            return false;
        }
        uint8_t bytes[kTenguSongSize];
        for (uint32_t n = 0; n < kTenguSongSize; n++) {
            bytes[n] = guest.Read8(kBankOneSongs + from + n);
        }
        return satrecomp::LiftHash(bytes, sizeof(bytes)) == kTenguSongHash;
    }

    // A routine of the sound library's, run as the game called it: its first instruction (mov.l r14,@-r15) done
    // here, so that the call is not taken for the game's again. True: done (r0 0), not busy.
    bool Original(satrecomp::Guest &guest, uint32_t address) {
        guest.R(15) -= 4;
        guest.Write32(guest.R(15), guest.R(14));
        guest.Call(address + 2);
        return guest.R(0) == 0;
    }

    // Sequence 0's volume made what it is to be (r0-r7 kept); false: the sound library was busy
    bool SetSaturnVolume(satrecomp::Guest &guest) {
        const uint8_t volume = SaturnVolume();
        if (volume == g_player.saturnVolume) {
            return true;
        }
        uint32_t kept[8];
        for (unsigned n = 0; n < 8; n++) {
            kept[n] = guest.R(n);
        }
        guest.R(4) = 0;
        guest.R(5) = volume;
        guest.R(6) = 0;
        const bool done = Original(guest, kSetSeqVl);
        for (unsigned n = 0; n < 8; n++) {
            guest.R(n) = kept[n];
        }
        if (done) {
            g_player.saturnVolume = volume;
        }
        return done;
    }

    void Stop() {
        if (g_player.playing) {
            g_player.playing = false;
            Silence();
        }
    }

    // Each of the five: the game's own routine, and then, for sequence 0 and if it was done, the same for the
    // PlayStation's tune
    bool StartSeq(satrecomp::Guest &guest) {
        if (guest.R(4) != 0) {
            return false;
        }
        const bool tengu = TenguSong(guest, guest.R(5) & 0xFF, guest.R(6) & 0xFF) && Loaded();
        if (Original(guest, kStartSeq)) {
            if (tengu) {
                Start();
            } else {
                Stop();
            }
            SetSaturnVolume(guest);
        }
        guest.Return();
        return true;
    }

    bool SetSeqVl(satrecomp::Guest &guest) {
        if (guest.R(4) != 0) {
            return false;
        }
        const uint8_t asked = guest.R(5) & 0x7F, given = Heard() ? 0 : asked;
        guest.R(5) = given;
        if (Original(guest, kSetSeqVl)) {
            g_player.gameVolume = asked;
            g_player.saturnVolume = given;
        }
        guest.Return();
        return true;
    }

    bool StopSeq(satrecomp::Guest &guest) {
        if (guest.R(4) != 0) {
            return false;
        }
        if (Original(guest, kStopSeq)) {
            Stop();
        }
        guest.Return();
        return true;
    }

    bool PauseSeq(satrecomp::Guest &guest) {
        if (guest.R(4) != 0) {
            return false;
        }
        if (Original(guest, kPauseSeq) && g_player.playing) {
            g_player.paused = true;
            Silence();
        }
        guest.Return();
        return true;
    }

    bool ContSeq(satrecomp::Guest &guest) {
        if (guest.R(4) != 0) {
            return false;
        }
        if (Original(guest, kContSeq)) {
            g_player.paused = false;
        }
        guest.Return();
        return true;
    }

    bool SoundQueue(satrecomp::Guest &guest) {
        SetSaturnVolume(guest);
        return false;
    }

    void AfterFrame() {
        if (g_frameBefore) {
            g_frameBefore();
        }
        g_choice = satrecomp::FeatureValue(kTenguMusic);
    }

    void State(satrecomp::Archive &ar) {
        if (g_stateBefore) {
            g_stateBefore(ar);
        }
        ar.Mark(0x54454E47); // "TENG"
        ar.Pod(g_player);
        if (!ar.Saving() && g_player.playing) {
            Loaded(); // (a state from another session, the tune under way)
        }
    }
} // namespace

void RegisterTenguMusic() {
    using namespace satrecomp;
    static const Lift lifts[] = {
        {"StartSeq", kStartSeq, kStartSeqSize, kStartSeqHash, StartSeq},
        {"StopSeq", kStopSeq, kStopSeqSize, kStopSeqHash, StopSeq},
        {"PauseSeq", kPauseSeq, kPauseSeqSize, kPauseSeqHash, PauseSeq},
        {"ContSeq", kContSeq, kContSeqSize, kContSeqHash, ContSeq},
        {"SetSeqVl", kSetSeqVl, kSetSeqVlSize, kSetSeqVlHash, SetSeqVl},
        {"SoundQueue", kSoundQueue, kSoundQueueSize, kSoundQueueHash, SoundQueue},
    };
    RegisterLifts(lifts, std::size(lifts));
    g_player.gameVolume = g_player.saturnVolume = 127;
    Game &game = TheGame();
    game.sound = Sound;
    g_frameBefore = game.frame;
    game.frame = AfterFrame;
    g_stateBefore = game.state;
    game.state = State;
    game.features.push_back(
        {kTenguMusic, "Sound", "Tengu Man's stage music",
         "PlayStation: with a PlayStation disc of the game, Tengu Man's stage has the PlayStation's tune, which is not the "
         "Saturn's. Choose your discs on the Options page of the Windows launcher, or name them in the environment variable "
         "MM8_DISCS or in a file discs.txt beside settings.ini (without one the Saturn's tune is heard). Saturn: the "
         "Saturn's own tune. A change is heard at once, and the tune chosen goes on where it is.",
         0,
         {"PlayStation", "Saturn"}});
}

} // namespace mm8
