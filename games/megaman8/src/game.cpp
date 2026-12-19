// SPDX-License-Identifier: GPL-3.0-only
// What the port has of its own for Mega Man 8: the toolkit calls RegisterGame before the machine starts.
#include "lift.h"
#include "parts.h"

namespace satrecomp {

void RegisterGame() {
    mm8::RegisterWidescreen();
    mm8::RegisterMovies();
    mm8::RegisterMotion();
    mm8::RegisterVoices();
    mm8::RegisterRumble(); // (after RegisterWidescreen: it runs that one's Game::frame too)
    mm8::RegisterTenguMusic();
}

} // namespace satrecomp
