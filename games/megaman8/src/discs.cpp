// SPDX-License-Identifier: GPL-3.0-only
// The player's other discs of the game, beside the Saturn disc (USA) it runs from. Each is told by what it is:
//
//   Mega Man 8 for the PlayStation (USA, SLUS-00453): its movies' pictures (movies.cpp)
//   Rockman 8: Metal Heroes for the PlayStation (Japan, SLPS-00630): its movies' pictures, with the Japanese cut of
//     the opening; their Japanese sound (movie_sound.cpp); the scenes' Japanese lines (voices.cpp)
//   Rockman 8 for the Saturn (Japan, T-1214G): all of the Japanese lines, and the Japanese cuts of the movies
//
// Two choices say what is made of them, "PlayStation movies" and "Japanese voices" (parts.h); a choice no disc
// named can give does nothing.
//
// They are named by the environment variable MM8_DISCS (paths, one to a line or between | signs), or by the lines
// of a file discs.txt beside settings.ini or in the folder the game is started from: each a disc image's .cue, the
// .bin of its first track, its .mds or .mdf, an .iso, or the folder they are in. (So are those of earlier versions:
// MM8_PSX_DISC or psx_disc.txt, MM8_VOICE_DISC or voice_disc.txt, a disc each.) It does not matter which disc is
// named where, or in what order.
#include "game.h"
#include "parts.h"
#include "psx_movie.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace mm8 {

namespace {

    constexpr const char *kNames[] = {"Mega Man 8 for the PlayStation (USA)", "Rockman 8: Metal Heroes for the PlayStation (Japan)",
                                      "Rockman 8 for the Saturn (Japan)"};
    PsxDisc g_discs[3];
    bool g_looked = false;

    std::string Trimmed(std::string text) {
        const char *blank = " \t\r\n\"";
        const size_t from = text.find_first_not_of(blank), to = text.find_last_not_of(blank);
        return from == std::string::npos ? std::string() : text.substr(from, to - from + 1);
    }

    // The lines of `text` that say something: split at line ends and at `|`, less comments
    std::vector<std::string> Lines(const std::string &text) {
        std::vector<std::string> lines;
        for (size_t at = 0; at <= text.size();) {
            const size_t end = std::min(text.find_first_of("\n|", at), text.size());
            const std::string line = Trimmed(text.substr(at, end - at));
            if (!line.empty() && line[0] != '#' && line[0] != ';') {
                lines.push_back(line);
            }
            at = end + 1;
        }
        return lines;
    }

    // A text file, as UTF-8. (Windows writes such a file as UTF-16, or as UTF-8 after a mark, as often as plainly:
    // PowerShell's > does the first.)
    std::string Text(const std::string &path) {
        std::ifstream file(std::filesystem::path(std::u8string(path.begin(), path.end())), std::ios::binary);
        std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        const auto byte = [&](size_t at) { return static_cast<uint32_t>(static_cast<uint8_t>(text[at])); };
        if (text.size() >= 2 && byte(0) == 0xFF && byte(1) == 0xFE) {
            std::string plain;
            for (size_t at = 2; at + 1 < text.size(); at += 2) {
                uint32_t c = byte(at) | byte(at + 1) << 8;
                if (c >= 0xD800 && c < 0xDC00 && at + 3 < text.size()) { // (the first of a pair)
                    c = 0x10000 + ((c - 0xD800) << 10) + ((byte(at + 2) | byte(at + 3) << 8) & 0x3FF);
                    at += 2;
                }
                if (c < 0x80) {
                    plain += static_cast<char>(c);
                } else {
                    const int more = c < 0x800 ? 1 : c < 0x10000 ? 2 : 3;
                    plain += static_cast<char>(((0xF0 << (3 - more)) & 0xFF) | c >> (6 * more));
                    for (int i = more - 1; i >= 0; i--) {
                        plain += static_cast<char>(0x80 | (c >> (6 * i) & 0x3F));
                    }
                }
            }
            return plain;
        }
        if (text.size() >= 3 && byte(0) == 0xEF && byte(1) == 0xBB && byte(2) == 0xBF) {
            text.erase(0, 3);
        }
        return text;
    }

