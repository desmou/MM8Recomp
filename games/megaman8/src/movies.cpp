// SPDX-License-Identifier: GPL-3.0-only
// PlayStation movies: the picture of the game's movies from a PlayStation disc of it, for a player who has one.
//
// Both releases have the same five movies, frame for frame at 15 frames a second, from the same 320 by 240
// source: the Saturn's are its middle 224 rows, compressed with Cinepak, which at this data rate breaks moving
// pictures into 4 by 4 dot blocks; the PlayStation's keep much more of them. So when the game is about to show
// a frame it has decoded (ShowFrame, mm8.h), the same frame of the PlayStation's movie is decoded here and put
// in the game's buffer in its place. Everything else is the game's own: it still reads and decodes its movie,
// keeps time by it, plays its sound and ends it as it does.
//
// Which frame: the Saturn player counts the frames it has decoded, and the PlayStation's movies number theirs
// from 1; how the two run against each other was found by decoding both and comparing (kMovies). The logo is
// not replaced: the PlayStation's is cut a little differently.
//
// The game decodes each frame over the one before, so its next frame is decoded over the PlayStation's picture
// left in the buffer; that is never seen, as every frame shown is replaced whole.
//
// The disc image is the player's own and is named by the environment variable MM8_PSX_DISC, or by the first
// line of a file psx_disc.txt beside settings.ini or in the folder the game is started from: its .cue, the .bin
// of its first track, or the folder they are in. Naming one is what turns this on ("PlayStation movies" in the
// menu turns it off again); without one nothing here does anything.
#include "game.h"
#include "lift.h"
#include "mm8.h"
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

using satrecomp::Guest;

namespace {

    // 0, as every choice is at first: the PlayStation's pictures, if there is a disc; 1: the Saturn's own
    constexpr char kFeature[] = "movie_pictures";

    // What the game's buffer holds: its movies' 320 by 224 dots, of 4 bytes
    constexpr size_t kBufferBytes = 320 * 224 * 4;
    constexpr uint32_t kHighRam = 0x06000000, kHighRamEnd = 0x06100000;

    // A Saturn movie, the PlayStation's file of it, the number there of the Saturn's frame 0 (its first frame,
    // where that is less than 1), and how many frames that file has on the disc these were found with: another
    // count is another cut of the movie, which is then left alone
    struct Movie {
        const char *saturn, *playStation;
        int first;
        uint32_t frames;
    };
    constexpr Movie kMovies[] = {
        {"ROCK8_0.CPK", "MOVIE/ROCK8_0.STR", 0, 1343}, {"ROCK8_1.CPK", "MOVIE/ROCK8_1.STR", 1, 2469},
        {"ROCK8_2.CPK", "MOVIE/ROCK8_2.STR", 1, 1961}, {"ROCK8_3.CPK", "MOVIE/ROCK8_3.STR", 1, 2958},
        {"ROCK8_4.CPK", "MOVIE/ROCK8_4.STR", 1, 3690},
    };
    enum : uint8_t { kNotLooked, kSame, kOther };
    uint8_t g_cut[std::size(kMovies)] = {};

    PsxDisc g_disc;
    bool g_looked = false;

    // The frame decoded last (the game can ask for one again: a frame taken back and run again)
    const Movie *g_have = nullptr;
    uint32_t g_haveNumber = 0;
    int g_width = 0, g_height = 0;
    std::vector<uint32_t> g_pixels;
    std::vector<uint8_t> g_bytes;

    std::string Trimmed(std::string text) {
        const char *blank = " \t\r\n\"";
        const size_t from = text.find_first_not_of(blank), to = text.find_last_not_of(blank);
        return from == std::string::npos ? std::string() : text.substr(from, to - from + 1);
    }

    // A text file's first line that says something, as UTF-8. (Windows writes such a file as UTF-16, or as UTF-8
    // after a mark, as often as plainly: PowerShell's > does the first.)
    std::string FirstLine(const std::string &path) {
        std::ifstream file(path, std::ios::binary);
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
            text = plain;
        } else if (text.size() >= 3 && byte(0) == 0xEF && byte(1) == 0xBB && byte(2) == 0xBF) {
            text.erase(0, 3);
        }
        for (size_t at = 0; at < text.size();) {
            const size_t end = std::min(text.find('\n', at), text.size());
            const std::string line = Trimmed(text.substr(at, end - at));
            if (!line.empty() && line[0] != '#' && line[0] != ';') {
                return line;
            }
            at = end + 1;
        }
        return {};
    }

} // namespace

std::filesystem::path NamedDisc(const char *variable, const char *list, std::string &named, std::string &from) {
    std::filesystem::path path;
    named.clear();
    if (const char *value = getenv(variable); value && *Trimmed(value).c_str()) {
        named = Trimmed(value);
        from = variable;
        path = named; // (as the system gives it)
    }
    const std::string beside = satrecomp::DataFilePath(list);
    for (const std::string &file : {beside, std::string(list)}) {
        if (named.empty() && !file.empty()) {
            named = FirstLine(file);
            from = file;
            path = std::u8string(named.begin(), named.end());
        }
    }
    return path;
}

namespace {

