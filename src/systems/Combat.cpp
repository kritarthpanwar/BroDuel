#include "systems/Combat.h"

#include "entities/CharacterData.h"

namespace bro {

namespace {

void AddStop(float& hitStop, float amount) {
    hitStop += amount;
    if (hitStop > 0.10f) {
        hitStop = 0.10f;
    }
}

struct Sim {
    Player* players;
    Arena* arena;
    ParticleSystem* particles;
    CameraController* camera;
    AudioBank* audio;
    float* hitStop;
    float* screenFlash;
    CombatEvents* events;
};

void Hurt(Sim& sim, int victimIndex, int attackerIndex, float damage, Vector2 knock,
          bool ignoreInvuln, bool ringOut) {
    Player& victim = sim.players[victimIndex];
    if (!victim.alive) {
        return;
    }
    if (!ignoreInvuln && victim.invuln > 0.f) {
        return;
    }

    victim.health -= damage;
    victim.flash = 0.09f;
    victim.vel = Add(victim.vel, knock);

    Vector2 origin = victim.Center();
    sim.particles->Blood(origin, knock, ringOut ? 28 : (damage > 20.f ? 16 : 8));
    sim.audio->Play(Sfx::Hit);
    sim.camera->AddTrauma(0.12f + damage / 140.f);

    if (!ringOut && damage < 400.f) {
        Color num = attackerIndex >= 0 ? sim.players[attackerIndex].Def().projectileColor : RGBA(255, 80, 80);
        sim.particles->DamageNumber(origin, static_cast<int>(damage + 0.5f), num);
    }

    if (victim.health > 0.f) {
        return;
    }

    victim.OnKilled();
    int killer = attackerIndex;
    if (killer < 0 || killer == victimIndex) {
        killer = 1 - victimIndex;
    }
    sim.players[killer].kills += 1;

    sim.particles->Blood(origin, knock, 26);
    sim.particles->FloatText(V2(origin.x - 10.f, origin.y - 28.f), "KO", RGBA(255, 60, 60));
    sim.audio->Play(Sfx::Death);
    sim.camera->AddTrauma(0.8f);
    AddStop(*sim.hitStop, 0.07f);
    *sim.screenFlash = Clampf(*sim.screenFlash + 0.55f, 0.f, 1.f);

    sim.events->scored = true;
    sim.events->scorer = killer;
    sim.events->victim = victimIndex;
    sim.events->ringOut = ringOut;
    sim.events->deaths += 1;
}

void ApplyExplosion(Sim& sim, const Explosion& boom) {
    sim.particles->Explosion(boom.pos);
    sim.audio->Play(Sfx::Explosion);
    sim.camera->AddTrauma(0.62f);
    AddStop(*sim.hitStop, 0.045f);
    *sim.screenFlash = Clampf(*sim.screenFlash + 0.4f, 0.f, 1.f);
    sim.arena->DestroyInRadius(boom.pos, boom.radius, *sim.particles);

    for (int i = 0; i < 2; ++i) {
        Player& player = sim.players[i];
        if (!player.alive || player.invuln > 0.f) {
            continue;
        }
        Vector2 delta = Sub(player.Center(), boom.pos);
        float dist = Len(delta);
        if (dist > boom.radius) {
            continue;
        }
        float t = 1.f - dist / boom.radius;
        Vector2 dir = dist > 1.f ? Scale(delta, 1.f / dist) : V2(0.f, -1.f);
        float dmg = boom.damage * (0.45f + 0.55f * t);
        Vector2 knock = V2(dir.x * boom.knock * (0.55f + 0.45f * t),
                           dir.y * boom.knock * 0.35f - 150.f);
        Hurt(sim, i, boom.owner, dmg, knock, false, false);
    }
}

void FireWeapon(Player& player, ProjectilePool& pool, ParticleSystem& particles,
                CameraController& camera, AudioBank& audio) {
    if (!player.CanFire()) {
        return;
    }
    const CharacterDef& def = player.Def();
    player.ConsumeFire();
    player.vel.x -= player.facing * def.recoil;
    Vector2 origin = player.MuzzlePos();
    particles.Muzzle(origin, def.projectileColor);
    audio.Play(def.shotSfx);
    if (def.shotKind == ProjectileKind::Pellet) {
        camera.AddTrauma(0.16f);
    }

    int pellets = def.pellets < 1 ? 1 : def.pellets;
    float base = player.facing > 0.f ? 0.f : PI;
    for (int i = 0; i < pellets; ++i) {
        float offset = 0.f;
        if (pellets > 1) {
            offset = -def.spread * 0.5f + def.spread * static_cast<float>(i) / static_cast<float>(pellets - 1);
        } else if (def.spread > 0.f) {
            offset = RandRange(-def.spread, def.spread);
        }
        float angle = base + offset;
        Projectile shot{};
        shot.kind = def.shotKind;
        shot.pos = origin;
        shot.vel = V2(cosf(angle) * def.projectileSpeed, sinf(angle) * def.projectileSpeed);
        shot.radius = def.projectileRadius;
        shot.damage = def.projectileDamage;
        shot.life = def.projectileLife;
        shot.owner = player.index;
        shot.tileDamage = def.tileDamage;
        shot.color = def.projectileColor;
        pool.Spawn(shot);
    }
}

void UseSpecial(Player& player, Player players[2], ProjectilePool& pool, Arena& arena,
                ParticleSystem& particles, CameraController& camera, AudioBank& audio) {
    (void)players;
    if (!player.CanSpecial()) {
        return;
    }
    const CharacterDef& def = player.Def();
    player.ConsumeSpecial();

    if (def.special == SpecialKind::Grenade) {
        Projectile grenade{};
        grenade.kind = ProjectileKind::Grenade;
        grenade.pos = player.MuzzlePos();
        grenade.pos.y -= 8.f;
        grenade.vel = V2(player.facing * 440.f, -400.f);
        grenade.radius = 5.f;
        grenade.life = def.grenadeFuse;
        grenade.owner = player.index;
        grenade.gravity = 980.f;
        grenade.explodeRadius = def.grenadeRadius;
        grenade.explodeDamage = def.grenadeDamage;
        grenade.color = def.accent;
        pool.Spawn(grenade);
        audio.Play(Sfx::Shoot);
    } else if (def.special == SpecialKind::RocketPunch) {
        player.StartPunch();
        audio.Play(Sfx::Punch);
        camera.AddTrauma(0.22f);
        Vector2 point = player.Center();
        point.x += player.facing * (def.width * 0.5f + 16.f);
        int tx = static_cast<int>(floorf(point.x / kTileSize));
        int ty = static_cast<int>(floorf(point.y / kTileSize));
        arena.DamageTile(tx, ty, 2, particles);
    } else if (def.special == SpecialKind::SmokeDash) {
        Vector2 before = player.Center();
        Vector2 dest = arena.MoveUntilSolid(player.pos, def.width, player.currentHeight,
                                            player.facing, def.dashDistance);
        player.pos = dest;
        player.vel.x = player.facing * def.moveSpeed;
        if (player.invuln < 0.28f) {
            player.invuln = 0.28f;
        }
        particles.Smoke(before);
        particles.Smoke(player.Center());
        for (int i = 1; i <= 3; ++i) {
            float t = static_cast<float>(i) / 4.f;
            particles.Smoke(V2(Lerpf(before.x, player.Center().x, t), Lerpf(before.y, player.Center().y, t)));
        }
        audio.Play(Sfx::Dash);
    }
}

}  // namespace

void TickAttacks(Player players[2], const PlayerInput inputs[2], ProjectilePool& projectiles,
                 Arena& arena, ParticleSystem& particles, CameraController& camera,
                 AudioBank& audio, bool attacksEnabled) {
    if (!attacksEnabled) {
        return;
    }
    for (int i = 0; i < 2; ++i) {
        if (!players[i].alive) {
            continue;
        }
        if (inputs[i].shootHeld) {
            FireWeapon(players[i], projectiles, particles, camera, audio);
        }
        if (inputs[i].specialPressed) {
            UseSpecial(players[i], players, projectiles, arena, particles, camera, audio);
        }
    }
}

CombatEvents SimulateHazards(float dt, Player players[2], ProjectilePool& projectiles, Arena& arena,
                             ParticleSystem& particles, CameraController& camera, AudioBank& audio,
                             float& hitStop, float& screenFlash) {
    (void)dt;
    CombatEvents events;
    Sim sim{players, &arena, &particles, &camera, &audio, &hitStop, &screenFlash, &events};

    Explosion booms[kMaxExplosions];
    int boomCount = projectiles.Update(dt, arena, particles, booms, kMaxExplosions);

    Projectile* shots = projectiles.Items();
    for (int n = 0; n < projectiles.Capacity(); ++n) {
        Projectile& shot = shots[n];
        if (!shot.active) {
            continue;
        }
        if (shot.kind == ProjectileKind::Grenade) {
            for (int i = 0; i < 2; ++i) {
                if (i == shot.owner || !players[i].alive || players[i].invuln > 0.f) {
                    continue;
                }
                if (CheckCollisionCircleRec(shot.pos, shot.radius + 2.f, players[i].Hitbox())) {
                    if (boomCount < kMaxExplosions) {
                        booms[boomCount].pos = shot.pos;
                        booms[boomCount].radius = shot.explodeRadius;
                        booms[boomCount].damage = shot.explodeDamage;
                        booms[boomCount].owner = shot.owner;
                        booms[boomCount].knock = 460.f;
                        ++boomCount;
                    }
                    shot.active = false;
                    break;
                }
            }
            continue;
        }

        for (int i = 0; i < 2; ++i) {
            if (i == shot.owner) {
                continue;
            }
            if (!CheckCollisionCircleRec(shot.pos, shot.radius, players[i].Hitbox())) {
                continue;
            }
            if (players[i].alive) {
                Vector2 dir = Norm(shot.vel);
                Hurt(sim, i, shot.owner, shot.damage, V2(dir.x * 140.f, -70.f), false, false);
            }
            shot.active = false;
            break;
        }
    }

    for (int b = 0; b < boomCount; ++b) {
        ApplyExplosion(sim, booms[b]);
    }

    for (int i = 0; i < 2; ++i) {
        Player& attacker = players[i];
        if (!attacker.alive || attacker.lungeTimer <= 0.f || attacker.punchHit) {
            continue;
        }
        int other = 1 - i;
        Rectangle hb = attacker.Hitbox();
        const float reach = 48.f;
        Rectangle fist = attacker.facing > 0.f
            ? Rectangle{hb.x + hb.width - 8.f, hb.y + hb.height * 0.25f, reach, hb.height * 0.5f}
            : Rectangle{hb.x + 8.f - reach, hb.y + hb.height * 0.25f, reach, hb.height * 0.5f};
        if (players[other].alive && CheckCollisionRecs(fist, players[other].Hitbox())) {
            attacker.punchHit = true;
            const CharacterDef& def = attacker.Def();
            Hurt(sim, other, i, def.punchDamage, V2(attacker.facing * def.punchKnock, -160.f), false, false);
            camera.AddTrauma(0.4f);
        }
    }

    for (int i = 0; i < 2; ++i) {
        if (players[i].alive && players[i].Center().y > arena.PixelHeight() + 28.f) {
            Hurt(sim, i, -1, 999.f, V2(0.f, 40.f), true, true);
        }
    }

    if (events.scored) {
        bool p0 = players[0].kills >= kKillsToWin;
        bool p1 = players[1].kills >= kKillsToWin;
        if (p0 && p1) {
            players[0].kills = kKillsToWin - 1;
            players[1].kills = kKillsToWin - 1;
            events.doubleKo = true;
            events.winner = -1;
        } else if (p0) {
            events.winner = 0;
        } else if (p1) {
            events.winner = 1;
        }
        if (events.deaths >= 2 && !events.doubleKo && events.winner < 0) {
            events.traded = true;
        }
    }
    return events;
}

}  // namespace bro
