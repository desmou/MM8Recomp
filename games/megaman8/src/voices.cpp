// SPDX-License-Identifier: GPL-3.0-only
// Japanese voices: the spoken lines from the player's Japanese disc of the game, in place of the English ones: the
// Saturn's (Rockman 8, T-1214G) or the PlayStation's (Rockman 8: Metal Heroes, SLPS-00630). The text stays the
// Saturn disc's.
//
// The Japanese Saturn disc has the same banks of samples as the English one, voice for voice and layer for layer
// (only the samples of the lines, and the pitch the layers play them at, differ), and its lines fit below the
// music as they are. So each bank of a file of the English disc that the Japanese one has differently takes the
// Japanese bank up to the music, the music staying the English disc's: that is all of the lines, those of the
// shared bank (COMMON.PAC) too. The PlayStation's lines are fewer; they are found as follows.
//
// The Saturn keeps a scene's music and its spoken lines together, as one bank of samples for the sound chip: the
// second entry of a .PAC file of 0x28500 bytes or so (ST00A.PAC, BS01B.PAC, ...), loaded at the top of sound RAM.
// The PlayStation does the same (SOUND/PBGMxx.PAC), and its English and Japanese discs differ in those banks in the
// voices alone; the music, and the sequences that start each line, are the same. Which English sample of which
// Saturn bank is which clip of which PlayStation file was found by comparing them (tools/voices.py, which wrote
// voices_table.h).
//
// A bank is the sound chip's samples from its start (the instruments, then the samples their layers play), and
// from 0x26000 the scene's music: a count of songs, their offsets from there, and the songs.
//
// So when the CD drive reads a file with voices (the toolkit hands each data sector to SetDiscSectorFilter), the
// bank is rebuilt from the Saturn's own: every sample stays, but each voice is the Japanese clip, decoded from the
// PlayStation's ADPCM, brought to the rate the Saturn kept the English line at, and as loud. The samples are laid
// out again from the first (the Japanese lines are often longer: up to twice) up to the music, which is left as it
// is, and a line that does not fit there goes after the music's last byte; the layers that play them are pointed
// at their new places. The bank keeps its size, so the file does, and the game loads it as it always has, by its
// own file loading. A bank that is not the one the table was made from (another release of the game), or
// a clip the Japanese disc does not have as the table says, is left English.
//
// The disc is named by the environment variable MM8_VOICE_DISC, or by the first line of a file voice_disc.txt
// beside settings.ini or in the folder the game is started from: its .cue, the .bin of its first track, its .mds
// or .mdf, an .iso, or the folder they are in. Naming one is what turns this on ("Japanese voices" in the menu turns it off again, from the
// next scene).
//
// (A check for developers: MM8_VOICES_CHECK=1 rebuilds every bank at the drive's first read, and says how each went.)
#include "game.h"
#include "lift.h"
#include "parts.h"
#include "psx_movie.h"
#include "voices_table.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace mm8 {

namespace {

    // 0, as every choice is at first: the Japanese voices, if there is a disc; 1: the English ones
    constexpr char kFeature[] = "japanese_voices";

    constexpr uint32_t kToneBank = 0x203;            // the Saturn PAC's entry with the samples (big-endian)
    constexpr uint32_t kSharedBank = 0x202;          // COMMON.PAC's, with the sounds of every stage (no music)
    constexpr uint32_t kVabHeader = 4, kVabBody = 0x201; // the PlayStation's (little-endian)
    constexpr uint32_t kFirstFrame = 150;            // the frame address of the data track's first sector
    constexpr uint32_t kMusic = 0x26000;             // where a bank's music is
    constexpr uint32_t kAfterMusic = 64;             // what is kept clear after the music's last byte

    PsxDisc g_disc;
    bool g_looked = false;
    bool g_saturn = false; // the Japanese disc is the Saturn's

    // Where the files with voices are on the Saturn disc, by frame address
    struct Place {
        uint32_t first = 0, size = 0;
        std::string name;
        const voices::Bank *bank = nullptr; // (the PlayStation's lines)
    };
    std::vector<Place> g_places;
    bool g_placed = false;
    // The files rebuilt, by place (an empty one: it could not be, or need not, and the disc's is read)
    std::map<size_t, std::vector<uint8_t>> g_built;