    struct Named {
        std::string name;               // as given (UTF-8)
        std::filesystem::path path;     // as the system is to open it
        std::string from;
    };

    // The discs named: by the environment variables (whose text is as the system gives it), then by the files
    void Gather(std::vector<Named> &named) {
        for (const char *variable : {"MM8_DISCS", "MM8_PSX_DISC", "MM8_VOICE_DISC"}) {
            if (const char *value = getenv(variable)) {
                for (const std::string &line : Lines(value)) {
                    named.push_back({line, std::filesystem::path(line), variable});
                }
            }
        }
        for (const char *list : {"discs.txt", "psx_disc.txt", "voice_disc.txt"}) {
            const bool one = strcmp(list, "discs.txt") != 0; // (the files of earlier versions: their first line)
            for (const std::string &file : {satrecomp::DataFilePath(list), std::string(list)}) {
                if (file.empty()) {
                    continue;
                }
                std::vector<std::string> lines = Lines(Text(file));
                if (lines.empty()) {
                    continue;
                }
                if (one) {
                    lines.resize(1);
                }
                for (const std::string &line : lines) {
                    named.push_back({line, std::filesystem::path(std::u8string(line.begin(), line.end())), file});
                }
                break; // (the one beside settings.ini first)
            }
        }
    }

    // What a disc image is: 0 to 2 (OtherDisc), -1 none of them; `disc` is left open on it
    int Identify(const Named &named, PsxDisc &disc) {
        std::vector<uint8_t> data;
        if (disc.Open(named.path, "SEGA SEGASATURN")) {
            // The Saturn's: its product number, in the header of its first sector
            if (disc.ReadSector(0, data) && memcmp(&data[0x20], "T-1214G ", 8) == 0) {
                return static_cast<int>(OtherDisc::JapanSaturn);
            }
            fprintf(stderr, "Discs: %s is a Saturn disc, but not Rockman 8 (T-1214G)%s; it is not used\n", disc.Path().c_str(),
                    data.size() >= 0x28 && memcmp(&data[0x20], "T-1216H ", 8) == 0 ? ": it is the one the game runs from" : "");
            return -1;
        }
        if (disc.Open(named.path)) {
            const std::string system = disc.ReadFile("SYSTEM.CNF", data) ? std::string(data.begin(), data.end()) : std::string();
            if (system.find("SLUS_004.53") != std::string::npos) {
                return static_cast<int>(OtherDisc::UsaPlayStation);
            }
            if (system.find("SLPS_006.30") != std::string::npos) {
                return static_cast<int>(OtherDisc::JapanPlayStation);
            }
            fprintf(stderr, "Discs: %s is a PlayStation disc, but not Mega Man 8 (SLUS-00453) or Rockman 8 (SLPS-00630); it is not used\n",
                    disc.Path().c_str());
            return -1;
        }
        fprintf(stderr, "Discs: '%s' (%s) is not a Saturn or PlayStation disc image this can read; it is not used\n", named.name.c_str(),
                named.from.c_str());
        return -1;
    }

    void Look() {
        g_looked = true;
        std::vector<Named> named;
        Gather(named);
        for (const Named &one : named) {
            PsxDisc disc;
            const int kind = Identify(one, disc);
            if (kind < 0) {
                continue;
            }
            if (g_discs[kind].IsOpen()) {
                if (g_discs[kind].Path() != disc.Path()) {
                    fprintf(stderr, "Discs: %s is %s too; the first named, %s, is used\n", disc.Path().c_str(), kNames[kind],
                            g_discs[kind].Path().c_str());
                }
                continue;
            }
            fprintf(stderr, "Discs: %s: %s\n", disc.Path().c_str(), kNames[kind]);
            g_discs[kind] = std::move(disc);
        }
    }

} // namespace

PsxDisc *Disc(OtherDisc which) {
    if (!g_looked) {
        Look();
    }
    PsxDisc &disc = g_discs[static_cast<int>(which)];
    return disc.IsOpen() ? &disc : nullptr;
}

} // namespace mm8
