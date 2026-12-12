// SPDX-License-Identifier: GPL-3.0-only
// The movies' Japanese cuts, with "Japanese voices" on: from the Japanese Saturn disc if the player has it, or else
// the sound of the Japanese PlayStation disc's.
//
// The Japanese Saturn disc's movies (ROCK8_0.CPK to ROCK8_4.CPK, Sega FILM) are given whole, in place of the English
// files, which keep their size: the opening is its own (its title, and a cut 13 frames shorter), the others the same
// pictures with the Japanese voices. The rest of a file is zeros when the Japanese one is shorter; when it is longer
// (by one black frame at the end of two of them) its last frames are left out of its table until it fits.
//
// With the Japanese PlayStation disc alone, the game plays its own English files, and their sound is rewritten as
// the drive reads them: each sample of the Saturn's (8 bits, stereo, 22254 a second; in each piece of sound the left
// side's samples, then the right's) is the PlayStation's at that moment (CD-ROM XA, 37800 a second; psx_movie.h).
// On every movie the PlayStation's sound runs 4464 of the Saturn's samples (0.2 seconds) ahead of the Saturn
// disc's, as loud: found by comparing the two English discs' movies, and kept so here. Its pictures must then be
// the PlayStation disc's too, whatever "PlayStation movies" says (movies.cpp): the opening's Japanese cut is not
// on the English Saturn disc. That cut is 13 frames shorter than the English file the game plays, so the movie ends
// on its last picture held, and quiet.
//
// Which cut a movie is shown as is settled when its first sector is read, so a change in the menu does not mix the
// two in one showing.
#include "game.h"
#include "lift.h"
#include "parts.h"
#include "psx_movie.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace mm8 {

namespace {

    constexpr uint32_t kMostLeftOut = 4; // frames a Japanese Saturn movie may lose at its end
    constexpr uint32_t kSaturnRate = 22254, kPlayStationRate = 37800;
    constexpr double kSoundLead = 4464; // the PlayStation's sound against the Saturn's, in the Saturn's samples

    struct Movie {
        std::string name;
        uint32_t first = 0, size = 0; // the English file's place
        bool settled = false;
        ShownMovie shown;
        // The Japanese Saturn disc's file: its header (less the entries left out), then its chunks, then zeros
        bool looked = false, usable = false;
        uint32_t sector = 0;          // where the Japanese file starts
        std::vector<uint8_t> head;
        uint32_t from = 0, keep = 0;  // where its chunks start in the Japanese file, and how many bytes of them
        std::vector<uint8_t> cache;   // the last sector read of the Japanese file
        uint32_t cached = ~0u;
        // The English file's pieces of sound, and the Japanese PlayStation disc's sound, decoded as it is needed
        struct Piece {
            uint32_t at, size, sample; // where in the file, how many bytes, and the first sample's number
        };
        bool heard = false, audible = false;
        std::vector<Piece> pieces;
        std::string playStation;      // its file there (MOVIE/ROCK8_0.STR)
        std::vector<int16_t> left, right;
        uint32_t next = 0;
        int history[2][2] = {};
        bool ended = false;
    };
    std::vector<Movie> g_movies;

    uint32_t Be16(const uint8_t *p) {
        return static_cast<uint32_t>(p[0] << 8 | p[1]);
    }
    uint32_t Be32(const uint8_t *p) {
        return static_cast<uint32_t>(p[0]) << 24 | static_cast<uint32_t>(p[1]) << 16 | static_cast<uint32_t>(p[2]) << 8 | p[3];
    }

