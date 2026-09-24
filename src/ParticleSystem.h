#pragma once

// Fixed-size particle pool plus a few shockwave rings and floating combat text.
// Spawning never allocates. When the pool is full the oldest particle is reused.

#include "utils/Types.h"

namespace bro {

class ParticleSystem {
public:
    void Clear();
    void Update(float dt);
    void Draw() const;
    void DrawFloaters() const;

    void Spawn(Vector2 pos, Vector2 vel, Color color, float life, float size,
               float gravity, float drag, bool square);
    void Burst(Vector2 pos, int count, float speed, Color color, float life,
               float size, float gravity, bool square);
    void Smoke(Vector2 pos);
    void Blood(Vector2 pos, Vector2 dir, int count);
    void Explosion(Vector2 pos);
    void Muzzle(Vector2 pos, Color color);
    void Debris(Vector2 pos, Color color);
    void Dust(Vector2 feet);
    void Shockwave(Vector2 pos, float radius, Color color);
    void FloatText(Vector2 pos, const char* text, Color color);
    void DamageNumber(Vector2 pos, int amount, Color color);

private:
    struct Particle {
        bool active = false;
        bool square = false;
        Vector2 pos{};
        Vector2 vel{};
        Color color{255, 255, 255, 255};
        float life = 0.f;
        float maxLife = 0.f;
        float size = 2.f;
        float gravity = 0.f;
        float drag = 0.f;
        float spin = 0.f;
        float angle = 0.f;
    };

    struct Floater {
        bool active = false;
        Vector2 pos{};
        float life = 0.f;
        float maxLife = 0.f;
        Color color{255, 255, 255, 255};
        char text[16]{};
    };

    struct Ring {
        bool active = false;
        Vector2 pos{};
        float life = 0.f;
        float maxLife = 0.f;
        float radius = 10.f;
        Color color{255, 255, 255, 255};
    };

    Particle particles[kMaxParticles];
    int cursor = 0;
    Floater floaters[kMaxFloaters];
    int floaterCursor = 0;
    Ring rings[kMaxRings];
    int ringCursor = 0;
};

}  // namespace bro
