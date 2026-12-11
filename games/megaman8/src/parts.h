// SPDX-License-Identifier: GPL-3.0-only
// The parts of the game's own sources: each registers the routines it replaces and what else it has.
#pragma once

#include <filesystem>
#include <string>

namespace mm8 {

void RegisterWidescreen(); // widescreen.cpp
void RegisterMovies();     // movies.cpp
void RegisterMotion();     // motion.cpp
void RegisterVoices();     // voices.cpp

// A disc image of the player's that the environment variable `variable` names, or else the first line of the file
// `list` beside settings.ini or in the folder the game is started from (movies.cpp). `named`: the name as given
// (UTF-8; empty when none is), `from`: where it was found.
std::filesystem::path NamedDisc(const char *variable, const char *list, std::string &named, std::string &from);

} // namespace mm8
