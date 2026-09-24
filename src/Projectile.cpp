#include "Projectile.h"

#include "Arena.h"
#include "ParticleSystem.h"

namespace bro {

namespace {

void PushExplosion(Explosion* out, int& count, int maxOut, const Projectile& grenade) {
    if (count >= maxOut) {
        return;
    }
    Explosion& boom = out[count++];
    boom.pos = grenade.pos;
    boom.radius = grenade.explodeRadius;
    boom.damage = grenade.explodeDamage;
    boom.owner = grenade.owner;
    boom.knock = 460.f;
}

}  // namespace

void ProjectilePool::Clear() {
    for (auto& item : items) {
        item.active = false;
    }
    cursor = 0;
}

void ProjectilePool::Spawn(const Projectile& projectile) {
    Projectile& slot = items[cursor];
    cursor = (cursor + 1) % kMaxProjectiles;
    slot = projectile;
    slot.active = true;
}

int ProjectilePool::Update(float dt, Arena& arena, ParticleSystem& particles,
                           Explosion* out, int maxOut) {
    int explosions = 0;
    for (auto& p : items) {
        if (!p.active) {
            continue;
        }

        // Substep so fast rifle rounds cannot skip a 32px tile on a long frame.
        float speed = Len(p.vel) + fabsf(p.gravity) * dt;
        int steps = static_cast<int>(speed * dt / 10.f) + 1;
        if (steps > 6) {
            steps = 6;
        }
        float h = dt / static_cast<float>(steps);

        for (int s = 0; s < steps && p.active; ++s) {
            p.life -= h;
            if (p.kind == ProjectileKind::Grenade) {
                p.vel.y += p.gravity * h;
                if (p.vel.y > kMaxFall) {
                    p.vel.y = kMaxFall;
                }
                float nextX = p.pos.x + p.vel.x * h;
                if (arena.CircleHit(V2(nextX, p.pos.y), p.radius).hit) {
                    p.vel.x *= -0.52f;
                } else {
                    p.pos.x = nextX;
                }
                float nextY = p.pos.y + p.vel.y * h;
                if (arena.CircleHit(V2(p.pos.x, nextY), p.radius).hit) {
                    p.vel.y *= -0.38f;
                    p.vel.x *= 0.86f;
                    if (fabsf(p.vel.y) < 50.f) {
                        p.vel.y = 0.f;
                    }
                } else {
                    p.pos.y = nextY;
                }
                if (p.life <= 0.f || p.pos.y > arena.PixelHeight() + 48.f) {
                    PushExplosion(out, explosions, maxOut, p);
                    p.active = false;
                }
            } else {
                p.pos = Add(p.pos, Scale(p.vel, h));
                TileHit hit = arena.CircleHit(p.pos, p.radius);
                if (hit.hit) {
                    particles.Muzzle(p.pos, RGBA(255, 200, 120));
                    if (p.tileDamage > 0 && hit.destructible) {
                        arena.DamageTile(hit.x, hit.y, p.tileDamage, particles);
                    }
                    p.active = false;
                    break;
                }
                if (p.life <= 0.f) {
                    p.active = false;
                }
            }
        }
    }
    return explosions;
}

void ProjectilePool::Draw() const {
    for (const auto& p : items) {
        if (!p.active) {
            continue;
        }
        if (p.kind == ProjectileKind::Grenade) {
            bool blink = p.life < 0.28f && (static_cast<int>(p.life * 24.f) & 1);
            DrawCircleV(p.pos, p.radius + 1.f, blink ? RGBA(255, 80, 40) : p.color);
            DrawCircleV(V2(p.pos.x - 1.5f, p.pos.y - 1.5f), 1.6f, RGBA(255, 255, 255, 180));
            continue;
        }
        if (p.kind == ProjectileKind::Star) {
            float r = p.radius + 2.f;
            DrawLineEx(V2(p.pos.x - r, p.pos.y), V2(p.pos.x + r, p.pos.y), 2.f, p.color);
            DrawLineEx(V2(p.pos.x, p.pos.y - r), V2(p.pos.x, p.pos.y + r), 2.f, p.color);
            DrawLineEx(V2(p.pos.x - r * 0.7f, p.pos.y - r * 0.7f),
                       V2(p.pos.x + r * 0.7f, p.pos.y + r * 0.7f), 2.f, RGBA(255, 255, 255));
            DrawLineEx(V2(p.pos.x - r * 0.7f, p.pos.y + r * 0.7f),
                       V2(p.pos.x + r * 0.7f, p.pos.y - r * 0.7f), 2.f, RGBA(255, 255, 255));
            continue;
        }
        Vector2 tail = Sub(p.pos, Scale(Norm(p.vel), p.kind == ProjectileKind::Pellet ? 8.f : 14.f));
        DrawLineEx(tail, p.pos, p.kind == ProjectileKind::Pellet ? 3.f : 2.5f, p.color);
        DrawCircleV(p.pos, p.radius * 0.7f, RGBA(255, 255, 230));
    }
}

}  // namespace bro
