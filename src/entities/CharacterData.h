#pragma once

// Data-driven bro definitions.
//
// To add a character:
//   1. Add an id before CharacterId::Count in utils/Types.h.
//   2. Add a Make function and register it in GetCharacter() below.
//   3. Draw any unique silhouette details in Player.cpp (DrawBro).
// Weapons, movement, health, and specials are all read from CharacterDef,
// so combat code does not need a per-bro branch except for the special kind.

#include "utils/Types.h"

namespace bro {

struct CharacterDef {
    CharacterId id;
    const char* name;
    const char* blurb;
    const char* weaponName;
    const char* specialName;
    Color shirt;
    Color pants;
    Color skin;
    Color accent;
    Color gun;
    Color projectileColor;
    float moveSpeed;
    float jumpSpeed;
    float maxHealth;
    float width;
    float height;
    float fireCooldown;
    int pellets;
    float spread;
    float projectileSpeed;
    float projectileDamage;
    float projectileRadius;
    float projectileLife;
    float recoil;
    int tileDamage;
    ProjectileKind shotKind;
    Sfx shotSfx;
    SpecialKind special;
    float specialCooldown;
    float grenadeDamage;
    float grenadeRadius;
    float grenadeFuse;
    float punchDamage;
    float punchKnock;
    float dashDistance;
};

inline CharacterDef MakeRambo() {
    CharacterDef d{};
    d.id = CharacterId::Rambo;
    d.name = "RAMBO BRO";
    d.blurb = "Fast rifle. Grenades delete cover.";
    d.weaponName = "ASSAULT RIFLE";
    d.specialName = "FRAG GRENADE";
    d.shirt = RGBA(78, 122, 58);
    d.pants = RGBA(48, 62, 40);
    d.skin = RGBA(224, 176, 132);
    d.accent = RGBA(196, 42, 42);
    d.gun = RGBA(40, 36, 32);
    d.projectileColor = RGBA(255, 220, 90);
    d.moveSpeed = 340.f;
    d.jumpSpeed = 690.f;
    d.maxHealth = 100.f;
    d.width = 26.f;
    d.height = 50.f;
    d.fireCooldown = 0.085f;
    d.pellets = 1;
    d.spread = 0.035f;
    d.projectileSpeed = 1180.f;
    d.projectileDamage = 8.f;
    d.projectileRadius = 3.f;
    d.projectileLife = 0.7f;
    d.recoil = 26.f;
    d.tileDamage = 0;
    d.shotKind = ProjectileKind::Bullet;
    d.shotSfx = Sfx::Shoot;
    d.special = SpecialKind::Grenade;
    d.specialCooldown = 2.25f;
    d.grenadeDamage = 52.f;
    d.grenadeRadius = 96.f;
    d.grenadeFuse = 0.82f;
    d.punchDamage = 0.f;
    d.punchKnock = 0.f;
    d.dashDistance = 0.f;
    return d;
}

inline CharacterDef MakeTerminator() {
    CharacterDef d{};
    d.id = CharacterId::Terminator;
    d.name = "TERMINATOR BRO";
    d.blurb = "Slow shotgun bruiser. Rocket punch.";
    d.weaponName = "COMBAT SHOTGUN";
    d.specialName = "ROCKET PUNCH";
    d.shirt = RGBA(52, 56, 64);
    d.pants = RGBA(32, 34, 40);
    d.skin = RGBA(198, 164, 136);
    d.accent = RGBA(220, 48, 42);
    d.gun = RGBA(90, 78, 64);
    d.projectileColor = RGBA(255, 150, 60);
    d.moveSpeed = 245.f;
    d.jumpSpeed = 600.f;
    d.maxHealth = 155.f;
    d.width = 32.f;
    d.height = 54.f;
    d.fireCooldown = 0.58f;
    d.pellets = 6;
    d.spread = 0.46f;
    d.projectileSpeed = 880.f;
    d.projectileDamage = 10.f;
    d.projectileRadius = 3.4f;
    d.projectileLife = 0.24f;
    d.recoil = 96.f;
    d.tileDamage = 1;
    d.shotKind = ProjectileKind::Pellet;
    d.shotSfx = Sfx::Shotgun;
    d.special = SpecialKind::RocketPunch;
    d.specialCooldown = 1.28f;
    d.grenadeDamage = 0.f;
    d.grenadeRadius = 0.f;
    d.grenadeFuse = 0.f;
    d.punchDamage = 40.f;
    d.punchKnock = 620.f;
    d.dashDistance = 0.f;
    return d;
}

inline CharacterDef MakeNinja() {
    CharacterDef d{};
    d.id = CharacterId::Ninja;
    d.name = "NINJA BRO";
    d.blurb = "Fragile and fast. Smoke dash.";
    d.weaponName = "THROWING STARS";
    d.specialName = "SMOKE DASH";
    d.shirt = RGBA(36, 28, 52);
    d.pants = RGBA(22, 18, 32);
    d.skin = RGBA(214, 170, 140);
    d.accent = RGBA(176, 48, 92);
    d.gun = RGBA(210, 214, 224);
    d.projectileColor = RGBA(230, 236, 245);
    d.moveSpeed = 445.f;
    d.jumpSpeed = 800.f;
    d.maxHealth = 76.f;
    d.width = 22.f;
    d.height = 48.f;
    d.fireCooldown = 0.11f;
    d.pellets = 1;
    d.spread = 0.02f;
    d.projectileSpeed = 1040.f;
    d.projectileDamage = 9.f;
    d.projectileRadius = 4.2f;
    d.projectileLife = 0.78f;
    d.recoil = 10.f;
    d.tileDamage = 0;
    d.shotKind = ProjectileKind::Star;
    d.shotSfx = Sfx::Star;
    d.special = SpecialKind::SmokeDash;
    d.specialCooldown = 1.45f;
    d.grenadeDamage = 0.f;
    d.grenadeRadius = 0.f;
    d.grenadeFuse = 0.f;
    d.punchDamage = 0.f;
    d.punchKnock = 0.f;
    d.dashDistance = 210.f;
    return d;
}

inline const CharacterDef& GetCharacter(CharacterId id) {
    static const CharacterDef defs[] = {
        MakeRambo(),
        MakeTerminator(),
        MakeNinja()
    };
    int index = static_cast<int>(id);
    int count = static_cast<int>(CharacterId::Count);
    if (index < 0 || index >= count) {
        index = 0;
    }
    return defs[index];
}

inline int CharacterCount() {
    return static_cast<int>(CharacterId::Count);
}

}  // namespace bro
