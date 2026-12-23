// SPDX-License-Identifier: GPL-3.0-only
// The parts of the game's own sources: each registers the routines it replaces and what else it has.
#pragma once

#include <cstdint>
#include <string>

namespace mm8 {

class PsxDisc;

void RegisterWidescreen(); // widescreen.cpp
void RegisterMovies();     // movies.cpp
void RegisterMotion();     // motion.cpp
void RegisterVoices();     // voices.cpp
void RegisterRumble();     // rumble.cpp
void RegisterTenguMusic(); // tengu_music.cpp

// The player's other discs of the game, beside the Saturn disc it runs from (discs.cpp): each told by what it is,
// not by where it was named
enum class OtherDisc { UsaPlayStation, JapanPlayStation, JapanSaturn };
// That disc, open; nullptr: the player named none
PsxDisc *Disc(OtherDisc which);

// The two choices (0, as every choice is at first, is what the player's other discs give): the PlayStation's pictures of
// the movies (0 On, 1 Off), and the voices (0 Japanese, 1 English)
constexpr char kPlayStationMovies[] = "movie_pictures";
constexpr char kJapaneseVoices[] = "japanese_voices";

// How a movie is being shown (movie_sound.cpp), settled as the game starts reading it: ROCK8_0.CPK, ...
struct ShownMovie {
    bool japanese = false;          // its Japanese cut: the Japanese voices, and the opening's own pictures
    bool japaneseSaturnFile = false; // the file the game plays is the Japanese Saturn disc's (else its own)
    bool playStationSound = false;  // its sound is the Japanese PlayStation disc's: so must its pictures be
};
ShownMovie HowShown(const std::string &file);
// The CD drive reads a sector: the movies' (movie_sound.cpp; called by voices.cpp's filter, true: it was one)
void NoteMovieFile(const std::string &name, uint32_t first, uint32_t size);
bool FilterMovieSector(uint32_t frameAddress, uint8_t *data);
void CheckMovies();
// Whether a PlayStation disc's file of a movie is the cut it is to be shown as (movies.cpp)
bool PictureMatches(PsxDisc &disc, const std::string &file, bool japanese);

} // namespace mm8
