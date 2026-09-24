#include "ParticleSystem.h"

#include <cstdio>

namespace bro {

void ParticleSystem::Clear() {
    for (auto& p : particles) p.active = false;
    for (auto& f : floaters) f.active = false;
    for (auto& r : rings) r.active = false;
    cursor = 0;
    floaterCursor = 0;
    ringCursor = 0;
}

void ParticleSystem::Spawn(Vector2 pos, Vector2 vel, Color color, float life, float size,
                           float gravity, float drag, bool square) {
    Particle& p = particles[cursor];
    cursor = (cursor + 1) % kMaxParticles;
    p.active = true;
    p.square = square;
    p.pos = pos;
    p.vel = vel;
    p.color = color;
    p.life = life;
    p.maxLife = life;
    p.size = size;
    p.gravity = gravity;
    p.drag = drag;
    p.spin = RandRange(-240.f, 240.f);
    p.angle = RandRange(0.f, 360.f);
}

void ParticleSystem::Burst(Vector2 pos, int count, float speed, Color color, float life,
                           float size, float gravity, bool square) {
    for (int i = 0; i < count; ++i) {
        float angle = RandRange(0.f, 6.2831853f);
        float mag = speed * RandRange(0.45f, 1.f);
        Vector2 vel{cosf(angle) * mag, sinf(angle) * mag};
        Color c = color;
        int jitter = RandInt(-18, 18);
        c.r = static_cast<unsigned char>(Clampf(static_cast<float>(c.r) + jitter, 0.f, 255.f));
        c.g = static_cast<unsigned char>(Clampf(static_cast<float>(c.g) + jitter, 0.f, 255.f));
        Spawn(pos, vel, c, life * RandRange(0.7f, 1.15f), size * RandRange(0.7f, 1.3f),
              gravity, 1.4f, square);
    }
}

void ParticleSystem::Smoke(Vector2 pos) {
    for (int i = 0; i < 10; ++i) {
        Vector2 vel{RandRange(-36.f, 36.f), RandRange(-70.f, -12.f)};
        Color c = RGBA(180, 180, 186, static_cast<unsigned char>(RandInt(90, 150)));
        Spawn(pos, vel, c, RandRange(0.45f, 0.85f), RandRange(5.f, 11.f), -18.f, 2.2f, false);
    }
}

void ParticleSystem::Blood(Vector2 pos, Vector2 dir, int count) {
    Vector2 base = Norm(dir);
    if (base.x == 0.f && base.y == 0.f) {
        base = V2(RandRange(-1.f, 1.f), -0.4f);
    }
    for (int i = 0; i < count; ++i) {
        Vector2 spread{base.x + RandRange(-0.8f, 0.8f), base.y + RandRange(-0.6f, 0.35f)};
        float mag = RandRange(80.f, 280.f);
        Color c = (i & 1) ? RGBA(176, 16, 24) : RGBA(120, 8, 16);
        Spawn(pos, Scale(spread, mag), c, RandRange(0.35f, 0.7f), RandRange(2.2f, 4.2f),
              1100.f, 0.6f, true);
    }
    // A short-lived puddle so kills read even after the spray falls.
    Spawn(V2(pos.x, pos.y + 8.f), V2(0.f, 0.f), RGBA(110, 8, 14, 180), 2.4f, 8.f, 0.f, 0.f, true);
}

void ParticleSystem::Explosion(Vector2 pos) {
    Burst(pos, 36, 320.f, RGBA(255, 150, 40), 0.42f, 5.f, 220.f, true);
    Burst(pos, 16, 180.f, RGBA(255, 230, 140), 0.28f, 3.5f, 40.f, false);
    Burst(pos, 14, 70.f, RGBA(90, 90, 96, 160), 0.7f, 8.f, -24.f, false);
    Shockwave(pos, 108.f, RGBA(255, 200, 120));
}

void ParticleSystem::Muzzle(Vector2 pos, Color color) {
    Burst(pos, 5, 70.f, color, 0.06f, 3.f, 0.f, false);
    Spawn(pos, V2(0.f, 0.f), RGBA(255, 255, 220), 0.04f, 7.f, 0.f, 0.f, false);
}

void ParticleSystem::Debris(Vector2 pos, Color color) {
    Burst(pos, 8, 160.f, color, 0.55f, 4.f, 900.f, true);
    Burst(pos, 4, 60.f, RGBA(80, 80, 80, 140), 0.4f, 3.f, -10.f, false);
}

void ParticleSystem::Dust(Vector2 feet) {
    for (int i = 0; i < 4; ++i) {
        Spawn(feet, V2(RandRange(-40.f, 40.f), RandRange(-30.f, -8.f)),
              RGBA(180, 160, 130, 140), 0.28f, RandRange(2.f, 3.5f), 40.f, 2.f, false);
    }
}

void ParticleSystem::Shockwave(Vector2 pos, float radius, Color color) {
    Ring& ring = rings[ringCursor];
    ringCursor = (ringCursor + 1) % kMaxRings;
    ring.active = true;
    ring.pos = pos;
    ring.life = 0.28f;
    ring.maxLife = 0.28f;
    ring.radius = radius;
    ring.color = color;
}

void ParticleSystem::FloatText(Vector2 pos, const char* text, Color color) {
    Floater& floater = floaters[floaterCursor];
    floaterCursor = (floaterCursor + 1) % kMaxFloaters;
    floater.active = true;
    floater.pos = pos;
    floater.life = 0.7f;
    floater.maxLife = 0.7f;
    floater.color = color;
    std::snprintf(floater.text, sizeof(floater.text), "%s", text);
}

void ParticleSystem::DamageNumber(Vector2 pos, int amount, Color color) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d", amount);
    FloatText(V2(pos.x + RandRange(-6.f, 6.f), pos.y - 10.f), buf, color);
}

