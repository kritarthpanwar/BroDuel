#pragma once

#include "entities/CharacterData.h"
#include "utils/Types.h"

namespace bro {

class Arena;
class ParticleSystem;
class AudioBank;
struct PlayerInput;

// A bro is a single game object: body, weapon timers, and the small amount of
// state specials need (lunge). Combat and rendering reach in for the data;
// movement stays here so gravity, coyote time, and jump buffering live together.
class Player {
public:
    int index = 0;
    CharacterId character = CharacterId::Rambo;
    Vector2 pos{};
    Vector2 vel{};
    float facing = 1.f;
    float currentHeight = 48.f;
    float health = 100.f;
    int kills = 0;
    bool alive = true;
    bool onGround = false;
    bool onPlatform = false;
    bool crouching = false;
    float fireCooldown = 0.f;
    float specialCooldown = 0.f;
    float invuln = 0.f;
    float flash = 0.f;
    float respawnTimer = 0.f;
    float coyote = 0.f;
    float jumpBuffer = 0.f;
    float dropGrace = 0.f;
    float crouchHold = 0.f;
    float squash = 1.f;
    float anim = 0.f;
    float lungeTimer = 0.f;
    float lungeDir = 1.f;
    float muzzle = 0.f;
    bool punchHit = false;
    bool wasOnGround = false;

    const CharacterDef& Def() const;
    Rectangle Hitbox() const;
    Vector2 Center() const;
    Vector2 Feet() const;
    Vector2 MuzzlePos() const;

    bool CanFire() const;
    bool CanSpecial() const;
    void ConsumeFire();
    void ConsumeSpecial();

    void Assign(CharacterId id);
    void Respawn(Vector2 topLeft, bool opening);
    void OnKilled();
    void StartPunch();

    void UpdateMovement(float dt, const PlayerInput& input, const Arena& arena,
                        ParticleSystem& particles, AudioBank& audio);
    void Draw() const;
};

// badge: 0 = P1 outline, 1 = P2 outline, -1 = no player badge (previews).
void DrawBro(CharacterId id, Vector2 feet, float facing, float anim, bool crouch,
             bool flash, float alpha, float squash, int badge, bool punching, float scale);

}  // namespace bro