    uint32_t Be16(const uint8_t *p) {
        return static_cast<uint32_t>(p[0] << 8 | p[1]);
    }
    uint32_t Be32(const uint8_t *p) {
        return static_cast<uint32_t>(p[0]) << 24 | static_cast<uint32_t>(p[1]) << 16 | static_cast<uint32_t>(p[2]) << 8 | p[3];
    }
    uint32_t Le16(const uint8_t *p) {
        return static_cast<uint32_t>(p[0] | p[1] << 8);
    }
    uint32_t Le32(const uint8_t *p) {
        return p[0] | static_cast<uint32_t>(p[1]) << 8 | static_cast<uint32_t>(p[2]) << 16 | static_cast<uint32_t>(p[3]) << 24;
    }
    void PutBe16(uint8_t *p, uint32_t v) {
        p[0] = static_cast<uint8_t>(v >> 8);
        p[1] = static_cast<uint8_t>(v);
    }

    // A PAC file's entry: where it is in the file and how long. A count, a total, then (type, size) pairs; the
    // entries from 0x800, each on a 0x800 boundary.
    bool Entry(const std::vector<uint8_t> &file, bool big, uint32_t type, size_t &at, size_t &size) {
        if (file.size() < 0x800) {
            return false;
        }
        const auto word = [&](size_t offset) { return big ? Be32(&file[offset]) : Le32(&file[offset]); };
        const uint32_t count = word(0);
        size_t offset = 0x800;
        for (uint32_t k = 0; k < count && 16 + 8 * k <= 0x800; k++) {
            const uint32_t kind = word(8 + 8 * k), length = word(12 + 8 * k);
            if (kind == type) {
                at = offset;
                size = length;
                return offset + length <= file.size();
            }
            offset += (length + 0x7FF) & ~size_t{0x7FF};
        }
        return false;
    }

    // The player's Japanese disc, looked for once
    PsxDisc *Disc() {
        if (!g_looked) {
            g_looked = true;
            std::string named, from;
            const std::filesystem::path path = NamedDisc("MM8_VOICE_DISC", "voice_disc.txt", named, from);
            if (!named.empty()) {
                std::vector<uint8_t> system;
                if (g_disc.Open(path, "SEGA SEGASATURN")) {
                    // The Saturn's: its product number, in the header of its first sector
                    g_saturn = true;
                    if (!g_disc.ReadSector(0, system) || memcmp(&system[0x20], "T-1214G ", 8) != 0) {
                        fprintf(stderr, "Voices: '%s' is not Rockman 8 for the Saturn (T-1214G); the English voices are heard\n",
                                g_disc.Path().c_str());
                        g_disc = PsxDisc();
                    }
                } else if (!g_disc.Open(path)) {
                    fprintf(stderr, "Voices: '%s' (%s) is not a Saturn or PlayStation disc image this can read; the English voices are heard\n",
                            named.c_str(), from.c_str());
                } else if (!g_disc.ReadFile("SYSTEM.CNF", system) ||
                           std::string(system.begin(), system.end()).find("SLPS_006.30") == std::string::npos) {
                    fprintf(stderr, "Voices: '%s' is not Rockman 8: Metal Heroes for the PlayStation (SLPS-00630); the English voices are heard\n",
                            g_disc.Path().c_str());
                    g_disc = PsxDisc();
                }
                if (g_disc.IsOpen()) {
                    fprintf(stderr, "Voices: Japanese voices from %s (the %s's)\n", g_disc.Path().c_str(),
                            g_saturn ? "Saturn" : "PlayStation");
                }
            }
        }
        return g_disc.IsOpen() ? &g_disc : nullptr;
    }

