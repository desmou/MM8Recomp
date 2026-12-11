// SPDX-License-Identifier: GPL-3.0-only
// Widescreen for the stages. The toolkit's wide picture starts every line of a scroll screen further left in
// its map and runs it further right; the game draws only the 22 columns of a stage that a 4:3 picture shows
// (mm8.h). So when the picture is wider, the columns it shows besides are drawn here, the same way the game
// draws its own, into the part of the buffer the game leaves alone: to the right of its 22, and for those
// left of the camera's column at the buffer's right end, which is where a screen's page wraps round to.
//
// With a 4:3 picture nothing here does anything: the game runs as it is.
#include "game.h"
#include "lift.h"
#include "mm8.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace mm8 {

using satrecomp::Guest;

namespace {

    // How many frames ago the stage's layers were last drawn wide (a large number: not lately)
    int g_sinceWide = 1000;

    // The dots a side that a wide picture shows beyond the 320 of the hardware's, and one to spare (0: 4:3)
    int WideDots() {
        const float wider = satrecomp::PictureAspect() / (4.0f / 3.0f) - 1.0f;
        return wider > 0.01f ? static_cast<int>(std::ceil(320.0f * wider / 2.0f)) + 1 : 0;
    }

    // One column of a layer's window: the stage's column `tileX`, 16 rows down from row `tileY`, into the
    // buffer's column `at`. As DrawColumn does it.
    void DrawColumn(Guest &guest, uint32_t layout, uint32_t buffer, int tileX, int tileY, int at) {
        uint32_t to = buffer + static_cast<uint32_t>(at & 31) * 4;
        for (int row = 0; row < kWindowRows; row++, to += kBufferRowBytes) {
            const int y = tileY + row;
            const uint32_t screen = guest.Read8(layout + static_cast<uint32_t>((tileX >> 4) + ((y & 0x1F0) << 1)));
            const uint32_t tile = guest.Read16(kScreens + screen * 512 + static_cast<uint32_t>(((y & 15) << 4) + (tileX & 15)) * 2);
            const uint32_t entry = kTiles + (tile & 0xFFF) * 4;
            const uint32_t special = ((tile & 0x1000) << 1) | ((tile & 0x2000) >> 1);
            guest.Write32(to, (special << 16) | (static_cast<uint32_t>(guest.Read8(entry + 2)) << 16) | guest.Read16(entry));
        }
    }

} // namespace

// DrawWindow, when the picture is wide: the columns beside the game's 22. Then the game's own routine runs.
bool DrawWindowWide(Guest &guest) {
    const int dots = WideDots();
    if (dots == 0) {
        return false;
    }
    const uint32_t layer = guest.R(4);
    const int which = static_cast<int8_t>(guest.R(5));
    if (which < 0 || which > 2) {
        return false;
    }
    const int x = static_cast<int16_t>(guest.Read16(layer + kLayerX));
    const int y = static_cast<int16_t>(guest.Read16(layer + kLayerY));
    const uint32_t layout = guest.Read32(kDraw + kDrawLayout);
    const int set = static_cast<int8_t>(guest.Read8(kBufferSet));
    const uint32_t buffer = guest.Read32(kBuffers + static_cast<uint32_t>(set * 12 + which * 4));
    // The picture shows the stage from `dots` left of the camera to `dots` right of its 320; the screen is moved
    // by the camera's last four bits, so that is up to 15 dots more at the right. A page is 32 columns round.
    const int left = std::min((dots + 15) >> 4, 5);
    const int last = std::min((15 + 320 + dots) >> 4, 31 - left);
    for (int column = -left; column < 0; column++) {
        DrawColumn(guest, layout, buffer, (x >> 4) + column, y >> 4, column);
    }
    for (int column = kWindowColumns; column <= last; column++) {
        DrawColumn(guest, layout, buffer, (x >> 4) + column, y >> 4, column);
    }
    g_sinceWide = 0;
    return false;
}

// Whether the frame about to run is one of a stage drawn wide (the toolkit shows such a frame beyond the
// hardware's picture; any other screen of the game keeps to it, with black at the sides)
bool WideScene() {
    return g_sinceWide <= 2;
}

void AfterFrame() {
    g_sinceWide = std::min(g_sinceWide + 1, 1000);
}

} // namespace mm8

namespace satrecomp {

void RegisterGame() {
    static const Lift lifts[] = {
        {"DrawWindow", mm8::kDrawWindow, mm8::kDrawWindowSize, mm8::kDrawWindowHash, mm8::DrawWindowWide},
    };
    RegisterLifts(lifts, std::size(lifts));
    Game &game = TheGame();
    game.wideScene = mm8::WideScene;
    game.frame = mm8::AfterFrame;
}

} // namespace satrecomp
