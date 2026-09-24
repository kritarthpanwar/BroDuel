#include "Player.h"

#include "Arena.h"
#include "ParticleSystem.h"
#include "entities/CharacterData.h"
#include "systems/Input.h"
#include "utils/AudioBank.h"

namespace bro {

const CharacterDef& Player::Def() const {
    return GetCharacter(character);
}

Rectangle Player::Hitbox() const {
    return Rectangle{pos.x, pos.y, Def().width, currentHeight};
}

Vector2 Player::Center() const {
    return V2(pos.x + Def().width * 0.5f, pos.y + currentHeight * 0.5f);
}

Vector2 Player::Feet() const {
    return V2(pos.x + Def().width * 0.5f, pos.y + currentHeight);
}

Vector2 Player::MuzzlePos() const {
    return V2(Feet().x + facing * (Def().width * 0.5f + 10.f),
              pos.y + currentHeight * 0.40f);
}

bool Player::CanFire() const {
    return alive && fireCooldown <= 0.f && lungeTimer <= 0.f;
}

bool Player::CanSpecial() const {
    return alive && specialCooldown <= 0.f && lungeTimer <= 0.f;
}

void Player::ConsumeFire() {
    fireCooldown = Def().fireCooldown;
    muzzle = 0.05f;
}

void Player::ConsumeSpecial() {
    specialCooldown = Def().specialCooldown;
}

void Player::Assign(CharacterId id) {
    character = id;
    const CharacterDef& def = Def();
    health = def.maxHealth;
    currentHeight = def.height;
    kills = 0;
    alive = true;
    vel = V2(0.f, 0.f);
    fireCooldown = 0.f;
    specialCooldown = 0.f;
    lungeTimer = 0.f;
    squash = 1.f;
}

void Player::Respawn(Vector2 topLeft, bool opening) {
    const CharacterDef& def = Def();
    pos = topLeft;
    vel = V2(0.f, 0.f);
    alive = true;
    health = def.maxHealth;
    currentHeight = def.height;
    crouching = false;
    onGround = false;
    onPlatform = false;
    lungeTimer = 0.f;
    punchHit = false;
    flash = 0.f;
    muzzle = 0.f;
    fireCooldown = 0.12f;
    if (specialCooldown < 0.35f) {
        specialCooldown = 0.35f;
    }
    invuln = opening ? 0.45f : 1.7f;
    squash = 1.2f;
    dropGrace = 0.f;
    crouchHold = 0.f;
}

void Player::OnKilled() {
    alive = false;
    health = 0.f;
    respawnTimer = 1.55f;
    lungeTimer = 0.f;
    vel = V2(0.f, 0.f);
    crouching = false;
}

void Player::StartPunch() {
    lungeTimer = 0.18f;
    lungeDir = facing;
    punchHit = false;
}

void Player::UpdateMovement(float dt, const PlayerInput& input, const Arena& arena,
                            ParticleSystem& particles, AudioBank& audio) {
    if (fireCooldown > 0.f) fireCooldown -= dt;
    if (specialCooldown > 0.f) specialCooldown -= dt;
    if (invuln > 0.f) invuln -= dt;
    if (flash > 0.f) flash -= dt;
    if (muzzle > 0.f) muzzle -= dt;

    if (!alive) {
        return;
    }

    const CharacterDef& def = Def();

    // Crouch shrinks the hitbox toward the feet so the head actually drops.
    // Grow/shrink toward the feet. If standing up would put the head in a
    // tile, stay crouched instead of getting stuck in the ceiling.
    bool wantCrouch = input.crouch && onGround && lungeTimer <= 0.f && !input.jumpPressed;
    float newHeight = wantCrouch ? def.height * 0.62f : def.height;
    if (fabsf(newHeight - currentHeight) > 0.1f) {
        float oldY = pos.y;
        float oldH = currentHeight;
        pos.y += currentHeight - newHeight;
        currentHeight = newHeight;
        if (arena.OverlapsSolid(Rectangle{pos.x, pos.y, def.width, currentHeight})) {
            pos.y = oldY;
            currentHeight = oldH;
        }
    }
    crouching = currentHeight < def.height * 0.9f;

    if (input.jumpPressed) {
        jumpBuffer = 0.12f;
    } else {
        jumpBuffer -= dt;
    }

    // Coyote time: jump still works for a few frames after walking off a ledge.
    if (onGround) {
        coyote = 0.10f;
    } else {
        coyote -= dt;
    }

    if (lungeTimer > 0.f) {
        lungeTimer -= dt;
        vel.x = lungeDir * 840.f;
        if (vel.y > 0.f) {
            vel.y *= 0.4f;
        }
        facing = lungeDir;
    } else {
        if (input.move > 0.1f) facing = 1.f;
        else if (input.move < -0.1f) facing = -1.f;

        float speed = def.moveSpeed * (crouching ? 0.55f : 1.f);
        float target = input.move * speed;
        float accel = (onGround ? 4600.f : 1800.f) * dt;
        vel.x = MoveToward(vel.x, target, accel);
    }

    bool jumped = false;
    if (jumpBuffer > 0.f && coyote > 0.f && dropGrace <= 0.f && lungeTimer <= 0.f) {
        vel.y = -def.jumpSpeed;
        onGround = false;
        onPlatform = false;
        coyote = 0.f;
        jumpBuffer = 0.f;
        crouchHold = 0.f;
        jumped = true;
        audio.Play(Sfx::Jump);
        particles.Dust(Feet());
    } else if (!input.jumpHeld && vel.y < 0.f) {
        // Releasing jump early adds gravity so tap-jumps stay short.
        vel.y += 2900.f * dt;
    }

    // Hold crouch on a one-way platform to fall through it.
    if (!jumped && input.crouch && onPlatform && lungeTimer <= 0.f) {
        crouchHold += dt;
        if (crouchHold > 0.13f) {
            dropGrace = 0.20f;
            crouchHold = 0.f;
            onGround = false;
            pos.y += 3.f;
        }
    } else if (!input.crouch) {
        crouchHold = 0.f;
    }
    if (dropGrace > 0.f) {
        dropGrace -= dt;
    }

    vel.y += kGravity * dt;
    if (vel.y > kMaxFall) {
        vel.y = kMaxFall;
    }

    float fallSpeed = vel.y;
    pos.x += vel.x * dt;
    arena.ResolveX(pos, vel, def.width, currentHeight);

    float prevBottom = pos.y + currentHeight;
    pos.y += vel.y * dt;
    arena.ResolveY(pos, vel, def.width, currentHeight, prevBottom, dropGrace > 0.f,
                   onGround, onPlatform);

    if (!wasOnGround && onGround && fallSpeed > 240.f) {
        squash = 0.62f;
        particles.Dust(Feet());
        if (fallSpeed > 420.f) {
            audio.Play(Sfx::Land);
        }
    }
    wasOnGround = onGround;

    float targetSquash = 1.f;
    if (!onGround && vel.y < -80.f) {
        targetSquash = 1.12f;
    }
    squash = Lerpf(squash, targetSquash, Clampf(dt * 12.f, 0.f, 1.f));

    if (onGround && fabsf(vel.x) > 30.f) {
        anim += dt * fabsf(vel.x) * 0.045f;
        if (Rand01() < dt * 6.f) {
            particles.Dust(Feet());
        }
    } else {
        anim += dt * 2.2f;
    }
}

namespace {

Color A(Color c, float alpha) {
    c.a = static_cast<unsigned char>(Clampf(alpha, 0.f, 1.f) * 255.f);
    return c;
}

}  // namespace

void DrawBro(CharacterId id, Vector2 feet, float facing, float anim, bool crouch,
             bool flash, float alpha, float squash, int badge, bool punching, float scale) {
    const CharacterDef& def = GetCharacter(id);
    Color shirt = flash ? WHITE : def.shirt;
    Color pants = flash ? WHITE : def.pants;
    Color skin = flash ? WHITE : def.skin;
    Color accent = def.accent;
    Color gun = flash ? WHITE : def.gun;

    float sy = squash < 0.4f ? 0.4f : squash;
    float sx = 1.f + (1.f - sy) * 0.45f;
    float s = scale;

    float legH = (crouch ? 9.f : 16.f) * sy * s;
    float torsoH = (crouch ? 14.f : 20.f) * sy * s;
    float torsoW = (id == CharacterId::Terminator ? 22.f : (id == CharacterId::Ninja ? 14.f : 16.f)) * sx * s;
    float swing = sinf(anim) * (crouch ? 1.5f : 4.f) * s;

    float hip = feet.y - legH;
    float torsoTop = hip - torsoH;
    float cx = feet.x;

    Color shadow = A(RGBA(0, 0, 0), 0.35f * alpha);
    DrawEllipse(static_cast<int>(cx), static_cast<int>(feet.y), static_cast<int>(12.f * sx * s),
                static_cast<int>(4.f * s), shadow);

    // Legs.
    DrawRectangle(static_cast<int>(cx - torsoW * 0.45f), static_cast<int>(hip - swing * 0.2f),
                  static_cast<int>(torsoW * 0.32f), static_cast<int>(legH + swing), A(pants, alpha));
    DrawRectangle(static_cast<int>(cx + torsoW * 0.08f), static_cast<int>(hip + swing * 0.2f),
                  static_cast<int>(torsoW * 0.32f), static_cast<int>(legH - swing), A(pants, alpha));

    // Boots.
    Color boot = id == CharacterId::Ninja ? A(RGBA(20, 16, 24), alpha) : A(RGBA(46, 36, 28), alpha);
    DrawRectangle(static_cast<int>(cx - torsoW * 0.5f), static_cast<int>(feet.y - 4.f * s),
                  static_cast<int>(torsoW * 0.38f), static_cast<int>(4.f * s), boot);
    DrawRectangle(static_cast<int>(cx + torsoW * 0.08f), static_cast<int>(feet.y - 4.f * s),
                  static_cast<int>(torsoW * 0.38f), static_cast<int>(4.f * s), boot);

    // Torso and head.
    DrawRectangle(static_cast<int>(cx - torsoW * 0.5f), static_cast<int>(torsoTop),
                  static_cast<int>(torsoW), static_cast<int>(torsoH), A(shirt, alpha));

    float headR = (id == CharacterId::Terminator ? 8.2f : 7.f) * s * (0.85f + 0.15f * sy);
    float headY = torsoTop - headR + 2.f * s;
    DrawCircleV(V2(cx, headY), headR, A(skin, alpha));

    // Player badge so mirror matches stay readable.
    if (badge == 0 || badge == 1) {
        Color outline = badge == 0 ? RGBA(90, 170, 255) : RGBA(255, 150, 70);
        DrawRectangleLines(static_cast<int>(cx - torsoW * 0.5f - 2.f * s),
                           static_cast<int>(headY - headR - 2.f * s),
                           static_cast<int>(torsoW + 4.f * s),
                           static_cast<int>(feet.y - (headY - headR) + 2.f * s),
                           A(outline, alpha));
        const char* tag = badge == 0 ? "1" : "2";
        DrawText(tag, static_cast<int>(cx - 3.f * s), static_cast<int>(headY - headR - 14.f * s),
                 static_cast<int>(12.f * s), A(outline, alpha));
    }

    float dir = facing >= 0.f ? 1.f : -1.f;

    if (id == CharacterId::Rambo) {
        // Bandana and a long rifle.
        DrawRectangle(static_cast<int>(cx - headR), static_cast<int>(headY - headR * 0.2f),
                      static_cast<int>(headR * 2.f), static_cast<int>(4.f * s), A(accent, alpha));
        float tail = sinf(anim * 0.5f) * 3.f * s;
        DrawTriangle(V2(cx - dir * headR, headY - headR * 0.1f),
                     V2(cx - dir * (headR + 10.f * s), headY - 2.f * s + tail),
                     V2(cx - dir * (headR + 8.f * s), headY + 6.f * s + tail),
                     A(accent, alpha));
        float gy = torsoTop + torsoH * 0.48f;
        float gx = cx + dir * torsoW * 0.35f;
        float gunLen = 22.f * s;
        float gunX = dir > 0.f ? gx : gx - gunLen;
        DrawRectangle(static_cast<int>(gunX), static_cast<int>(gy),
                      static_cast<int>(gunLen), static_cast<int>(4.f * s), A(gun, alpha));
        DrawRectangle(static_cast<int>(dir > 0.f ? gunX + gunLen - 3.f * s : gunX),
                      static_cast<int>(gy - 2.f * s), static_cast<int>(3.f * s),
                      static_cast<int>(3.f * s), A(RGBA(70, 60, 50), alpha));
    } else if (id == CharacterId::Terminator) {
        // Bulk, one glowing eye, short shotgun, and a fist when punching.
        DrawRectangle(static_cast<int>(cx - headR * 0.9f), static_cast<int>(headY - 2.f * s),
                      static_cast<int>(headR * 1.8f), static_cast<int>(3.f * s), A(RGBA(20, 20, 24), alpha));
        float eyeX = cx + dir * headR * 0.35f;
        DrawRectangle(static_cast<int>(eyeX - 2.f * s), static_cast<int>(headY - 1.f * s),
                      static_cast<int>(5.f * s), static_cast<int>(3.f * s), A(accent, alpha));
        DrawRectangle(static_cast<int>(cx - torsoW * 0.55f), static_cast<int>(torsoTop + torsoH * 0.15f),
                      static_cast<int>(5.f * s), static_cast<int>(torsoH * 0.7f), A(RGBA(120, 126, 134), alpha));

        float gy = torsoTop + torsoH * 0.5f;
        float gunLen = 16.f * s;
        float gx = cx + dir * torsoW * 0.2f;
        float gunX = dir > 0.f ? gx : gx - gunLen;
        DrawRectangle(static_cast<int>(gunX), static_cast<int>(gy),
                      static_cast<int>(gunLen), static_cast<int>(6.f * s), A(gun, alpha));
        if (punching) {
            float fistX = cx + dir * (torsoW * 0.5f + 16.f * s);
            DrawCircleV(V2(fistX, torsoTop + torsoH * 0.45f), 7.f * s, A(RGBA(150, 156, 164), alpha));
            DrawCircleV(V2(fistX, torsoTop + torsoH * 0.45f), 3.f * s, A(accent, alpha));
        }
    } else {
        // Hood, mask, trailing scarf, and a star in the leading hand.
        DrawCircleV(V2(cx, headY - 1.f * s), headR + 1.5f * s, A(shirt, alpha));
        DrawRectangle(static_cast<int>(cx - headR * 0.8f), static_cast<int>(headY + 1.f * s),
                      static_cast<int>(headR * 1.6f), static_cast<int>(headR * 0.7f), A(shirt, alpha));
        DrawRectangle(static_cast<int>(cx - headR), static_cast<int>(headY - headR * 0.15f),
                      static_cast<int>(headR * 2.f), static_cast<int>(3.f * s), A(accent, alpha));
        float scarf = sinf(anim * 0.7f) * 4.f * s;
        DrawRectangle(static_cast<int>(cx - dir * headR), static_cast<int>(headY + scarf),
                      static_cast<int>(12.f * s), static_cast<int>(4.f * s), A(accent, alpha));
        float hx = cx + dir * (torsoW * 0.55f + 4.f * s);
        float hy = torsoTop + torsoH * 0.45f;
        float r = 5.f * s;
        DrawLineEx(V2(hx - r, hy), V2(hx + r, hy), 2.f, A(gun, alpha));
        DrawLineEx(V2(hx, hy - r), V2(hx, hy + r), 2.f, A(gun, alpha));
    }

    // Eyes (terminator already drew its lens; still add a pupil for the others).
    if (id != CharacterId::Terminator) {
        float pupilX = cx + dir * headR * 0.35f;
        DrawRectangle(static_cast<int>(pupilX), static_cast<int>(headY - 1.f * s),
                      static_cast<int>(2.f * s + 1.f), static_cast<int>(2.f * s + 1.f),
                      A(RGBA(20, 16, 16), alpha));
    }
}

void Player::Draw() const {
    float alpha = 1.f;
    if (!alive) {
        alpha = Clampf(respawnTimer / 1.55f, 0.15f, 1.f) * 0.85f;
    } else if (invuln > 0.f && (static_cast<int>(invuln * 16.f) % 2) == 0) {
        alpha = 0.35f;
    }

    bool flat = !alive;
    DrawBro(character, Feet(), facing, anim, crouching || flat, flash > 0.f, alpha,
            flat ? 0.55f : squash, index, lungeTimer > 0.f, 1.f);

    if (alive && muzzle > 0.f) {
        DrawCircleV(MuzzlePos(), 6.f, RGBA(255, 240, 180, 220));
    }

    if (alive) {
        float pct = Clampf(health / Def().maxHealth, 0.f, 1.f);
        float barW = 30.f;
        float x = Feet().x - barW * 0.5f;
        float y = pos.y - 10.f;
        Color fill = pct < 0.3f ? RGBA(220, 50, 50) : Def().accent;
        DrawRectangle(static_cast<int>(x), static_cast<int>(y), static_cast<int>(barW), 3, RGBA(0, 0, 0, 160));
        DrawRectangle(static_cast<int>(x), static_cast<int>(y), static_cast<int>(barW * pct), 3, fill);
    }
}

}  // namespace bro