    // A movie's Japanese Saturn file, looked at: its header, and what of it fits the English file's size
    bool LookAtMovie(Movie &movie, PsxDisc &disc) {
        movie.looked = true;
        uint32_t size = 0;
        std::vector<uint8_t> sector;
        if (!disc.Locate(movie.name, movie.sector, size) || !disc.ReadSector(movie.sector, sector) ||
            memcmp(sector.data(), "FILM", 4) != 0) {
            return false;
        }
        const uint32_t length = Be32(&sector[4]);
        if (length < 16 || length > size || length > (1u << 20)) {
            return false;
        }
        std::vector<uint8_t> &head = movie.head;
        head.clear();
        for (uint32_t s = 0; head.size() < length; s++) {
            if (!disc.ReadSector(movie.sector + s, sector)) {
                return false;
            }
            head.insert(head.end(), sector.begin(), sector.end());
        }
        head.resize(length);
        // Its table (STAB: a size, a base, a count, then an offset from the header's end, a length and two
        // words a chunk)
        size_t stab = 0;
        for (size_t at = 16; at + 8 <= length; at += Be32(&head[at + 4])) {
            if (Be32(&head[at + 4]) < 8) {
                return false;
            }
            if (memcmp(&head[at], "STAB", 4) == 0) {
                stab = at;
                break;
            }
        }
        if (stab == 0 || stab + 16 > length) {
            return false;
        }
        uint32_t count = Be32(&head[stab + 12]);
        if (stab + 16 + 16ull * count > length) {
            return false;
        }
        movie.from = length;
        movie.keep = size - length;
        // Too long: its last chunks left out, each the last of what is kept
        uint32_t leftOut = 0;
        while (head.size() + movie.keep > movie.size) {
            const size_t entry = stab + 16 + 16 * static_cast<size_t>(count - 1);
            if (count == 0 || ++leftOut > kMostLeftOut || Be32(&head[entry]) + Be32(&head[entry + 4]) != movie.keep) {
                fprintf(stderr, "Movies: %s: the Japanese Saturn disc's does not fit the English one's file; the English one is shown\n",
                        movie.name.c_str());
                return false;
            }
            movie.keep = Be32(&head[entry]);
            head.erase(head.begin() + static_cast<std::ptrdiff_t>(entry), head.begin() + static_cast<std::ptrdiff_t>(entry + 16));
            count--;
            const auto put32 = [&](size_t at, uint32_t v) {
                head[at] = static_cast<uint8_t>(v >> 24);
                head[at + 1] = static_cast<uint8_t>(v >> 16);
                head[at + 2] = static_cast<uint8_t>(v >> 8);
                head[at + 3] = static_cast<uint8_t>(v);
            };
            put32(4, Be32(&head[4]) - 16);
            put32(stab + 4, Be32(&head[stab + 4]) - 16);
            put32(stab + 12, count);
        }
        movie.usable = true;
        if (getenv("MM8_VOICES_CHECK")) {
            fprintf(stderr, "Movies: %s: the Japanese Saturn disc's cut, %u bytes of %u%s\n", movie.name.c_str(),
                    static_cast<uint32_t>(head.size()) + movie.keep, movie.size,
                    leftOut ? (", its last " + std::to_string(leftOut) + " frames left out").c_str() : "");
        }
        return true;
    }

    // A sector of a movie, from the Japanese Saturn file
    void SaturnSector(Movie &movie, PsxDisc &disc, uint32_t index, uint8_t *data) {
        for (uint32_t i = 0; i < 2048; i++) {
            const size_t at = static_cast<size_t>(index) * 2048 + i;
            if (at < movie.head.size()) {
                data[i] = movie.head[at];
                continue;
            }
            const size_t chunk = at - movie.head.size();
            if (chunk >= movie.keep) {
                data[i] = 0;
                continue;
            }
            const size_t offset = movie.from + chunk;
            const uint32_t sector = movie.sector + static_cast<uint32_t>(offset / 2048);
            if (movie.cached != sector) {
                if (!disc.ReadSector(sector, movie.cache)) {
                    movie.cached = ~0u;
                    data[i] = 0;
                    continue;
                }
                movie.cached = sector;
            }
            data[i] = movie.cache[offset % 2048];
        }
    }

