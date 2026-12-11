// SPDX-License-Identifier: GPL-3.0-only
// Widescreen for the stages. The toolkit's wide picture starts every line of a scroll screen further left in
// its map and runs it further right; the game draws only the 22 columns of a stage that a 4:3 picture shows
// (mm8.h). So when the picture is wider, the columns it shows besides are drawn here, the same way the game
// draws its own, into the part of the buffer the game leaves alone: to the right of its 22, and for those
// left of the camera's column at the buffer's right end, which is where a screen's page wraps round to.
//
// The camera stops where a 4:3 picture reaches the end of the stage, and a wide one would then show what is
// beyond the end at one side. The camera itself is left as the game works it out: a stage's own code waits for
// it to be at exact places. It is the picture that is drawn from somewhere else: a margin inside the limits the
// camera is heading for, and never more than a margin from the camera, so that all a 4:3 picture would show is
// in it. The two layers behind follow more slowly, so near the end of a stage they are not yet a margin inside
// their own ends: there they are held where the wide picture's edge is at the layer's end.
//
// And the game decides by the 4:3 picture what is near enough to exist and to be drawn: a sprite is drawn up to
// 32 dots outside it, most objects go 56 dots outside it, enemies come out 16 to 48 dots outside it, the player
// is kept 16 dots inside it and dies 8 dots left of it. All inside what a wide picture shows. So those distances
// are counted from the wide picture's sides. (Only the tests every object shares: an object with a test of its
// own keeps it.)
//
// The gauges are sprites at places in the 4:3 picture. Those at its left are drawn a margin further left and
// the boss's, at its right, a margin further right: as far from the wide picture's sides as they were from the
// 4:3 picture's. What the stage writes on the picture stays in the middle. So does READY, which is objects
// that take their place from the camera's: they take it from the picture's.
//
// With a 4:3 picture nothing here does anything: the game runs as it is.
#include "game.h"
#include "lift.h"
#include "mm8.h"
#include "parts.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>

namespace mm8 {

using satrecomp::Guest;

namespace {

    // How many frames ago the stage's layers were last drawn wide (a large number: not lately)
    int g_sinceWide = 1000;

    // Where the picture was drawn from the last time and the time before (x, in dots of the stage), and what was
    // known then. When the limits the camera is heading for change, where the picture belongs can jump: it is
    // then `g_behind` dots from there, and comes closer by kCatchUp dots a frame.
    constexpr int kCatchUp = 4;
    int g_shown = 0, g_shownBefore = 0, g_behind = 0;
    int g_camera = 0, g_leastTo = 0, g_mostTo = 0;
    // Whether this frame's place is settled already (DrawSprites comes before UpdateLayers)
    bool g_settled = false;

    // The dots a side that a wide picture shows beyond the 320 of the hardware's (0: the picture is 4:3). As the
    // toolkit counts them: so many of the VDP1's 352 a side, and in proportion for 320.
    int WideDots() {
        const float wider = satrecomp::PictureAspect() / (4.0f / 3.0f) - 1.0f;
        const int of352 = static_cast<int>(std::lround(352.0f * wider / 2.0f));
        return wider > 0.01f ? (of352 * 320 + 176) / 352 : 0;
    }

    int Word(Guest &guest, uint32_t address) {
        return static_cast<int16_t>(guest.Read16(address));
    }
    void AddWord(Guest &guest, uint32_t address, int by) {
        guest.Write16(address, static_cast<uint16_t>(guest.Read16(address) + by));
    }

    // Whether the stage's layers have been drawn wide lately: g_shown and the rest are of now
    bool Known() {
        return g_sinceWide <= 3;
    }

    // Whether the camera is within its limits, those of now or those it is heading for. One that is not is not
    // being kept by them: a screen that only uses the layers.
    bool Kept(Guest &guest) {
        const int x = Word(guest, kLayers + kLayerX);
        return x >= std::min(Word(guest, kLayers + kLayerMinXTo), Word(guest, kLayers + kLayerMinX)) &&
               x <= std::max(Word(guest, kLayers + kLayerMaxXTo), Word(guest, kLayers + kLayerMaxX));
    }

