#pragma once

// Combat pipeline, run after movement:
//   1. TickAttacks reads fire/special input and spawns projectiles or starts a lunge/dash.
//   2. SimulateHazards moves projectiles (via ProjectilePool), applies hits,
//      explosions, rocket-punch overlaps, and the pit kill plane.
// Deaths mutate kills immediately. The returned events tell Game whether to
// show a round banner, a trade, or end the match.

#include "Arena.h"
#include "CameraController.h"
#include "ParticleSystem.h"
#include "Player.h"
#include "Projectile.h"
#include "systems/Input.h"
#include "utils/AudioBank.h"

namespace bro {

struct CombatEvents {
    bool scored = false;
    bool doubleKo = false;
    bool traded = false;
    bool ringOut = false;
    int deaths = 0;
    int winner = -1;
    int scorer = -1;
    int victim = -1;
};

void TickAttacks(Player players[2], const PlayerInput inputs[2], ProjectilePool& projectiles,
                 Arena& arena, ParticleSystem& particles, CameraController& camera,
                 AudioBank& audio, bool attacksEnabled);

CombatEvents SimulateHazards(float dt, Player players[2], ProjectilePool& projectiles, Arena& arena,
                             ParticleSystem& particles, CameraController& camera, AudioBank& audio,
                             float& hitStop, float& screenFlash);

}  // namespace bro
