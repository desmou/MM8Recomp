// SPDX-License-Identifier: GPL-3.0-only
// The parts of the game's own sources: each registers the routines it replaces and what else it has.
#pragma once

namespace mm8 {

void RegisterWidescreen(); // widescreen.cpp
void RegisterMovies();     // movies.cpp
void RegisterMotion();     // motion.cpp

} // namespace mm8
