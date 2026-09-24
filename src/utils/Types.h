#pragma once

// Shared constants, ids, and small math helpers.
// Gameplay numbers that define a bro live in entities/CharacterData.h.

#include "raylib.h"

#include <cmath>
#include <cstdint>

namespace bro {

constexpr int kKillsToWin = 5;
constexpr float kTileSize = 32.f;
constexpr float kGravity = 1550.f;
constexpr float kMaxFall = 900.f;
constexpr int kMaxProjectiles = 160;
constexpr int kMaxParticles = 1400;
constexpr int kMaxFloaters = 32;
constexpr int kMaxRings = 12;
constexpr int kMaxExplosions = 24;

enum class GameState {
    Menu,
    CharacterSelect,
    Playing,
    RoundOver,
    MatchOver
};

enum class CharacterId {
    Rambo = 0,
    Terminator,
    Ninja,
    Count
};

enum class SpecialKind {
    Grenade,
    RocketPunch,
    SmokeDash
};

enum class ProjectileKind {
    Bullet,
    Pellet,
    Star,
    Grenade
};

enum class TileType : unsigned char {
    Empty = 0,
    Solid,     // Indestructible metal.
    Crate,     // Breaks under explosions and heavy weapons.
    Platform   // One-way: land from above, jump through from below.
};

enum class Sfx {
    Shoot,
    Shotgun,
    Star,
    Explosion,
    Hit,
    Jump,
    Death,
    Victory,
    Ui,
    Punch,
    Dash,
    Land,
    Count
};

inline Color RGBA(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255) {
    Color c;
    c.r = r;
    c.g = g;
    c.b = b;
    c.a = a;
    return c;
}

inline float Clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? v : hi);
}

inline float Lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

inline float MoveToward(float current, float target, float maxDelta) {
    float delta = target - current;
    if (fabsf(delta) <= maxDelta) {
        return target;
    }
    return current + (delta > 0.f ? maxDelta : -maxDelta);
}

inline float Len(Vector2 v) {
    return sqrtf(v.x * v.x + v.y * v.y);
}

inline Vector2 V2(float x, float y) {
    Vector2 v;
    v.x = x;
    v.y = y;
    return v;
}

inline Vector2 Add(Vector2 a, Vector2 b) { return V2(a.x + b.x, a.y + b.y); }
inline Vector2 Sub(Vector2 a, Vector2 b) { return V2(a.x - b.x, a.y - b.y); }
inline Vector2 Scale(Vector2 v, float s) { return V2(v.x * s, v.y * s); }

inline Vector2 Norm(Vector2 v) {
    float length = Len(v);
    if (length < 0.0001f) {
        return V2(0.f, 0.f);
    }
    return V2(v.x / length, v.y / length);
}

// Tiny xorshift used for juice (spread, particles, shake). Not gameplay RNG
// that needs to be saved.
inline float Rand01() {
    static uint32_t state = 0xC0FFEEu;
    state = state * 1664525u + 1013904223u;
    return (state >> 8) * (1.f / 16777216.f);
}

inline float RandRange(float lo, float hi) {
    return lo + (hi - lo) * Rand01();
}

inline int RandInt(int lo, int hi) {
    if (hi <= lo) {
        return lo;
    }
    int v = lo + static_cast<int>(Rand01() * static_cast<float>(hi - lo + 1));
    return v > hi ? hi : v;
}

}  // namespace bro