void ParticleSystem::Update(float dt) {
    for (auto& p : particles) {
        if (!p.active) {
            continue;
        }
        p.life -= dt;
        if (p.life <= 0.f) {
            p.active = false;
            continue;
        }
        p.vel.y += p.gravity * dt;
        float damp = 1.f / (1.f + p.drag * dt);
        p.vel.x *= damp;
        p.vel.y *= damp;
        p.pos = Add(p.pos, Scale(p.vel, dt));
        p.angle += p.spin * dt;
    }
    for (auto& f : floaters) {
        if (!f.active) continue;
        f.life -= dt;
        f.pos.y -= 36.f * dt;
        if (f.life <= 0.f) f.active = false;
    }
    for (auto& r : rings) {
        if (!r.active) continue;
        r.life -= dt;
        if (r.life <= 0.f) r.active = false;
    }
}

void ParticleSystem::Draw() const {
    for (const auto& p : particles) {
        if (!p.active || p.maxLife <= 0.f) {
            continue;
        }
        float t = Clampf(p.life / p.maxLife, 0.f, 1.f);
        Color c = p.color;
        c.a = static_cast<unsigned char>(static_cast<float>(p.color.a) * t);
        float size = p.size * (p.square ? (0.6f + 0.4f * t) : (0.4f + 0.6f * t));
        if (p.square) {
            DrawRectanglePro(Rectangle{p.pos.x, p.pos.y, size, size},
                             V2(size * 0.5f, size * 0.5f), p.angle, c);
        } else {
            DrawCircleV(p.pos, size * 0.5f, c);
        }
    }
    for (const auto& r : rings) {
        if (!r.active || r.maxLife <= 0.f) {
            continue;
        }
        float t = 1.f - Clampf(r.life / r.maxLife, 0.f, 1.f);
        float radius = r.radius * (0.25f + 0.75f * t);
        Color c = r.color;
        c.a = static_cast<unsigned char>(180.f * (1.f - t));
        DrawRing(r.pos, radius - 3.f, radius, 0.f, 360.f, 28, c);
    }
}

void ParticleSystem::DrawFloaters() const {
    for (const auto& f : floaters) {
        if (!f.active || f.maxLife <= 0.f) {
            continue;
        }
        float t = Clampf(f.life / f.maxLife, 0.f, 1.f);
        Color c = f.color;
        c.a = static_cast<unsigned char>(255.f * t);
        DrawText(f.text, static_cast<int>(f.pos.x), static_cast<int>(f.pos.y), 80, c);
    }
}

}  // namespace bro