    // Where a wide picture belongs for where the camera is: a margin inside the limits the camera is heading
    // for (half way between them when they are closer together than two margins: a room the camera is locked
    // in), but no more than a margin from the camera. Where the camera is, when it is not kept by limits.
    int Belongs(Guest &guest, int margin) {
        const int x = Word(guest, kLayers + kLayerX);
        if (!Kept(guest)) {
            return x;
        }
        const int least = Word(guest, kLayers + kLayerMinXTo) + margin, most = Word(guest, kLayers + kLayerMaxXTo) - margin;
        return std::clamp(least <= most ? std::clamp(x, least, most) : (least + most) >> 1, x - margin, x + margin);
    }

    // Where the picture is drawn from, as far as is known before it is drawn
    int Picture(Guest &guest, int margin) {
        const int x = Word(guest, kLayers + kLayerX);
        return std::clamp(Belongs(guest, margin) + (Known() ? g_behind : 0), x - margin, x + margin);
    }

    // The left and right edges of what the picture shows of the stage that the player may be in: the wide
    // picture's, but where the camera's limits hold it (the end of the stage, a room it is locked in) theirs,
    // as with a 4:3 picture. Never inside the 4:3 picture's.
    int LeftEdge(Guest &guest, int margin) {
        const int x = Word(guest, kLayers + kLayerX);
        return std::min(x, std::max(Picture(guest, margin) - margin, Word(guest, kLayers + kLayerMinX)));
    }
    int RightEdge(Guest &guest, int margin) {
        const int x = Word(guest, kLayers + kLayerX);
        return std::max(x + 320, std::min(Picture(guest, margin) + 320 + margin, Word(guest, kLayers + kLayerMaxX) + 320));
    }

    // Whether a layer has nothing (screen 0) at x for the height of the picture from y
    bool Empty(Guest &guest, int which, int x, int y) {
        const uint32_t layout = kLayouts + static_cast<uint32_t>(which) * kLayoutSize;
        const auto column = static_cast<uint32_t>((x >> 8) & 31);
        return guest.Read8(layout + static_cast<uint32_t>((y >> 8) & 31) * 32 + column) == 0 &&
               guest.Read8(layout + static_cast<uint32_t>(((y + 239) >> 8) & 31) * 32 + column) == 0;
    }

    // Where layer 1 or 2 is drawn from when the picture is drawn from `shown` and not from the camera. The game's
    // routine for the layer says where it is for a camera (it writes nothing but the layer's record, which is
    // put back): the layer is moved by as much as that differs between the two. Then, where the layer would be
    // less than a margin from where it is with the camera at a limit, and what the wide picture would show
    // beyond is empty, it is held a margin from there.
    int LayerShown(Guest &guest, int margin, int which, uint32_t moves, int shown) {
        const uint32_t layer = kLayers + static_cast<uint32_t>(which) * kLayerSize;
        const int x = Word(guest, layer + kLayerX), y = Word(guest, layer + kLayerY);
        if (guest.Read8(layer + kLayerOn) == 0) {
            return x;
        }
        const uint32_t routine = guest.Read32(moves + guest.Read8(layer + kLayerMove) * 4u);
        uint8_t record[kLayerSize];
        for (uint32_t i = 0; i < kLayerSize; i++) {
            record[i] = guest.Read8(layer + i);
        }
        const uint16_t camera = guest.Read16(kLayers + kLayerX);
        const auto with = [&](int cameraX) {
            guest.Write16(kLayers + kLayerX, static_cast<uint16_t>(cameraX));
            guest.R(4) = layer;
            guest.Call(routine);
            const int at = Word(guest, layer + kLayerX);
            for (uint32_t i = 0; i < kLayerSize; i++) {
                guest.Write8(layer + i, record[i]);
            }
            return at;
        };
        const int now = with(static_cast<int16_t>(camera));
        const int then = x + with(shown) - now;
        const int least = x + with(Word(guest, kLayers + kLayerMinXTo)) - now;
        const int most = x + with(Word(guest, kLayers + kLayerMaxXTo)) - now;
        guest.Write16(kLayers + kLayerX, camera);
        if (most - least >= 2 * margin) {
            if (then < least + margin && Empty(guest, which, then - margin, y)) {
                return least + margin;
            }
            if (then > most - margin && Empty(guest, which, then + 319 + margin, y)) {
                return most - margin;
            }
        }
        return then;
    }