    // The files' places, from the disc's root directory (ISO 9660), read through the drive's own reader
    void FindPlaces() {
        g_placed = true;
        uint8_t sector[2048];
        if (!satrecomp::ReadDiscSector(kFirstFrame + 16, sector) || memcmp(sector + 1, "CD001", 5) != 0) {
            return;
        }
        const uint32_t root = Le32(sector + 156 + 2), rootSize = Le32(sector + 156 + 10);
        for (uint32_t s = 0; s < (rootSize + 2047) / 2048 && s < 64; s++) {
            if (!satrecomp::ReadDiscSector(kFirstFrame + root + s, sector)) {
                return;
            }
            for (uint32_t at = 0; at + 34 <= 2048 && sector[at] != 0; at += sector[at]) {
                const uint32_t length = sector[at + 32];
                if (at + 33 + length > 2048) {
                    break;
                }
                std::string name(reinterpret_cast<const char *>(sector + at + 33), length);
                name = name.substr(0, name.find(';'));
                const uint32_t first = kFirstFrame + Le32(sector + at + 2), size = Le32(sector + at + 10);
                if (g_saturn) {
                    if (name.size() > 4 && name.compare(name.size() - 4, 4, ".PAC") == 0) {
                        g_places.push_back({first, size, name, nullptr});
                    }
                    continue;
                }
                for (const voices::Bank &bank : voices::kBanks) {
                    if (name == std::string(bank.name) + ".PAC") {
                        g_places.push_back({first, size, name, &bank});
                    }
                }
            }
        }
    }

