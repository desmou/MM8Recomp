// SPDX-License-Identifier: GPL-3.0-only
// Rumble: the gamepad shakes when Mega Man is hurt or loses a life, when a boss is hit or beaten, when an enemy
// is destroyed and when a fully charged shot is fired.
//
//   Boss beaten          strong, 1.2 s        Mega Man loses a life   strong, 0.6 s
//   Mega Man hurt        medium, 0.15-0.25 s, more for a harder hit
//   Full charged shot    light, 0.1 s         Boss hit, enemy destroyed   a tap of the small motor
//
// The Saturn's pad had no motor, so the game never asks for this. Two moments are caught as the game's code
// meets them: an object destroyed by a shot (DamageObject returns kObjectDestroyed: one tap at most every
// kTapFrames, so that a room cleared at once does not buzz), and the full-charged shot's sound (PlaySound,
// from the shot's own code). The rest is read from the game's memory once a frame. The player's life and the boss's are both the byte at +0x47 of their records (the player's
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
    constexpr uint64_t kTapFrames = 6;   // (100 ms)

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
    uint64_t g_frames = 0, g_lastTap = 0; // (frames run, not counting those run ahead; the last enemy's tap)
    void (*g_frameBefore)() = nullptr;

    bool InPlay() {
        return Byte(kStage + kStageLifeGauge) != 0 && Byte(kPlayer + kPlayerState) == kPlayerInPlay;
    }

    // DamageObject: the game's own, and a tap when it destroys what it hit
    bool DamageObjectRumble(satrecomp::Guest &guest) {
        guest.R(15) -= 4; // (its first instruction: it keeps r14)
        guest.Write32(guest.R(15), guest.R(14));
        guest.Call(kDamageObject + 2);
        if (guest.R(0) == kObjectDestroyed && !satrecomp::RunningAhead() && InPlay() && g_frames - g_lastTap >= kTapFrames) {
            g_lastTap = g_frames;
            satrecomp::Rumble(0, 0.0f, 0.3f, 50);
        }
        guest.Return();
        return true;
    }

    // PlaySound: nothing changed; the full-charged shot's sound is the moment it is fired
    bool PlaySoundRumble(satrecomp::Guest &guest) {
        if ((guest.PR() == kFullShotSound || guest.PR() == kFullShotSound2) && InPlay()) {
            satrecomp::Rumble(0, 0.3f, 0.2f, 100);
        }
        return false;
    }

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
        g_frames++;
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
            satrecomp::Rumble(0, 1.0f, 0.7f, 600);
            return;
        }
        if (now.state == kPlayerInPlay && now.life < was.life) {
            // Hurt: more for a harder hit (1 to 8 of the gauge's 40, and more counted as 8)
            const float part = static_cast<float>(std::min(was.life - now.life, 8) - 1) / 7.0f;
            satrecomp::Rumble(0, 0.5f + 0.3f * part, 0.35f, 150 + static_cast<int>(100.0f * part));
        }
        if (now.boss != 0 && now.boss == was.boss && now.bossLife < was.bossLife && now.state == kPlayerInPlay) {
            if (now.bossLife == 0) {
                satrecomp::Rumble(0, 1.0f, 0.8f, 1200); // (beaten)
            } else {
                satrecomp::Rumble(0, 0.0f, 0.25f, 60); // (hit: a tap of the small motor)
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
    using namespace satrecomp;
    static const Lift lifts[] = {
        {"DamageObject", kDamageObject, kDamageObjectSize, kDamageObjectHash, DamageObjectRumble},
        {"PlaySound", kPlaySound, kPlaySoundSize, kPlaySoundHash, PlaySoundRumble},
    };
    RegisterLifts(lifts, std::size(lifts));
    Game &game = TheGame();
    game.rumble = "The gamepad shakes when Mega Man is hurt and harder when he loses a life, lightly when he fires a fully "
                  "charged shot, with a tap when a shot destroys an enemy or hits a boss, and long when a boss is beaten. "
                  "The Saturn's pad had no motor: this is added. For a gamepad that can rumble; on until turned off here.";
    g_frameBefore = game.frame;
    game.frame = AfterFrame;
}

} // namespace mm8