    // Whether an object is less than so many dots outside the picture: `across` beyond the wide picture's sides,
    // `up` above the top, and above the line `down` dots below the top
    bool Within(Guest &guest, uint32_t object, int margin, int across, int up, int down) {
        const int x = Word(guest, object + kObjectX) - Picture(guest, margin);
        const int y = Word(guest, object + kObjectY) - Word(guest, kLayers + kLayerY);
        return x > -across - margin && x < 320 + across + margin && y > -up && y < down;
    }

    // ComeOutIn, as the game calls it
    void ComeOutIn(Guest &guest, int left, int right, int top, int bottom) {
        guest.R(15) -= 8;
        guest.Write32(guest.R(15), 0);
        guest.Write32(guest.R(15) + 4, 0);
        guest.R(4) = static_cast<uint32_t>(left);
        guest.R(5) = static_cast<uint32_t>(right);
        guest.R(6) = static_cast<uint32_t>(top);
        guest.R(7) = static_cast<uint32_t>(bottom);
        guest.Call(kComeOutIn);
        guest.R(15) += 8;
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

namespace {

    // Settles where this frame's picture is drawn from (g_shown)
    void Settle(Guest &guest, int margin) {
        const int camera = Word(guest, kLayers + kLayerX);
        const int leastTo = Word(guest, kLayers + kLayerMinXTo), mostTo = Word(guest, kLayers + kLayerMaxXTo);
        const int belongs = Belongs(guest, margin);
        // (a camera that is suddenly somewhere else: a stage starting, the player back at a place)
        const bool again = !Known() || std::abs(camera - g_camera) > 64;
        if (again) {
            g_behind = 0;
        } else if (leastTo != g_leastTo || mostTo != g_mostTo) {
            g_behind = g_shown - belongs;
        }
        g_behind -= std::clamp(g_behind, -kCatchUp, kCatchUp);
        const int shown = std::clamp(belongs + g_behind, camera - margin, camera + margin);
        g_behind = shown - belongs;
        g_shownBefore = again ? shown : g_shown;
        g_shown = shown;
        g_camera = camera;
        g_leastTo = leastTo;
        g_mostTo = mostTo;
    }

} // namespace

// DrawSprites, when the picture is wide and it is the stage's main loop that calls: the sprites are placed by the
// camera the loop has just noted, so that is moved to where the picture is drawn from. Then the game's own
// routine runs.
bool DrawSpritesWide(Guest &guest) {
    const int margin = WideDots();
    if (margin == 0 || guest.PR() != kStageLoopAfterDrawSprites) {
        return false;
    }
    Settle(guest, margin);
    g_settled = true;
    if (guest.Read16(kPictureX) == guest.Read16(kLayers + kLayerX)) {
        guest.Write16(kPictureX, static_cast<uint16_t>(g_shown));
    }
    return false;
}

// UpdateLayers, when the picture is wide: the game's own, with each layer for the time where the picture is
// drawn from
bool UpdateLayersWide(Guest &guest) {
    const int margin = WideDots();
    if (margin == 0) {
        return false;
    }
    if (!g_settled) {
        Settle(guest, margin);
    }
    g_settled = false;
    const int shown = g_shown;

    const uint32_t moves[] = {0, kLayer1Moves, kLayer2Moves};
    uint16_t x[3];
    int at[3] = {shown, 0, 0};
    for (int which = 1; which < 3; which++) {
        at[which] = Kept(guest) ? LayerShown(guest, margin, which, moves[which], shown)
                                : Word(guest, kLayers + static_cast<uint32_t>(which) * kLayerSize + kLayerX);
    }
    for (uint32_t which = 0; which < 3; which++) {
        x[which] = guest.Read16(kLayers + which * kLayerSize + kLayerX);
        guest.Write16(kLayers + which * kLayerSize + kLayerX, static_cast<uint16_t>(at[which]));
    }
    guest.R(15) -= 4;
    guest.Write32(guest.R(15), guest.R(14));
    guest.Call(kUpdateLayers + 2);
    for (uint32_t which = 0; which < 3; which++) {
        guest.Write16(kLayers + which * kLayerSize + kLayerX, x[which]);
    }
    guest.Return();
    return true;
}

// DrawGauges, when the stage is drawn wide: the game's own steps, with an origin of its own for each gauge
bool DrawGaugesWide(Guest &guest) {
    const int margin = WideDots();
    // (a list nearly full: the gauges' routines leave things out by themselves, and there is no room for more)
    if (margin == 0 || !Known() || guest.Read16(kCommandCount) >= 0x3E0) {
        return false;
    }
    const auto origin = [&](int x) {
        const uint16_t count = guest.Read16(kCommandCount);
        guest.R(4) = count;
        guest.R(5) = static_cast<uint32_t>(x);
        guest.R(6) = 0;
        guest.Call(kLocalCoordinates);
        guest.Write16(kCommandCount, static_cast<uint16_t>(count + 1));
    };
    guest.Call(kBeginCommands);
    origin(0);
    guest.Call(kDrawMessages);
    if (guest.Read8(kStage + kStageCountGauge) != 0) {
        origin(-margin);
        guest.Call(kDrawCountGauge);
    }
    if (guest.Read32(kStage + kStageBoss) != 0) {
        origin(margin);
        guest.Call(kDrawBossGauge);
    }
    if (guest.Read8(kStage + kStageLifeGauge) != 0) {
        origin(-margin);
        guest.Call(kDrawLifeGauge);
    }
    if (guest.Read8(kStage + kStageWeaponGauge) != 0) {
        origin(-margin);
        guest.Call(kDrawWeaponGauge);
    }
    guest.R(4) = 5;
    guest.Call(kEndCommands);
    guest.Return();
    return true;
}

// ReadyBlock, when the stage is drawn wide and not from where the camera is (most stages start at their left
// end): the block's place in the picture counts from the picture that is shown, so READY is in its middle
bool ReadyBlockWide(Guest &guest) {
    const int margin = WideDots();
    if (margin == 0 || !Known()) {
        return false;
    }
    const uint16_t x = guest.Read16(kLayers + kLayerX);
    const int shown = Picture(guest, margin);
    if (shown == static_cast<int16_t>(x)) {
        return false;
    }
    guest.Write16(kLayers + kLayerX, static_cast<uint16_t>(shown));
    guest.R(15) -= 4; // (the routine's first instruction: it keeps r14)
    guest.Write32(guest.R(15), guest.R(14));
    guest.Call(kReadyBlock + 2);
    guest.Write16(kLayers + kLayerX, x);
    guest.Return();
    return true;
}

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
    const int x = Word(guest, layer + kLayerX), y = Word(guest, layer + kLayerY);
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

// KeepPlayerIn, when the picture is wide: the first part, with the edges of what the picture shows of the stage
// in place of the 4:3 picture's (never inside those: where the camera's limits hold it the edges are theirs, as
// they are with a 4:3 picture). The rest is the game's.
bool KeepPlayerInWide(Guest &guest) {
    const int margin = WideDots();
    if (margin == 0) {
        return false;
    }
    const uint32_t player = kPlayer, camera = kLayers;
    guest.R(15) -= 4;
    guest.Write32(guest.R(15), guest.R(14));
    const bool carried = guest.Read8(camera + kLayerMove) == 1;
    if (carried) {
        AddWord(guest, player + kPlayerX, Word(guest, camera + kLayerMoveX));
        AddWord(guest, player + kPlayerY, Word(guest, camera + kLayerMoveY));
    }
    if (guest.Read8(kStage + kStageSides) != 2) {
        const int left = LeftEdge(guest, margin), right = RightEdge(guest, margin);
        const int back = carried ? 4 : 8;
        if (const int in = static_cast<int16_t>(Word(guest, player + kPlayerX) - left - 16); in < 0) {
            AddWord(guest, player + kPlayerX, std::min(-in, back));
        }
        if (const int in = static_cast<int16_t>(right - 16 - Word(guest, player + kPlayerX)); in < 0) {
            AddWord(guest, player + kPlayerX, std::max(in, -8));
        }
    }
    guest.R(4) = player;
    guest.R(5) = camera;
    guest.R(7) = static_cast<uint32_t>(-8);
    guest.R(14) = kStage;
    guest.Call(kKeepPlayerInRest);
    guest.Return();
    return true;
}

// LeavePictureDead, when the picture is wide: the game's own, with the camera for the time at the left edge of
// what the picture shows
bool LeavePictureDeadWide(Guest &guest) {
    const int margin = WideDots();
    if (margin == 0) {
        return false;
    }
    const uint16_t x = guest.Read16(kLayers + kLayerX);
    guest.Write16(kLayers + kLayerX, static_cast<uint16_t>(LeftEdge(guest, margin)));
    guest.R(6) = kLayers;
    guest.Call(kLeavePictureDead + 2);
    guest.Write16(kLayers + kLayerX, x);
    guest.Return();
    return true;
}

// Near and NearBy, when the picture is wide
bool NearWide(Guest &guest) {
    const int margin = WideDots();
    if (margin == 0) {
        return false;
    }
    guest.R(0) = Within(guest, guest.R(4), margin, 56, 56, 0x128);
    guest.Return();
    return true;
}
bool NearByWide(Guest &guest) {
    const int margin = WideDots();
    if (margin == 0) {
        return false;
    }
    const int across = static_cast<int16_t>(guest.R(5)), down = static_cast<int16_t>(guest.R(6));
    guest.R(0) = Within(guest, guest.R(4), margin, across, down, 0xF0 + down);
    guest.Return();
    return true;
}

// DrawIfNear and DrawIfNearBy, when the picture is wide
bool DrawIfNearWide(Guest &guest) {
    const int margin = WideDots();
    if (margin == 0) {
        return false;
    }
    const uint32_t object = guest.R(4);
    const bool near = Within(guest, object, margin, 32, 32, 0x180 - 32);
    guest.Write8(object + kObjectDrawn, near);
    if (near) {
        guest.Call(kQueueSprite);
    }
    guest.Return();
    return true;
}
bool DrawIfNearByWide(Guest &guest) {
    const int margin = WideDots();
    if (margin == 0) {
        return false;
    }
    const uint32_t object = guest.R(4);
    const int by = static_cast<int16_t>(guest.R(5));
    const bool near = Within(guest, object, margin, by, by, 0x140 + by);
    guest.Write8(object + kObjectDrawn, near);
    if (near) {
        guest.Call(kQueueSprite);
    }
    guest.Return();
    return true;
}

// ComeOutAsCameraMoves and ComeOutAll, when the picture is wide: the strips at the sides are a margin further
// out, and the others a margin longer at both ends. Across, it is the picture that has moved or not (it stays
// where it is while the camera goes the last margin to the end of a stage).
bool ComeOutAsCameraMovesWide(Guest &guest) {
    const int margin = WideDots();
    if (margin == 0) {
        return false;
    }
    const int x = Known() ? g_shown : Belongs(guest, margin), wasX = Known() ? g_shownBefore : x;
    const int y = Word(guest, kLayers + kLayerY), wasY = Word(guest, kLayers + kLayerWasY);
    if (x > wasX) {
        ComeOutIn(guest, x + 0x150 + margin, x + 0x170 + margin, y - 48, y + 0x120);
    } else if (x < wasX) {
        ComeOutIn(guest, x - 48 - margin, x - 16 - margin, y - 48, y + 0x120);
    }
    if (y > wasY) {
        ComeOutIn(guest, x - 48 - margin, x + 0x170 + margin, y + 0x100, y + 0x120);
    } else if (y < wasY) {
        ComeOutIn(guest, x - 48 - margin, x + 0x170 + margin, y - 48, y - 16);
    }
    guest.Return();
    return true;
}
bool ComeOutAllWide(Guest &guest) {
    const int margin = WideDots();
    if (margin == 0) {
        return false;
    }
    const int x = Belongs(guest, margin), y = Word(guest, kLayers + kLayerY);
    ComeOutIn(guest, x - 48 - margin, x + 0x170 + margin, y - 48, y + 0x120);
    guest.Return();
    return true;
}

// Whether the frame about to run is one of a stage drawn wide (the toolkit shows such a frame beyond the
// hardware's picture; any other screen of the game keeps to it, with black at the sides)
bool WideScene() {
    return g_sinceWide <= 2;
}

void AfterFrame() {
    g_sinceWide = std::min(g_sinceWide + 1, 1000);
}

void RegisterWidescreen() {
    using namespace satrecomp;
    static const Lift lifts[] = {
        {"DrawSprites", mm8::kDrawSprites, mm8::kDrawSpritesSize, mm8::kDrawSpritesHash, mm8::DrawSpritesWide},
        {"UpdateLayers", mm8::kUpdateLayers, mm8::kUpdateLayersSize, mm8::kUpdateLayersHash, mm8::UpdateLayersWide},
        {"DrawGauges", mm8::kDrawGauges, mm8::kDrawGaugesSize, mm8::kDrawGaugesHash, mm8::DrawGaugesWide},
        {"ReadyBlock", mm8::kReadyBlock, mm8::kReadyBlockSize, mm8::kReadyBlockHash, mm8::ReadyBlockWide},
        {"DrawWindow", mm8::kDrawWindow, mm8::kDrawWindowSize, mm8::kDrawWindowHash, mm8::DrawWindowWide},
        {"KeepPlayerIn", mm8::kKeepPlayerIn, mm8::kKeepPlayerInSize, mm8::kKeepPlayerInHash, mm8::KeepPlayerInWide},
        {"LeavePictureDead", mm8::kLeavePictureDead, mm8::kLeavePictureDeadSize, mm8::kLeavePictureDeadHash, mm8::LeavePictureDeadWide},
        {"Near", mm8::kNear, mm8::kNearSize, mm8::kNearHash, mm8::NearWide},
        {"NearBy", mm8::kNearBy, mm8::kNearBySize, mm8::kNearByHash, mm8::NearByWide},
        {"DrawIfNear", mm8::kDrawIfNear, mm8::kDrawIfNearSize, mm8::kDrawIfNearHash, mm8::DrawIfNearWide},
        {"DrawIfNearBy", mm8::kDrawIfNearBy, mm8::kDrawIfNearBySize, mm8::kDrawIfNearByHash, mm8::DrawIfNearByWide},
        {"ComeOutAsCameraMoves", mm8::kComeOutAsCameraMoves, mm8::kComeOutAsCameraMovesSize, mm8::kComeOutAsCameraMovesHash, mm8::ComeOutAsCameraMovesWide},
        {"ComeOutAll", mm8::kComeOutAll, mm8::kComeOutAllSize, mm8::kComeOutAllHash, mm8::ComeOutAllWide},
    };
    RegisterLifts(lifts, std::size(lifts));
    Game &game = TheGame();
    game.wideScene = mm8::WideScene;
    game.frame = mm8::AfterFrame;
}

} // namespace mm8