    // A movie's English file, looked at for its pieces of sound, and the Japanese PlayStation disc's file of it
    bool LookAtSound(Movie &movie, PsxDisc &disc) {
        movie.heard = true;
        movie.playStation = "MOVIE/" + movie.name.substr(0, movie.name.find('.')) + ".STR";
        if (!PictureMatches(disc, movie.name, true)) {
            return false; // (its pictures would not be the Japanese cut's: said there)
        }
        // The English file's header, read through the drive's own reader
        std::vector<uint8_t> head;
        uint8_t sector[2048];
        uint32_t length = 16;
        for (uint32_t s = 0; head.size() < length; s++) {
            if (!satrecomp::ReadDiscSector(movie.first + s, sector)) {
                return false;
            }
            head.insert(head.end(), sector, sector + 2048);
            if (s == 0) {
                length = memcmp(sector, "FILM", 4) == 0 ? Be32(sector + 4) : 0;
                if (length < 16 || length > (1u << 20) || length > movie.size) {
                    return false;
                }
            }
        }
        // Its sound (FDSC: 2 sides, 8 bits, at 22254 a second) and its table (STAB): a piece of sound is one whose
        // first word is all ones
        bool fits = false;
        size_t stab = 0;
        for (size_t at = 16; at + 8 <= length; at += Be32(&head[at + 4])) {
            if (Be32(&head[at + 4]) < 8) {
                return false;
            }
            if (memcmp(&head[at], "FDSC", 4) == 0 && at + 26 <= length) {
                fits = head[at + 21] == 2 && head[at + 22] == 8 && Be16(&head[at + 24]) == kSaturnRate;
            }
            if (memcmp(&head[at], "STAB", 4) == 0) {
                stab = at;
            }
        }
        if (!fits || stab == 0 || stab + 16 > length) {
            fprintf(stderr, "Movies: %s: its sound is not as expected; it keeps the English sound\n", movie.name.c_str());
            return false;
        }
        const uint32_t count = Be32(&head[stab + 12]);
        if (stab + 16 + 16ull * count > length) {
            return false;
        }
        movie.pieces.clear();
        uint32_t samples = 0;
        for (uint32_t i = 0; i < count; i++) {
            const uint8_t *entry = &head[stab + 16 + 16 * i];
            if (Be32(entry + 8) != 0xFFFFFFFF) {
                continue;
            }
            const uint32_t at = length + Be32(entry), size = Be32(entry + 4);
            if (size % 2 != 0 || at + size > movie.size || at + size < at) {
                return false;
            }
            movie.pieces.push_back({at, size, samples});
            samples += size / 2;
        }
        std::sort(movie.pieces.begin(), movie.pieces.end(), [](const Movie::Piece &a, const Movie::Piece &b) { return a.at < b.at; });
        // The PlayStation's sound, its first sector: the kind expected
        movie.left.clear();
        movie.right.clear();
        movie.next = 0;
        memset(movie.history, 0, sizeof movie.history);
        movie.ended = false;
        if (movie.pieces.empty() || !disc.Sound(movie.playStation, movie.next, movie.history, movie.left, movie.right)) {
            fprintf(stderr, "Movies: %s: the Japanese PlayStation disc's %s has no sound this can play; it keeps the English sound\n",
                    movie.name.c_str(), movie.playStation.c_str());
            return false;
        }
        movie.audible = true;
        if (getenv("MM8_VOICES_CHECK")) {
            while (disc.Sound(movie.playStation, movie.next, movie.history, movie.left, movie.right)) {
            }
            fprintf(stderr, "Movies: %s: the Japanese PlayStation disc's sound, %.2f s, for %.2f s of the Saturn's\n", movie.name.c_str(),
                    static_cast<double>(movie.left.size()) / kPlayStationRate, static_cast<double>(samples) / kSaturnRate);
        }
        return true;
    }

    // The PlayStation's sound at the Saturn's sample `n` of one side, as the Saturn's 8 bits: the samples about
    // that moment, each weighed by how near it is (so going down in rate folds little back into the hearing)
    int8_t PlayStationSample(Movie &movie, PsxDisc &disc, bool right, uint32_t n) {
        constexpr double step = static_cast<double>(kPlayStationRate) / kSaturnRate;
        const double at = (n + kSoundLead) * step;
        const size_t last = static_cast<size_t>(at + step) + 1;
        while (movie.left.size() <= last && !movie.ended) {
            if (!disc.Sound(movie.playStation, movie.next, movie.history, movie.left, movie.right)) {
                movie.ended = true;
            }
        }
        const std::vector<int16_t> &side = right ? movie.right : movie.left;
        double sum = 0, weights = 0;
        for (size_t k = static_cast<size_t>(std::max(0.0, std::ceil(at - step))); k <= last && k < side.size(); k++) {
            const double weight = 1.0 - std::abs(static_cast<double>(k) - at) / step;
            if (weight > 0) {
                sum += side[k] * weight;
                weights += weight;
            }
        }
        const long sample = weights > 0 ? std::lround(sum / weights / 256.0) : 0;
        return static_cast<int8_t>(std::clamp(sample, -128L, 127L));
    }

