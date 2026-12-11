// SPDX-License-Identifier: GPL-3.0-only
// Smooth motion: what the port needs to know to make pictures in between the game's frames.
//
// The port's "smooth_motion" feature shows, on a screen of 120 Hz or more, pictures between the game's own 60 a
// second, with what moves put part of the way back. The backgrounds it works out itself, from how far each has
// scrolled. For the sprites it must be told which of one frame's are which of the frame before's, and the game
// makes that easy: every object's sprite is a group of commands with an origin of its own, where the object is
// in the picture (DrawSprite, mm8.h), so a group moves as a whole and only its origin need be followed. Here
// each origin is given the object's address for a name (satrecomp::MotionName), which the port goes by.
//
// An origin made by anything else (the gauges, the menus) gets no name: what is drawn from it is taken not to
// have moved.
#include "game.h"
#include "lift.h"
#include "mm8.h"
#include "parts.h"

namespace mm8 {

using satrecomp::Guest;

// LocalCoordinates(r4: which command, r5: x, r6: y), while the feature is on: the name goes into the command's
// last two words, which the routine and the hardware leave alone; then the routine itself runs.
bool LocalCoordinatesNamed(Guest &guest) {
    if (satrecomp::FeatureValue("smooth_motion") == 0) {
        return false;
    }
    const uint32_t index = guest.R(4) & 0xFFFF;
    if (index < 0x400) {
        const uint32_t name = guest.PR() == kDrawSpriteOrigin ? satrecomp::MotionName(guest.R(13)) : 0;
        guest.Write32(kCommands + index * 32 + 0x1C, name);
    }
    return false;
}

void RegisterMotion() {
    using namespace satrecomp;
    static const Lift lifts[] = {
        {"LocalCoordinates", kLocalCoordinates, kLocalCoordinatesSize, kLocalCoordinatesHash, LocalCoordinatesNamed},
    };
    RegisterLifts(lifts, std::size(lifts));
    TheGame().smoothMotion = true;
}

} // namespace mm8