    // A PlayStation clip, decoded: 16-byte blocks of a shift and filter, flags, and 28 four-bit samples
    std::vector<float> Decode(const uint8_t *data, size_t size) {
        static const int kFilters[5][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}, {122, -60}};
        std::vector<float> out;
        out.reserve(size / 16 * 28);
        int s1 = 0, s2 = 0;
        for (size_t k = 0; k + 16 <= size; k += 16) {
            const int shift = data[k] & 15, filter = std::min(data[k] >> 4, 4);
            for (size_t b = 2; b < 16; b++) {
                for (const int nibble : {data[k + b] & 15, data[k + b] >> 4}) {
                    int v = ((nibble > 7 ? nibble - 16 : nibble) * 4096) >> shift;
                    v += (s1 * kFilters[filter][0] + s2 * kFilters[filter][1] + 32) >> 6;
                    v = std::clamp(v, -32768, 32767);
                    s2 = s1;
                    s1 = v;
                    out.push_back(static_cast<float>(v) / 32768.0f);
                }
            }
        }
        return out;
    }

    // `x` brought to `count` samples, as 8-bit ones `gain` times as loud: going down in rate, each sample the
    // average of those it stands for (so nothing folds back into the hearing); going up, in between
    std::vector<uint8_t> Resample(const std::vector<float> &x, size_t count, float gain) {
        std::vector<uint8_t> out(count);
        const double step = static_cast<double>(x.size()) / static_cast<double>(count);
        for (size_t i = 0; i < count; i++) {
            double v;
            if (step > 1.0) {
                const size_t from = static_cast<size_t>(i * step), to = std::min(x.size(), static_cast<size_t>((i + 1) * step) + 1);
                double sum = 0;
                for (size_t j = from; j < to; j++) {
                    sum += x[j];
                }
                v = to > from ? sum / static_cast<double>(to - from) : 0.0;
            } else {
                const double at = i * step;
                const size_t j = std::min(static_cast<size_t>(at), x.size() - 1), k = std::min(j + 1, x.size() - 1);
                v = x[j] + (x[k] - x[j]) * (at - static_cast<double>(j));
            }
            const long sample = std::lround(v * gain);
            out[i] = static_cast<uint8_t>(static_cast<int8_t>(std::clamp(sample, -128L, 127L)));
        }
        return out;
    }

    // A clip of the Japanese disc, decoded: `pack` its SOUND/PBGMxx.PAC (read once per bank), `clip` its number
    bool JapaneseClip(PsxDisc &disc, std::map<int, std::vector<uint8_t>> &packs, int pack, int clip, uint32_t samples,
                      std::vector<float> &out) {
        std::vector<uint8_t> &file = packs[pack];
        if (file.empty()) {
            char name[32];
            snprintf(name, sizeof name, "SOUND/PBGM%02X.PAC", pack);
            if (!disc.ReadFile(name, file)) {
                return false;
            }
        }
        size_t head = 0, headSize = 0, body = 0, bodySize = 0;
        if (!Entry(file, false, kVabHeader, head, headSize) || !Entry(file, false, kVabBody, body, bodySize) || headSize < 0x20) {
            return false;
        }
        const uint32_t programs = Le16(&file[head + 0x12]), clips = Le16(&file[head + 0x16]);
        const size_t sizes = head + 32 + 128 * 16 + static_cast<size_t>(programs) * 16 * 32;
        if (clip >= static_cast<int>(clips) || sizes + 2 * (clips + 1) > head + headSize) {
            return false;
        }
        size_t at = body;
        for (int i = 1; i <= clip; i++) {
            at += static_cast<size_t>(Le16(&file[sizes + 2 * i])) << 3;
        }
        const size_t size = static_cast<size_t>(Le16(&file[sizes + 2 * (clip + 1)])) << 3;
        if (at + size > body + bodySize || size / 16 * 28 != samples) {
            return false; // (not the clip the table was made with)
        }
        out = Decode(&file[at], size);
        return true;
    }

    // A file with its bank's voices Japanese; false: left as it is
    bool Rebuild(const voices::Bank &table, PsxDisc &disc, std::vector<uint8_t> &file) {
        if (!satrecomp::ReadDiscFile(std::string(table.name) + ".PAC", file)) {
            return false;
        }
        size_t base = 0, size = 0;
        if (!Entry(file, true, kToneBank, base, size) || size != table.size ||
            satrecomp::LiftHash(&file[base], size) != table.hash) {
            fprintf(stderr, "Voices: %s.PAC is not the one the voices were matched in; its voices stay English\n", table.name);
            return false;
        }
        const uint8_t *bank = &file[base];
        // The bank: u16 offsets (four tables, then one per voice); a voice: 4 bytes (byte 2: its layers less one),
        // then 0x20 bytes a layer, which has the sound chip's slot registers from +2: SA (with its top four bits
        // in the first word, beside PCM8B), LSA, LEA
        std::vector<uint32_t> offsets;
        for (uint32_t i = 0; offsets.empty() || i < offsets[0]; i += 2) {
            if (i + 2 > size || offsets.size() > 512) {
                return false;
            }
            offsets.push_back(Be16(bank + i));
        }
        struct Layer {
            uint32_t at, start;
        };
        std::vector<Layer> layers;
        std::map<uint32_t, uint32_t> ends; // sample start: its end, in bytes
        for (size_t v = 4; v < offsets.size(); v++) {
            const uint32_t voice = offsets[v];
            if (voice + 4 > size) {
                return false;
            }
            for (uint32_t l = 0; l <= bank[voice + 2]; l++) {
                const uint32_t at = voice + 4 + 0x20 * l;
                if (at + 0x20 > size) {
                    return false;
                }
                const uint32_t r0 = Be16(bank + at + 2), start = (r0 & 0xF) << 16 | Be16(bank + at + 4);
                const uint32_t bytes = Be16(bank + at + 8) * ((r0 & 0x10) ? 1 : 2);
                layers.push_back({at, start});
                ends[start] = std::max(ends[start], start + bytes);
            }
        }
        if (ends.empty()) {
            return false;
        }
        // The samples as blocks of what overlaps, in order
        struct Block {
            uint32_t from, to, starts;
        };
        std::vector<Block> blocks;
        for (const auto &[start, end] : ends) {
            if (!blocks.empty() && start < blocks.back().to) {
                blocks.back().to = std::max(blocks.back().to, end);
                blocks.back().starts++;
            } else {
                blocks.push_back({start, end, 1});
            }
        }
        // The music: a count of songs, then their offsets, the first just after the table
        const uint32_t songs = kMusic + 6 <= size ? Be16(bank + kMusic) : 0;
        if (blocks.back().to > kMusic || songs == 0 || songs > 64 || Be32(bank + kMusic + 2) != 2 + 4 * songs) {
            fprintf(stderr, "Voices: %s.PAC: its bank is not laid out as expected; its voices stay English\n", table.name);
            return false;
        }
        uint32_t musicEnd = size;
        while (musicEnd > kMusic && bank[musicEnd - 1] == 0) {
            musicEnd--;
        }
        uint32_t spare = (musicEnd + kAfterMusic + 1) & ~1u; // where lines may go after the music
        // The Japanese lines
        std::map<uint32_t, std::vector<uint8_t>> lines; // by the English sample's start
        std::map<int, std::vector<uint8_t>> packs;
        for (uint32_t i = table.first; i < table.first + table.count; i++) {
            const voices::Voice &voice = voices::kVoices[i];
            std::vector<float> clip;
            if (!ends.count(voice.start) || ends[voice.start] != voice.start + voice.end ||
                !JapaneseClip(disc, packs, voice.pack, voice.clip, voice.japanese, clip) || clip.empty()) {
                fprintf(stderr, "Voices: %s.PAC: a clip of the Japanese disc is not as expected (SOUND/PBGM%02X.PAC, %d); that line stays English\n",
                        table.name, voice.pack, voice.clip);
                continue;
            }
            const size_t count = std::min<size_t>(0xFFFE, std::max<size_t>(1, std::lround(static_cast<double>(voice.japanese) *
                                                                                        voice.end / voice.english)));
            lines[voice.start] = Resample(clip, count, voice.gain);
        }
        if (lines.empty()) {
            return false;
        }
        // Laid out again from where the first sample was, up to the music: a line where its English sample was
        // alone, the rest as they were (each block with two bytes more of what followed it, and on an even
        // address). Lines that would not leave room go after the music, the longest first.
        const auto bytes = [&](const Block &block) {
            return (block.starts == 1 && lines.count(block.from) ? lines[block.from].size() + 1 : std::min<size_t>(block.to + 2, kMusic) - block.from) + 1;
        };
        size_t need = blocks.front().from;
        for (const Block &block : blocks) {
            need += bytes(block);
        }
        std::vector<const Block *> longest;
        for (const Block &block : blocks) {
            if (block.starts == 1 && lines.count(block.from)) {
                longest.push_back(&block);
            }
        }
        std::sort(longest.begin(), longest.end(), [&](const Block *a, const Block *b) { return bytes(*a) > bytes(*b); });
        std::map<uint32_t, uint32_t> moved; // a block's old start: its new one
        std::vector<uint8_t> out(bank, bank + size);
        for (const Block *block : longest) {
            if (need <= kMusic) {
                break;
            }
            if (spare + bytes(*block) <= size) {
                const std::vector<uint8_t> &line = lines[block->from];
                std::copy(line.begin(), line.end(), out.begin() + spare);
                moved[block->from] = spare;
                spare = static_cast<uint32_t>((spare + line.size() + 2) & ~size_t{1});
                need -= bytes(*block);
            }
        }
        // Still too long (one bank: the scene after the opening stage's boss): the lines below the music lose a
        // little of their ends, each its share and at most a sixteenth, faded out over the last 64 samples
        bool trimmed = false;
        if (need > kMusic) {
            trimmed = true;
            size_t total = 0;
            for (auto &[start, line] : lines) {
                total += moved.count(start) ? 0 : line.size();
            }
            const size_t over = need - kMusic + 2 * lines.size();
            for (auto &[start, line] : lines) {
                if (moved.count(start) || total == 0) {
                    continue;
                }
                const size_t cut = std::min(line.size() / 16, (over * line.size() + total - 1) / total);
                line.resize(line.size() - cut);
                need -= cut;
                for (size_t i = 0, n = std::min<size_t>(64, line.size()); i < n; i++) {
                    int8_t &sample = reinterpret_cast<int8_t &>(line[line.size() - 1 - i]);
                    sample = static_cast<int8_t>(sample * static_cast<int>(i) / static_cast<int>(n));
                }
            }
        }
        if (need > kMusic) {
            fprintf(stderr, "Voices: %s.PAC: the Japanese lines do not fit its bank; its voices stay English\n", table.name);
            return false;
        }
        std::fill(out.begin() + blocks.front().from, out.begin() + kMusic, 0);
        size_t at = blocks.front().from;
        for (const Block &block : blocks) {
            if (moved.count(block.from)) {
                continue; // (after the music)
            }
            at = (at + 1) & ~size_t{1};
            moved[block.from] = static_cast<uint32_t>(at);
            if (block.starts == 1 && lines.count(block.from)) {
                const std::vector<uint8_t> &line = lines[block.from];
                if (at + line.size() + 1 > kMusic) {
                    break;
                }
                std::copy(line.begin(), line.end(), out.begin() + static_cast<std::ptrdiff_t>(at));
                at += line.size() + 1;
            } else {
                const size_t length = std::min<size_t>(block.to + 2, kMusic) - block.from;
                if (at + length > kMusic) {
                    at = kMusic + 1;
                    break;
                }
                std::copy(bank + block.from, bank + block.from + length, out.begin() + static_cast<std::ptrdiff_t>(at));
                at += length;
            }
        }
        if (at > kMusic || moved.size() != blocks.size()) {
            fprintf(stderr, "Voices: %s.PAC: the Japanese lines do not fit its bank; its voices stay English\n", table.name);
            return false;
        }
        for (const Layer &layer : layers) {
            auto block = std::prev(moved.upper_bound(layer.start));
            const uint32_t start = block->second + (layer.start - block->first);
            uint8_t *at = &out[layer.at];
            PutBe16(at + 2, (Be16(at + 2) & ~0xFu) | start >> 16);
            PutBe16(at + 4, start & 0xFFFF);
            if (auto line = lines.find(layer.start); line != lines.end()) {
                const auto blockOf = std::prev(std::upper_bound(blocks.begin(), blocks.end(), layer.start,
                                                                [](uint32_t s, const Block &b) { return s < b.from; }));
                if (blockOf->starts == 1) {
                    PutBe16(at + 8, static_cast<uint32_t>(line->second.size()));
                }
            }
        }
        std::copy(out.begin(), out.end(), file.begin() + static_cast<std::ptrdiff_t>(base));
        if (getenv("MM8_VOICES_CHECK")) {
            size_t after = 0;
            for (const auto &[start, line] : lines) {
                after += moved[start] >= kMusic;
            }
            fprintf(stderr, "Voices: %s.PAC: %zu of %u lines Japanese, %zu after the music, samples up to 0x%zX%s\n", table.name,
                    lines.size(), table.count, after, at, trimmed ? ", the lines' ends shortened" : "");
        }
        return true;
    }

    // A bank's voices (u16 offsets: four tables, then one per voice; a voice: 4 bytes, byte 2 its layers less one,
    // then 0x20 bytes a layer) and where the samples its layers play end; false: not a bank as expected
    bool Voices(const uint8_t *bank, size_t size, std::vector<uint32_t> &offsets, size_t &layers, size_t &end) {
        offsets.clear();
        layers = end = 0;
        for (uint32_t i = 0; offsets.empty() || i < offsets[0]; i += 2) {
            if (i + 2 > size || offsets.size() > 512) {
                return false;
            }
            offsets.push_back(Be16(bank + i));
        }
        for (size_t v = 4; v < offsets.size(); v++) {
            if (offsets[v] + 4 > size) {
                return false;
            }
            for (uint32_t l = 0; l <= bank[offsets[v] + 2]; l++, layers++) {
                const uint32_t at = offsets[v] + 4 + 0x20 * l;
                if (at + 0x20 > size) {
                    return false;
                }
                const uint32_t r0 = Be16(bank + at + 2), start = (r0 & 0xF) << 16 | Be16(bank + at + 4);
                end = std::max<size_t>(end, start + Be16(bank + at + 8) * ((r0 & 0x10) ? 1 : 2));
            }
        }
        return offsets.size() > 4;
    }

    // A file with the Japanese Saturn disc's banks, up to the music; false: none of its banks differs, or none could
    // be taken
    bool TakeSaturnBanks(const std::string &name, PsxDisc &disc, std::vector<uint8_t> &file) {
        std::vector<uint8_t> japanese;
        if (!satrecomp::ReadDiscFile(name, file) || !disc.ReadFile(name, japanese)) {
            return false;
        }
        bool taken = false;
        for (const uint32_t type : {kSharedBank, kToneBank}) {
            size_t at = 0, size = 0, from = 0, length = 0;
            if (!Entry(file, true, type, at, size) || !Entry(japanese, true, type, from, length) ||
                (size == length && memcmp(&file[at], &japanese[from], size) == 0)) {
                continue;
            }
            // The same voices and layers; the Japanese samples end below the English bank's music (if it has
            // music: a count of songs and their offsets at 0x26000), or within its size
            std::vector<uint32_t> english, ours;
            size_t layers = 0, theirs = 0, end = 0, theirEnd = 0;
            if (!Voices(&file[at], size, english, layers, end) || !Voices(&japanese[from], length, ours, theirs, theirEnd) ||
                english != ours || layers != theirs) {
                fprintf(stderr, "Voices: %s: its bank is not the Japanese disc's voice for voice; its voices stay English\n", name.c_str());
                continue;
            }
            const uint32_t songs = size >= kMusic + 6 ? Be16(&file[at + kMusic]) : 0;
            const bool music = songs > 0 && songs <= 64 && Be32(&file[at + kMusic + 2]) == 2 + 4 * songs && end <= kMusic;
            const size_t limit = music ? kMusic : size;
            if (theirEnd > limit || (!music && length > size)) {
                fprintf(stderr, "Voices: %s: the Japanese bank does not fit the English one's place; its voices stay English\n", name.c_str());
                continue;
            }
            std::fill(file.begin() + static_cast<std::ptrdiff_t>(at), file.begin() + static_cast<std::ptrdiff_t>(at + limit), 0);
            std::copy(&japanese[from], &japanese[from] + std::min(length, limit), file.begin() + static_cast<std::ptrdiff_t>(at));
            taken = true;
            if (getenv("MM8_VOICES_CHECK")) {
                fprintf(stderr, "Voices: %s: the Japanese bank, samples up to 0x%zX%s\n", name.c_str(), theirEnd,
                        music ? ", with the English music" : "");
            }
        }
        return taken;
    }

    // The CD drive reads a sector: one of a file with voices is given from the rebuilt file
    void Filter(uint32_t frameAddress, uint8_t *data) {
        if (satrecomp::FeatureValue(kFeature) != 0) {
            return;
        }
        PsxDisc *disc = Disc();
        if (!disc) {
            return;
        }
        if (!g_placed) {
            FindPlaces();
            if (getenv("MM8_VOICES_CHECK")) {
                size_t taken = 0;
                for (const Place &place : g_places) {
                    std::vector<uint8_t> file;
                    if (g_saturn ? TakeSaturnBanks(place.name, *disc, file) : Rebuild(*place.bank, *disc, file)) {
                        taken++;
                    } else if (!g_saturn) {
                        fprintf(stderr, "Voices: %s.PAC: left English\n", place.bank->name);
                    }
                }
                fprintf(stderr, "Voices: %zu files with Japanese voices, of %zu looked at\n", taken, g_places.size());
            }
        }
        for (size_t p = 0; p < g_places.size(); p++) {
            const Place &place = g_places[p];
            if (frameAddress < place.first || frameAddress >= place.first + (place.size + 2047) / 2048) {
                continue;
            }
            auto built = g_built.find(p);
            if (built == g_built.end()) {
                std::vector<uint8_t> file;
                if (!(g_saturn ? TakeSaturnBanks(place.name, *disc, file) : Rebuild(*place.bank, *disc, file)) ||
                    file.size() != place.size) {
                    file.clear();
                }
                built = g_built.emplace(p, std::move(file)).first;
            }
            const size_t from = static_cast<size_t>(frameAddress - place.first) * 2048;
            if (from < built->second.size()) {
                memcpy(data, &built->second[from], std::min<size_t>(2048, built->second.size() - from));
            }
            return;
        }
    }

} // namespace

void RegisterVoices() {
    satrecomp::SetDiscSectorFilter(Filter);
    satrecomp::TheGame().features.push_back(
        {kFeature, "Sound", "Japanese voices",
         "On: with a Japanese disc of the game, the spoken lines are its Japanese ones; the text stays English. The "
         "Japanese Saturn disc (Rockman 8, T-1214G) gives all of them; the Japanese PlayStation disc (Rockman 8: Metal "
         "Heroes, SLPS-00630) the scenes' lines. Choose your own disc image on the Options page of the Windows "
         "launcher, or name it in the environment variable MM8_VOICE_DISC or in a file voice_disc.txt beside settings.ini "
         "(without one the English voices are heard). Off: the English voices. A change is heard from the next scene. The "
         "movies keep their English voices.",
         0,
         {"On", "Off"}});
}

} // namespace mm8
