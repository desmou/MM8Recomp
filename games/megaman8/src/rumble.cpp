// SPDX-License-Identifier: GPL-3.0-only
// Rumble: the gamepad shakes when Mega Man is hurt or loses a life, and when a boss is hit or beaten.
//
// The Saturn's pad had no motor, so the game never asks for this; it is read from the game's memory once a
// frame instead. The player's life and the boss's are both the byte at +0x47 of their records (the player's
// at kPlayer, the boss's at the address kStage holds while the boss's gauge is shown: DrawBossGauge reads it
// there), and the player's state byte says when a life is lost. Only what goes down counts: a gauge filling
// (a stage or a fight starting, an energy pellet) shakes nothing.
//
// Watched only while the player's life gauge is shown, in this frame and the one before, so that the title,
// the menus and the movies (where those bytes may hold anything) shake nothing; and started again whenever a
// save state is loaded, so that loading one is not taken for a hit.
#include <algorithm>

#include "game.h"
#include "lift.h"
#include "mm8.h"
#include "parts.h"

namespace mm8 {

namespace {
    constexpr uint32_t kLife = 0x47;   // byte, in the player's record and the boss's
    constexpr uint8_t kPlayerLosing = 3; // kPlayerState: losing a life

    uint8_t Byte(uint32_t address) {
        const uint8_t *p = satrecomp::Ram(address);
        return p ? *p : 0;
    }

    struct Seen {
        bool watching = false; // (the frame before was one to watch: what follows is that frame's)
        uint8_t state = 0, life = 0;
        uint32_t boss = 0;
        uint8_t bossLife = 0;
    };
    Seen g_seen;
    uint64_t g_loads = 0;
    void (*g_frameBefore)() = nullptr;

    void Watch() {
        Seen now;
        now.watching = satrecomp::FeatureSetting("rumble") == 0 && !satrecomp::RunningAhead() && Byte(kStage + kStageLifeGauge) != 0;
        now.state = Byte(kPlayer + kPlayerState);
        now.life = Byte(kPlayer + kLife);
        now.boss = satrecomp::Ram32(kStage + kStageBoss);
        now.bossLife = now.boss ? Byte(now.boss + kLife) : 0;
        if (satrecomp::RunningAhead()) {
            return; // (frames that will be taken back: the next real frame is compared with the last real one)
        }
        const uint64_t loads = satrecomp::StateLoads();
        const Seen was = g_seen;
        g_seen = now;
        if (loads != g_loads) {
            g_loads = loads;
            return;
        }
        if (!now.watching || !was.watching) {
            return;
        }
        // Losing a life: the strongest, and nothing else this frame
        if (now.state == kPlayerLosing && was.state == kPlayerInPlay) {
            satrecomp::Rumble(0, 1.0f, 0.7f, 650);
            return;
        }
        if (now.state == kPlayerInPlay && now.life < was.life) {
            // Hurt: more for a harder hit
            const int lost = was.life - now.life;
            const float low = std::min(0.45f + 0.06f * static_cast<float>(lost), 1.0f);
            satrecomp::Rumble(0, low, 0.4f, 220 + 15 * std::min(lost, 10));
        }
        if (now.boss != 0 && now.boss == was.boss && now.bossLife < was.bossLife && now.state == kPlayerInPlay) {
            if (now.bossLife == 0) {
                satrecomp::Rumble(0, 0.9f, 0.9f, 900); // (beaten)
            } else {
                satrecomp::Rumble(0, 0.0f, 0.35f, 90); // (hit: a short buzz of the small motor)
            }
        }
    }

    void AfterFrame() {
        if (g_frameBefore) {
            g_frameBefore();
        }
        Watch();
    }
} // namespace

void RegisterRumble() {
    satrecomp::Game &game = satrecomp::TheGame();
    game.rumble = "The gamepad shakes when Mega Man is hurt and harder when he loses a life, briefly when a boss is hit, and "
                  "long when one is beaten. The Saturn's pad had no motor: this is added. For a gamepad that can rumble; on until turned off here.";
    g_frameBefore = game.frame;
    game.frame = AfterFrame;
}

} // namespace mm8
