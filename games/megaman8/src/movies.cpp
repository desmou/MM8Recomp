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
// Which disc: either PlayStation disc the player has (discs.cpp), the one whose file of the movie is the cut it is
// being shown as. The English cut's opening is the American disc's alone, the Japanese cut's (movie_sound.cpp)
// the Japanese disc's; the other four movies are the same on both. Having one is what turns this on ("PlayStation
// movies" in the menu turns it off again), but for a movie whose sound is the Japanese PlayStation disc's: its
// pictures are that disc's whatever the menu says.
#include "game.h"
#include "lift.h"
#include "mm8.h"
#include "parts.h"
#include "psx_movie.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

namespace mm8 {

using satrecomp::Guest;

namespace {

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
        // The Japanese cut's (movie_sound.cpp), the Japanese Saturn disc's and the Japanese PlayStation disc's: the
        // opening is its own; the others are the same pictures.
        int japaneseFirst;
        uint32_t japaneseFrames;
    };
    constexpr Movie kMovies[] = {
        {"ROCK8_0.CPK", "MOVIE/ROCK8_0.STR", 0, 1343, 1, 1330}, {"ROCK8_1.CPK", "MOVIE/ROCK8_1.STR", 1, 2469, 1, 2469},
        {"ROCK8_2.CPK", "MOVIE/ROCK8_2.STR", 1, 1961, 1, 1961}, {"ROCK8_3.CPK", "MOVIE/ROCK8_3.STR", 1, 2958, 1, 2958},
        {"ROCK8_4.CPK", "MOVIE/ROCK8_4.STR", 1, 3690, 1, 3690},
    };
    enum : uint8_t { kNotLooked, kSame, kOther };
    uint8_t g_cut[2][2][std::size(kMovies)] = {}; // by disc (the American, the Japanese) and cut (the English, the Japanese)

    // The frame decoded last (the game can ask for one again: a frame taken back and run again)
    const Movie *g_have = nullptr;
    const PsxDisc *g_haveDisc = nullptr;
    uint32_t g_haveNumber = 0;
    bool g_haveJapanese = false;
    int g_width = 0, g_height = 0;
    std::vector<uint32_t> g_pixels;
    std::vector<uint8_t> g_bytes;

    // Whether the disc's file of a movie is the cut the frames were matched on (the English cut's, or the
    // Japanese one's), looked at once
    bool SameCut(PsxDisc &disc, const Movie &movie, bool japanese) {
        const bool japaneseDisc = &disc == Disc(OtherDisc::JapanPlayStation);
        uint8_t &cut = g_cut[japaneseDisc][japanese][&movie - kMovies];
        const uint32_t expected = japanese ? movie.japaneseFrames : movie.frames;
        if (cut == kNotLooked) {
            const uint32_t frames = disc.Frames(movie.playStation);
            cut = frames == expected ? kSame : kOther;
            if (cut == kOther) {
                fprintf(stderr, "Movies: %s's %s has %u frames, not %u: not the %s cut\n", japaneseDisc ? "the Japanese PlayStation disc" :
                        "the American PlayStation disc", movie.playStation, frames, expected, japanese ? "Japanese" : "English");
            }
        }
        return cut == kSame;
    }

    const Movie *Known(const std::string &name) {
        for (const Movie &known : kMovies) {
            if (name == known.saturn) {
                return &known;
            }
        }
        return nullptr;
    }

} // namespace

// ShowFrame, with a PlayStation disc: the PlayStation's picture of this frame goes into the buffer first
bool ShowFrameFromPlayStation(Guest &guest) {
    const std::string name = guest.String(guest.Read32(kOpenedName), 32);
    const Movie *movie = Known(name);
    if (!movie) {
        return false;
    }
    const ShownMovie shown = HowShown(name);
    if (satrecomp::FeatureValue(kPlayStationMovies) != 0 && !shown.playStationSound) {
        return false;
    }
    // The disc: of the cut shown, the one of its language first
    const bool japanese = shown.japanese;
    PsxDisc *disc = nullptr;
    for (const OtherDisc which : {japanese ? OtherDisc::JapanPlayStation : OtherDisc::UsaPlayStation,
                                  japanese ? OtherDisc::UsaPlayStation : OtherDisc::JapanPlayStation}) {
        PsxDisc *candidate = Disc(which);
        if (!disc && candidate && SameCut(*candidate, *movie, japanese) &&
            (!shown.playStationSound || which == OtherDisc::JapanPlayStation)) {
            disc = candidate;
        }
    }
    if (!disc) {
        return false;
    }
    const int width = guest.Read16(kMovieWidth), height = guest.Read16(kMovieHeight);
    const unsigned dotBytes = guest.Read8(kMovieDotBytes);
    if ((dotBytes != 2 && dotBytes != 4) || width <= 0 || height <= 0 ||
        static_cast<size_t>(width) * static_cast<size_t>(height) * dotBytes > kBufferBytes) {
        return false;
    }
    // The file the game plays is the cut shown, but for the Japanese PlayStation disc's sound: the English file
    // then, and its frames are the Japanese cut's from its first, up to the last of them (the opening's is shorter)
    const uint32_t played = shown.japanese && shown.japaneseSaturnFile ? movie->japaneseFrames : movie->frames;
    const uint32_t frames = japanese ? movie->japaneseFrames : movie->frames;
    const int first = japanese ? movie->japaneseFirst : movie->first;
    // How many frames the player has decoded: the buffer holds the last of them
    const auto inRam = [](uint32_t address) { return address >= kHighRam && address < kHighRamEnd - 0x100; };
    const uint32_t player = guest.Read32(kMoviePlayer);
    const uint32_t work = inRam(player) ? guest.Read32(player) : 0;
    const uint32_t decoded = inRam(work) ? guest.Read32(work + kPlayerFrames) : 0;
    if (decoded == 0 || decoded > played) {
        return false;
    }
    const uint32_t number = static_cast<uint32_t>(std::clamp(static_cast<int>(decoded) - 1 + first, 1, static_cast<int>(frames)));
    if (g_have != movie || g_haveNumber != number || g_haveJapanese != japanese || g_haveDisc != disc) {
        g_have = nullptr;
        if (!disc->Frame(movie->playStation, number, g_pixels, g_width, g_height)) {
            return false; // (a frame that does not decode: the game's own is shown)
        }
        g_have = movie;
        g_haveNumber = number;
        g_haveJapanese = japanese;
        g_haveDisc = disc;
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
        {kPlayStationMovies, "Display", "PlayStation movies",
         "On: with a PlayStation disc of the game, its movies are shown in place of the Saturn disc's; they keep more of what "
         "moves. Choose your discs on the Options page of the Windows launcher, or name them in the environment variable "
         "MM8_DISCS or in a file discs.txt beside settings.ini (without one the Saturn's are shown). Off: the Saturn disc's "
         "own, but where the movies' Japanese sound is the Japanese PlayStation disc's: their pictures are then always its own. "
         "The sound stays the Saturn disc's, or the Japanese voices' (Sound page).",
         0,
         {"On", "Off"}});
}

bool PictureMatches(PsxDisc &disc, const std::string &file, bool japanese) {
    const Movie *movie = Known(file);
    return movie && SameCut(disc, *movie, japanese);
}

} // namespace mm8