    // A sector of a movie's English file, its sound the Japanese PlayStation disc's
    void SoundSector(Movie &movie, PsxDisc &disc, uint32_t index, uint8_t *data) {
        const uint32_t from = index * 2048, to = from + 2048;
        auto piece = std::upper_bound(movie.pieces.begin(), movie.pieces.end(), from,
                                      [](uint32_t at, const Movie::Piece &p) { return at < p.at; });
        if (piece != movie.pieces.begin()) {
            --piece;
        }
        for (; piece != movie.pieces.end() && piece->at < to; ++piece) {
            const uint32_t half = piece->size / 2;
            for (uint32_t at = std::max(from, piece->at); at < std::min(to, piece->at + piece->size); at++) {
                const uint32_t offset = at - piece->at;
                const bool right = offset >= half;
                data[at - from] = static_cast<uint8_t>(PlayStationSample(movie, disc, right, piece->sample + offset - (right ? half : 0)));
            }
        }
    }

    // How a movie is to be shown, from the choices and the discs there are
    void Settle(Movie &movie) {
        movie.settled = true;
        movie.shown = {};
        if (satrecomp::FeatureValue(kJapaneseVoices) != 0) {
            return;
        }
        if (PsxDisc *saturn = Disc(OtherDisc::JapanSaturn); saturn && (movie.looked ? movie.usable : LookAtMovie(movie, *saturn))) {
            movie.shown.japanese = movie.shown.japaneseSaturnFile = true;
        } else if (PsxDisc *playStation = Disc(OtherDisc::JapanPlayStation);
                   playStation && (movie.heard ? movie.audible : LookAtSound(movie, *playStation))) {
            movie.shown.japanese = movie.shown.playStationSound = true;
            for (Movie &other : g_movies) { // (one movie's sound is kept at a time)
                if (&other != &movie && other.audible) {
                    other.heard = other.audible = other.settled = false; // (looked at again, from its start, if read again)
                    std::vector<int16_t>().swap(other.left);
                    std::vector<int16_t>().swap(other.right);
                }
            }
        }
    }

} // namespace

void NoteMovieFile(const std::string &name, uint32_t first, uint32_t size) {
    for (const char *known : {"ROCK8_0.CPK", "ROCK8_1.CPK", "ROCK8_2.CPK", "ROCK8_3.CPK", "ROCK8_4.CPK"}) {
        if (name == known) {
            Movie movie;
            movie.name = name;
            movie.first = first;
            movie.size = size;
            g_movies.push_back(std::move(movie));
        }
    }
}

bool FilterMovieSector(uint32_t frameAddress, uint8_t *data) {
    for (Movie &movie : g_movies) {
        if (frameAddress < movie.first || frameAddress >= movie.first + (movie.size + 2047) / 2048) {
            continue;
        }
        const uint32_t index = frameAddress - movie.first;
        if (index == 0 || !movie.settled) {
            Settle(movie);
        }
        if (movie.shown.japaneseSaturnFile) {
            SaturnSector(movie, *Disc(OtherDisc::JapanSaturn), index, data);
        } else if (movie.shown.playStationSound) {
            SoundSector(movie, *Disc(OtherDisc::JapanPlayStation), index, data);
        }
        return true;
    }
    return false;
}

void CheckMovies() {
    for (Movie &movie : g_movies) {
        if (PsxDisc *saturn = Disc(OtherDisc::JapanSaturn)) {
            LookAtMovie(movie, *saturn);
        }
        if (PsxDisc *playStation = Disc(OtherDisc::JapanPlayStation)) {
            LookAtSound(movie, *playStation);
            movie.heard = movie.audible = false;
            std::vector<int16_t>().swap(movie.left);
            std::vector<int16_t>().swap(movie.right);
        }
    }
}

ShownMovie HowShown(const std::string &file) {
    for (const Movie &movie : g_movies) {
        if (movie.name == file) {
            return movie.shown;
        }
    }
    return {};
}

} // namespace mm8