    // The player's PlayStation disc, looked for once
    PsxDisc *Disc() {
        if (!g_looked) {
            g_looked = true;
            std::string named, from;
            const std::filesystem::path path = NamedDisc("MM8_PSX_DISC", "psx_disc.txt", named, from);
            if (!named.empty()) {
                if (g_disc.Open(path)) {
                    fprintf(stderr, "Movies: PlayStation movies from %s\n", g_disc.Path().c_str());
                } else {
                    fprintf(stderr, "Movies: '%s' (%s) is not a PlayStation disc image this can read; the Saturn's movies are shown\n",
                            named.c_str(), from.c_str());
                }
            }
        }
        return g_disc.IsOpen() ? &g_disc : nullptr;
    }

    // Whether the disc's file of a movie is the cut the frames were matched on, looked at once
    bool SameCut(PsxDisc &disc, const Movie &movie) {
        uint8_t &cut = g_cut[&movie - kMovies];
        if (cut == kNotLooked) {
            const uint32_t frames = disc.Frames(movie.playStation);
            cut = frames == movie.frames ? kSame : kOther;
            if (cut == kOther) {
                fprintf(stderr, "Movies: the PlayStation disc's %s has %u frames, not %u: not the movie this was matched to; the Saturn's is shown\n",
                        movie.playStation, frames, movie.frames);
            }
        }
        return cut == kSame;
    }

} // namespace

// ShowFrame, with a PlayStation disc: the PlayStation's picture of this frame goes into the buffer first
bool ShowFrameFromPlayStation(Guest &guest) {
    if (satrecomp::FeatureValue(kFeature) != 0) {
        return false;
    }
    PsxDisc *disc = Disc();
    if (!disc) {
        return false;
    }
    const std::string name = guest.String(guest.Read32(kOpenedName), 32);
    const Movie *movie = nullptr;
    for (const Movie &known : kMovies) {
        if (name == known.saturn) {
            movie = &known;
        }
    }
    const int width = guest.Read16(kMovieWidth), height = guest.Read16(kMovieHeight);
    const unsigned dotBytes = guest.Read8(kMovieDotBytes);
    if (!movie || (dotBytes != 2 && dotBytes != 4) || width <= 0 || height <= 0 ||
        static_cast<size_t>(width) * static_cast<size_t>(height) * dotBytes > kBufferBytes || !SameCut(*disc, *movie)) {
        return false;
    }
    // How many frames the player has decoded: the buffer holds the last of them
    const auto inRam = [](uint32_t address) { return address >= kHighRam && address < kHighRamEnd - 0x100; };
    const uint32_t player = guest.Read32(kMoviePlayer);
    const uint32_t work = inRam(player) ? guest.Read32(player) : 0;
    const uint32_t decoded = inRam(work) ? guest.Read32(work + kPlayerFrames) : 0;
    if (decoded == 0 || decoded > movie->frames) {
        return false;
    }
    const uint32_t number = static_cast<uint32_t>(std::max(1, static_cast<int>(decoded) - 1 + movie->first));
    if (g_have != movie || g_haveNumber != number) {
        g_have = nullptr;
        if (!disc->Frame(movie->playStation, number, g_pixels, g_width, g_height)) {
            return false; // (a frame that does not decode: the game's own is shown)
        }
        g_have = movie;
        g_haveNumber = number;
    }
    // The Saturn's picture is the middle rows of the PlayStation's
    if (g_width != width || g_height < height) {
        return false;
    }
    const int skipRows = (g_height - height) / 2;
    g_bytes.resize(static_cast<size_t>(width) * height * dotBytes);
    uint8_t *out = g_bytes.data();
    for (int y = 0; y < height; y++) {
        const uint32_t *row = &g_pixels[static_cast<size_t>(y + skipRows) * g_width];
        for (int x = 0; x < width; x++) {
            const uint32_t dot = row[x]; // 0x00BBGGRR
            if (dotBytes == 4) {
                *out++ = 0x80;
                *out++ = static_cast<uint8_t>(dot >> 16);
                *out++ = static_cast<uint8_t>(dot >> 8);
                *out++ = static_cast<uint8_t>(dot);
            } else {
                const uint32_t word = 0x8000 | ((dot >> 19) & 0x1F) << 10 | ((dot >> 11) & 0x1F) << 5 | ((dot >> 3) & 0x1F);
                *out++ = static_cast<uint8_t>(word >> 8);
                *out++ = static_cast<uint8_t>(word);
            }
        }
    }
    guest.CopyIn(kMovieBuffer, g_bytes.data(), g_bytes.size());
    return false; // (the game's routine goes on from here: it waits for the blank and has the buffer copied)
}

void RegisterMovies() {
    using namespace satrecomp;
    static const Lift lifts[] = {
        {"ShowFrame", kShowFrame, kShowFrameSize, kShowFrameHash, ShowFrameFromPlayStation},
    };
    RegisterLifts(lifts, std::size(lifts));
    TheGame().features.push_back(
        {kFeature, "Display", "PlayStation movies",
         "On: with a PlayStation disc of the game, its movies are shown in place of the Saturn disc's; they keep more of what "
         "moves. Choose your own disc image on the Options page of the Windows launcher, or name it in the environment variable "
         "MM8_PSX_DISC or in a file psx_disc.txt beside settings.ini (without one the Saturn's are shown). Off: the Saturn "
         "disc's own. The picture comes from the PlayStation disc; the sound stays the Saturn's.",
         0,
         {"On", "Off"}});
}

} // namespace mm8
