#pragma once

#include "utils/Types.h"

namespace bro {

class Arena;
class ParticleSystem;

struct Projectile {
    bool active = false;
    ProjectileKind kind = ProjectileKind::Bullet;
    Vector2 pos{};
    Vector2 vel{};
    float radius = 3.f;
    float damage = 8.f;
    float life = 1.f;
    int owner = 0;
    int tileDamage = 0;
    float gravity = 0.f;
    float explodeRadius = 0.f;
    float explodeDamage = 0.f;
    Color color{255, 220, 80, 255};
};

struct Explosion {
    Vector2 pos{};
    float radius = 0.f;
    float damage = 0.f;
    int owner = 0;
    float knock = 0.f;
};

class ProjectilePool {
public:
    void Clear();
    void Spawn(const Projectile& projectile);

    // Integrates motion, tile hits, and grenade fuses.
    // Bullet impacts that break crates are applied here. Grenade blasts are
    // returned so combat can damage bros and tiles together.
    int Update(float dt, Arena& arena, ParticleSystem& particles, Explosion* out, int maxOut);

    void Draw() const;

    Projectile* Items() { return items; }
    const Projectile* Items() const { return items; }
    int Capacity() const { return kMaxProjectiles; }

private:
    Projectile items[kMaxProjectiles];
    int cursor = 0;
};

}  // namespace bro
