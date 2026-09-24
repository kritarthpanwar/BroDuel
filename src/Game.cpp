#include "Game.h"

#include "entities/CharacterData.h"

#include <cstdio>

namespace bro {

namespace {

// Screen UI is drawn 5x the original pixel sizes. Gameplay sprites stay put.
constexpr int kUi = 5;

int Ui(int px) {
    return px * kUi;
}

int FitFont(const char* text, int size, int maxWidth) {
    if (text == nullptr || maxWidth <= 0) {
        return size;
    }
    while (size > 16 && MeasureText(text, size) > maxWidth) {
        size -= 2;
    }
    return size;
}

void DrawOutlined(const char* text, int x, int y, int size, Color color) {
    int shadow = size / 14;
    if (shadow < 3) {
        shadow = 3;
    }
    DrawText(text, x + shadow, y + shadow, size, RGBA(0, 0, 0, 190));
    DrawText(text, x, y, size, color);
}

void DrawOutlinedCentered(const char* text, int cx, int y, int size, Color color) {
    int w = MeasureText(text, size);
    DrawOutlined(text, cx - w / 2, y, size, color);
}

void DrawBar(int x, int y, int w, int h, float pct, Color fill, Color back) {
    int border = h / 6;
    if (border < 3) {
        border = 3;
    }
    DrawRectangle(x - border, y - border, w + border * 2, h + border * 2, RGBA(0, 0, 0, 200));
    DrawRectangle(x, y, w, h, back);
    int fw = static_cast<int>(static_cast<float>(w) * Clampf(pct, 0.f, 1.f));
    if (fw > 0) {
        DrawRectangle(x, y, fw, h, fill);
    }
}

}  // namespace

void Game::Run() {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1600, 900, "Bro Duel");
    int monitorW = GetMonitorWidth(GetCurrentMonitor());
    int monitorH = GetMonitorHeight(GetCurrentMonitor());
    if (monitorW > 0 && monitorH > 0) {
        int windowW = monitorW * 9 / 10;
        int windowH = monitorH * 9 / 10;
        SetWindowSize(windowW, windowH);
        SetWindowPosition((monitorW - windowW) / 2, (monitorH - windowH) / 2);
    }
    SetWindowMinSize(1280, 720);
    SetExitKey(KEY_NULL);  // ESC pauses; the window close button still quits.
    InitAudioDevice();
    SetTargetFPS(60);
    audio.Load();

    players[0].index = 0;
    players[1].index = 1;
    players[0].facing = 1.f;
    players[1].facing = -1.f;
    state = GameState::Menu;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (dt > 0.033f) {
            dt = 0.033f;  // Don't let a hitch launch anyone through the floor.
        }
        Update(dt);
        Draw();
    }

    audio.Unload();
    CloseAudioDevice();
    CloseWindow();
}

void Game::Update(float dt) {
    clock += dt;
    inputs[0] = ReadPlayerInput(0);
    inputs[1] = ReadPlayerInput(1);

    bool simulating = state == GameState::Playing || state == GameState::RoundOver;
    bool inMatch = simulating || state == GameState::MatchOver;

    if (simulating && IsKeyPressed(KEY_ESCAPE)) {
        paused = !paused;
        audio.Play(Sfx::Ui);
    }

    // Hitstop freezes the sim for a few frames after a kill or a blast.
    // Shake still updates below so the hit reads.
    if (!paused && hitStop > 0.f) {
        hitStop -= dt;
        if (hitStop < 0.f) {
            hitStop = 0.f;
        }
    }

    bool freeze = simulating && !paused && hitStop > 0.f;
    if (!freeze) {
        switch (state) {
            case GameState::Menu: UpdateMenu(dt); break;
            case GameState::CharacterSelect: UpdateSelect(dt); break;
            case GameState::Playing:
            case GameState::RoundOver: UpdateMatch(dt); break;
            case GameState::MatchOver: UpdateMatchOver(dt); break;
        }
    }

    if (inMatch && !paused && hitStop <= 0.f) {
        particles.Update(dt);
    }
    if (simulating && !paused) {
        camera.Update(players[0].Center(), players[1].Center(), arena.Bounds(), dt,
                      GetScreenWidth(), GetScreenHeight());
    }
    if (screenFlash > 0.f) {
        screenFlash -= dt * 1.4f;
        if (screenFlash < 0.f) {
            screenFlash = 0.f;
        }
    }
}

void Game::UpdateMenu(float dt) {
    (void)dt;
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        locked[0] = locked[1] = false;
        readyDelay = 0.f;
        state = GameState::CharacterSelect;
        audio.Play(Sfx::Ui);
    }
}

void Game::UpdateSelect(float dt) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        state = GameState::Menu;
        audio.Play(Sfx::Ui);
        return;
    }

    int count = CharacterCount();
    for (int i = 0; i < 2; ++i) {
        if (!locked[i]) {
            if (inputs[i].leftPressed) {
                picked[i] = (picked[i] + count - 1) % count;
                audio.Play(Sfx::Ui);
            }
            if (inputs[i].rightPressed) {
                picked[i] = (picked[i] + 1) % count;
                audio.Play(Sfx::Ui);
            }
            if (inputs[i].shootPressed) {
                locked[i] = true;
                audio.Play(Sfx::Ui);
            }
        } else if (inputs[i].specialPressed) {
            locked[i] = false;
            audio.Play(Sfx::Ui);
        }
    }

    if (locked[0] && locked[1]) {
        readyDelay += dt;
        if (readyDelay > 0.85f) {
            StartMatch();
        }
    } else {
        readyDelay = 0.f;
    }
}

void Game::UpdateMatch(float dt) {
    if (paused) {
        return;
    }

    for (int i = 0; i < 2; ++i) {
        if (players[i].alive) {
            players[i].UpdateMovement(dt, inputs[i], arena, particles, audio);
        }
    }
    SeparatePlayers();

    if (countdown > 0.f) {
        countdown -= dt;
        if (countdown <= 0.f) {
            countdown = 0.f;
            fightBanner = 0.7f;
            audio.Play(Sfx::Ui);
        }
    } else if (fightBanner > 0.f) {
        fightBanner -= dt;
    }

    bool attacks = countdown <= 0.f;
    TickAttacks(players, inputs, projectiles, arena, particles, camera, audio, attacks);

    CombatEvents events = SimulateHazards(dt, players, projectiles, arena, particles, camera, audio,
                                          hitStop, screenFlash);
    HandleCombatEvents(events);
    if (state == GameState::MatchOver) {
        return;
    }

    for (int i = 0; i < 2; ++i) {
        if (!players[i].alive) {
            players[i].respawnTimer -= dt;
            if (players[i].respawnTimer <= 0.f) {
                RespawnPlayer(i);
            }
        }
    }

    if (state == GameState::RoundOver) {
        overlayTimer -= dt;
        if (overlayTimer <= 0.f) {
            state = GameState::Playing;
        }
    }

    if (hintTimer > 0.f) {
        hintTimer -= dt;
    }
}

void Game::UpdateMatchOver(float dt) {
    (void)dt;
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        audio.Play(Sfx::Ui);
        StartMatch();
        return;
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        audio.Play(Sfx::Ui);
        locked[0] = locked[1] = false;
        readyDelay = 0.f;
        paused = false;
        state = GameState::CharacterSelect;
    }
}

void Game::StartMatch() {
    arena.Load(arenaCursor);
    arenaCursor = (arenaCursor + 1) % Arena::kCount;

    projectiles.Clear();
    particles.Clear();

    for (int i = 0; i < 2; ++i) {
        players[i].index = i;
        players[i].Assign(static_cast<CharacterId>(picked[i]));
        players[i].facing = i == 0 ? 1.f : -1.f;
        Vector2 feet = arena.SpawnFeet(i);
        const CharacterDef& def = players[i].Def();
        players[i].Respawn(V2(feet.x - def.width * 0.5f, feet.y - def.height), true);
        players[i].kills = 0;
    }

    countdown = 3.f;
    fightBanner = 0.f;
    overlayTimer = 0.f;
    hintTimer = 6.f;
    hitStop = 0.f;
    screenFlash = 0.f;
    winner = -1;
    paused = false;
    banner[0] = '\0';
    state = GameState::Playing;

    Vector2 focus = V2((players[0].Center().x + players[1].Center().x) * 0.5f,
                       (players[0].Center().y + players[1].Center().y) * 0.5f);
    camera.Reset(focus);
}

void Game::RespawnPlayer(int index) {
    Vector2 feet = arena.SpawnFeet(index);
    const CharacterDef& def = players[index].Def();
    players[index].Respawn(V2(feet.x - def.width * 0.5f, feet.y - def.height), false);
}

void Game::HandleCombatEvents(const CombatEvents& events) {
    if (!events.scored) {
        return;
    }
    if (events.doubleKo) {
        std::snprintf(banner, sizeof(banner), "DOUBLE KO");
        bannerColor = RGBA(255, 220, 80);
        state = GameState::RoundOver;
        overlayTimer = 1.2f;
        return;
    }
    if (events.winner >= 0) {
        winner = events.winner;
        std::snprintf(banner, sizeof(banner), "%s WINS", players[winner].Def().name);
        bannerColor = players[winner].Def().accent;
        state = GameState::MatchOver;
        audio.Play(Sfx::Victory);
        return;
    }
    if (events.traded) {
        std::snprintf(banner, sizeof(banner), "TRADE");
        bannerColor = RGBA(255, 186, 80);
    } else if (events.ringOut) {
        std::snprintf(banner, sizeof(banner), "%s FELL", players[events.victim].Def().name);
        bannerColor = RGBA(150, 190, 255);
    } else {
        std::snprintf(banner, sizeof(banner), "%s SCORES", players[events.scorer].Def().name);
        bannerColor = players[events.scorer].Def().accent;
    }
    state = GameState::RoundOver;
    overlayTimer = 1.0f;
}

void Game::SeparatePlayers() {
    Player& a = players[0];
    Player& b = players[1];
    if (!a.alive || !b.alive) {
        return;
    }
    Rectangle ra = a.Hitbox();
    Rectangle rb = b.Hitbox();
    if (!CheckCollisionRecs(ra, rb)) {
        return;
    }
    // Let a bro land on another's head instead of getting shoved sideways.
    if (ra.y + ra.height < rb.y + 12.f || rb.y + rb.height < ra.y + 12.f) {
        return;
    }
    float overlap = (ra.x < rb.x) ? (ra.x + ra.width - rb.x) : (rb.x + rb.width - ra.x);
    if (overlap <= 0.f) {
        return;
    }
    float dir = a.Center().x <= b.Center().x ? -1.f : 1.f;
    Vector2 oldA = a.pos;
    Vector2 oldB = b.pos;
    a.pos.x += dir * overlap * 0.5f;
    b.pos.x -= dir * overlap * 0.5f;
    if (arena.OverlapsSolid(a.Hitbox())) {
        a.pos = oldA;
        b.pos.x -= dir * overlap * 0.5f;
    }
    if (arena.OverlapsSolid(b.Hitbox())) {
        b.pos = oldB;
        a.pos.x += dir * overlap * 0.5f;
        if (arena.OverlapsSolid(a.Hitbox())) {
            a.pos = oldA;
        }
    }
}

void Game::Draw() {
    BeginDrawing();
    switch (state) {
        case GameState::Menu: DrawMenu(); break;
        case GameState::CharacterSelect: DrawSelect(); break;
        default: DrawMatch(); break;
    }
    EndDrawing();
}

void Game::DrawMenu() {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    int maxW = sw - Ui(16);
    ClearBackground(RGBA(18, 10, 16));
    DrawRectangleGradientV(0, 0, sw, sh, RGBA(28, 12, 22), RGBA(70, 24, 28));

    for (int i = 0; i < 36; ++i) {
        float x = fmodf(i * 113.f + clock * (18.f + static_cast<float>(i % 5)), static_cast<float>(sw));
        float y = fmodf(i * 67.f + clock * (28.f + static_cast<float>(i % 7)), static_cast<float>(sh));
        DrawCircle(static_cast<int>(x), static_cast<int>(y), Ui(2), RGBA(255, 120, 60, 90));
    }

    int title = FitFont("BRO DUEL", Ui(86), maxW);
    int sub = FitFont("LOCAL 1v1 ARENA FIGHTER", Ui(22), maxW);
    int enter = FitFont("PRESS ENTER", Ui(32), maxW);
    int hint = FitFont("RIGHT SHIFT SPECIAL", Ui(16), maxW);
    int y = Ui(6);
    float pulse = 1.f + sinf(clock * 3.f) * 0.02f;
    DrawOutlinedCentered("BRO DUEL", sw / 2, y, static_cast<int>(title * pulse), RGBA(255, 214, 80));
    y += title + Ui(2);
    DrawOutlinedCentered("LOCAL 1v1 ARENA FIGHTER", sw / 2, y, sub, RGBA(255, 120, 90));
    y += sub + Ui(4);

    float blink = 0.55f + 0.45f * (0.5f + 0.5f * sinf(clock * 4.f));
    DrawOutlinedCentered("PRESS ENTER", sw / 2, y, enter,
                         RGBA(255, 255, 255, static_cast<unsigned char>(255.f * blink)));

    int footer = hint * 5 + Ui(10);
    int ground = sh - footer - Ui(8);
    if (ground < y + enter + Ui(30)) {
        ground = y + enter + Ui(30);
    }
    DrawBro(CharacterId::Rambo, V2(sw * 0.32f, static_cast<float>(ground)), 1.f, clock * 6.f,
            false, false, 1.f, 1.f, 0, false, 4.5f);
    DrawBro(CharacterId::Terminator, V2(sw * 0.68f, static_cast<float>(ground)), -1.f, clock * 6.f,
            false, false, 1.f, 1.f, 1, true, 4.5f);

    int hy = sh - footer + Ui(4);
    const char* lines[] = {
        "P1   WASD MOVE    W JUMP    S CROUCH",
        "P1   E SHOOT    Q SPECIAL",
        "P2   ARROWS    UP JUMP    DOWN CROUCH",
        "P2   / SHOOT    RIGHT SHIFT SPECIAL",
        "FIRST TO 5 KILLS"
    };
    Color lineColors[] = {
        RGBA(170, 200, 255),
        RGBA(170, 200, 255),
        RGBA(255, 190, 150),
        RGBA(255, 190, 150),
        RGBA(255, 220, 120)
    };
    for (int i = 0; i < 5; ++i) {
        int size = FitFont(lines[i], hint, maxW);
        DrawOutlinedCentered(lines[i], sw / 2, hy, size, lineColors[i]);
        hy += size + Ui(1);
    }
}

void Game::DrawSelect() {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    ClearBackground(RGBA(14, 12, 18));

    float maxSpeed = 1.f;
    float maxJump = 1.f;
    float maxHp = 1.f;
    for (int i = 0; i < CharacterCount(); ++i) {
        const CharacterDef& def = GetCharacter(static_cast<CharacterId>(i));
        if (def.moveSpeed > maxSpeed) maxSpeed = def.moveSpeed;
        if (def.jumpSpeed > maxJump) maxJump = def.jumpSpeed;
        if (def.maxHealth > maxHp) maxHp = def.maxHealth;
    }

    for (int i = 0; i < 2; ++i) {
        int x = i == 0 ? 0 : sw / 2;
        Color wash = i == 0 ? RGBA(18, 28, 48) : RGBA(42, 22, 18);
        DrawRectangle(x, 0, sw / 2, sh, wash);
        if (i == 1) {
            DrawRectangle(sw / 2 - 2, 0, 4, sh, RGBA(0, 0, 0, 180));
        }

        const CharacterDef& def = GetCharacter(static_cast<CharacterId>(picked[i]));
        Color label = i == 0 ? RGBA(120, 180, 255) : RGBA(255, 160, 90);
        int margin = Ui(8);
        int textMax = sw / 2 - margin * 2;
        int labelSize = FitFont(i == 0 ? "PLAYER 1" : "PLAYER 2", Ui(22), textMax);
        int nameSize = FitFont(def.name, Ui(32), textMax);
        int blurbSize = FitFont(def.blurb, Ui(16), textMax);
        int y = Ui(20) + Ui(6);
        DrawOutlined(i == 0 ? "PLAYER 1" : "PLAYER 2", x + margin, y, labelSize, label);
        y += labelSize + Ui(2);
        DrawOutlined(def.name, x + margin, y, nameSize, def.accent);
        y += nameSize + Ui(2);
        DrawText(def.blurb, x + margin, y, blurbSize, RGBA(230, 230, 230));
        y += blurbSize + Ui(4);

        const char* hint = i == 0
            ? (locked[i] ? "Q  UNLOCK" : "A/D CHOOSE   E LOCK")
            : (locked[i] ? "RIGHT SHIFT UNLOCK" : "ARROWS CHOOSE   / LOCK");
        int hintSize = FitFont(hint, Ui(16), textMax);
        int statSize = FitFont("SPEED", Ui(14), textMax / 3);
        int row = statSize + Ui(4);
        int barH = Ui(12);
        int weaponSize = FitFont(def.weaponName, Ui(16), textMax);
        int specialSize = FitFont(def.specialName, Ui(16), textMax);
        int bottom = sh - margin - hintSize;
        int specialY = bottom - specialSize - Ui(2);
        int weaponY = specialY - weaponSize - Ui(2);
        int statY = weaponY - row * 3;

        int statX = x + margin;
        int labelW = MeasureText("SPEED", statSize) + Ui(4);
        int barW = textMax - labelW;
        if (barW < Ui(40)) {
            barW = Ui(40);
        }
        DrawText("SPEED", statX, statY, statSize, RGBA(180, 180, 180));
        DrawBar(statX + labelW, statY, barW, barH, def.moveSpeed / maxSpeed, def.accent, RGBA(20, 20, 24));
        DrawText("JUMP", statX, statY + row, statSize, RGBA(180, 180, 180));
        DrawBar(statX + labelW, statY + row, barW, barH, def.jumpSpeed / maxJump, def.accent, RGBA(20, 20, 24));
        DrawText("HP", statX, statY + row * 2, statSize, RGBA(180, 180, 180));
        DrawBar(statX + labelW, statY + row * 2, barW, barH, def.maxHealth / maxHp, def.accent, RGBA(20, 20, 24));
        DrawText(def.weaponName, statX, weaponY, weaponSize, RGBA(255, 230, 160));
        DrawText(def.specialName, statX, specialY, specialSize, RGBA(255, 160, 120));
        DrawText(hint, statX, bottom, hintSize, RGBA(200, 200, 210));

        float gapTop = static_cast<float>(y);
        float gapBottom = static_cast<float>(statY - Ui(4));
        float feetY = gapTop + (gapBottom - gapTop) * 0.82f;
        float preview = (gapBottom - gapTop) / 70.f;
        if (preview < 3.f) preview = 3.f;
        if (preview > 7.f) preview = 7.f;
        Vector2 feet = V2(x + sw * 0.25f, feetY + sinf(clock * 3.f + i) * Ui(2));
        DrawBro(def.id, feet, i == 0 ? 1.f : -1.f, clock * 5.f, false, false,
                locked[i] ? 0.55f : 1.f, 1.f, i, false, preview);

        if (locked[i]) {
            int readySize = FitFont("READY", Ui(48), textMax);
            DrawOutlinedCentered("READY", x + sw / 4, static_cast<int>(feetY - readySize), readySize,
                                 RGBA(120, 255, 140));
        }
    }

    int arenaSize = FitFont(Arena::NameOf(arenaCursor), Ui(20), sw / 2);
    DrawOutlinedCentered(Arena::NameOf(arenaCursor), sw / 2, Ui(2), arenaSize, RGBA(255, 220, 140));
    if (locked[0] && locked[1]) {
        int ready = FitFont("GET READY", Ui(28), sw / 2);
        DrawOutlinedCentered("GET READY", sw / 2, sh / 2 - ready, ready, RGBA(255, 255, 255));
    }
}

void Game::DrawMatch() {
    ClearBackground(arena.SkyTop());

    BeginMode2D(camera.View(GetScreenWidth(), GetScreenHeight()));
    arena.Draw(camera.Target());
    // Corpses first so a living bro draws on top.
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < 2; ++i) {
            bool dead = !players[i].alive;
            if ((pass == 0 && dead) || (pass == 1 && !dead)) {
                players[i].Draw();
            }
        }
    }
    projectiles.Draw();
    particles.Draw();
    particles.DrawFloaters();
    EndMode2D();

    DrawHud();
    DrawBanner();

    if (screenFlash > 0.01f) {
        unsigned char a = static_cast<unsigned char>(Clampf(screenFlash, 0.f, 1.f) * 80.f);
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), RGBA(255, 90, 40, a));
    }
}

void Game::DrawHud() {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    int edge = Ui(4);
    int nameSize = Ui(18);
    int barH = Ui(16);
    int barW = sw / 2 - edge * 3;
    int maxBar = Ui(250);
    if (barW > maxBar) {
        barW = maxBar;
    }
    int pip = Ui(10);
    int pipGap = Ui(4);
    int blockH = nameSize + Ui(2) + barH + Ui(3) + pip + Ui(3) + Ui(10);

    for (int i = 0; i < 2; ++i) {
        const Player& player = players[i];
        const CharacterDef& def = player.Def();
        bool left = i == 0;
        int x = left ? edge : sw - edge - barW;
        Color tag = left ? RGBA(120, 180, 255) : RGBA(255, 160, 90);
        const char* badge = left ? "P1" : "P2";
        int badgeSize = FitFont(badge, nameSize, barW / 4);
        int badgeW = MeasureText(badge, badgeSize);
        int broSize = FitFont(def.name, nameSize, barW - badgeW - Ui(4));

        DrawText(badge, x, edge, badgeSize, tag);
        DrawText(def.name, x + badgeW + Ui(3), edge, broSize, def.accent);

        float pct = player.alive ? Clampf(player.health / def.maxHealth, 0.f, 1.f) : 0.f;
        Color hp = pct < 0.3f ? RGBA(220, 48, 48) : def.accent;
        int barY = edge + nameSize + Ui(2);
        DrawBar(x, barY, barW, barH, pct, hp, RGBA(16, 12, 14));
        char hpText[16];
        std::snprintf(hpText, sizeof(hpText), "%.0f", player.alive ? player.health : 0.f);
        int hpSize = FitFont(hpText, Ui(12), barW / 3);
        DrawText(hpText, x + Ui(2), barY + (barH - hpSize) / 2, hpSize, WHITE);

        int pipY = barY + barH + Ui(3);
        for (int k = 0; k < kKillsToWin; ++k) {
            int px = x + k * (pip + pipGap);
            Color pipColor = k < player.kills ? RGBA(255, 70, 70) : RGBA(40, 32, 36);
            DrawRectangle(px, pipY, pip, pip, pipColor);
        }
        char kills[24];
        std::snprintf(kills, sizeof(kills), "%d / %d", player.kills, kKillsToWin);
        int killsSize = FitFont(kills, Ui(14), barW / 2);
        DrawText(kills, x + kKillsToWin * (pip + pipGap) + Ui(2), pipY, killsSize, RGBA(230, 230, 230));

        float ready = def.specialCooldown <= 0.f
            ? 1.f
            : 1.f - Clampf(player.specialCooldown / def.specialCooldown, 0.f, 1.f);
        int specY = pipY + pip + Ui(3);
        const char* spec = left ? "Q" : "RS";
        int specSize = FitFont(spec, Ui(12), Ui(20));
        int specW = MeasureText(spec, specSize) + Ui(2);
        DrawText(spec, x, specY, specSize, RGBA(180, 180, 180));
        DrawBar(x + specW, specY, barW - specW, Ui(8), ready,
                ready > 0.99f ? RGBA(120, 255, 160) : RGBA(180, 140, 70), RGBA(16, 12, 14));

        if (!player.alive) {
            int downSize = FitFont("DOWN", Ui(16), barW / 2);
            DrawText("DOWN", x, specY + Ui(10), downSize, RGBA(255, 80, 80));
        }
    }

    int arenaSize = FitFont(arena.Name(), Ui(20), sw / 2);
    int goalSize = FitFont("FIRST TO 5", Ui(14), sw / 2);
    DrawOutlinedCentered(arena.Name(), sw / 2, blockH + Ui(2), arenaSize, RGBA(255, 230, 180));
    DrawOutlinedCentered("FIRST TO 5", sw / 2, blockH + arenaSize + Ui(2), goalSize, RGBA(255, 200, 140));

    if (hintTimer > 0.f && state != GameState::MatchOver) {
        int pauseSize = FitFont("ESC PAUSE", Ui(14), sw / 2);
        DrawOutlinedCentered("ESC PAUSE", sw / 2, sh - pauseSize - Ui(4), pauseSize, RGBA(200, 200, 210, 180));
    }
}

void Game::DrawBanner() {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    int maxW = sw - Ui(16);
    if (countdown > 0.f) {
        int n = static_cast<int>(ceilf(countdown));
        if (n < 1) n = 1;
        if (n > 3) n = 3;
        char num[2] = {static_cast<char>('0' + n), '\0'};
        Color c = n == 3 ? RGBA(255, 220, 80) : (n == 2 ? RGBA(255, 150, 60) : RGBA(255, 70, 70));
        int size = FitFont(num, Ui(120), maxW);
        DrawOutlinedCentered(num, sw / 2, sh / 2 - size / 2, size, c);
    } else if (fightBanner > 0.f) {
        int size = FitFont("FIGHT", Ui(72), maxW);
        DrawOutlinedCentered("FIGHT", sw / 2, sh / 2 - size / 2, size, RGBA(255, 240, 200));
    }

    if (state == GameState::RoundOver && banner[0] != '\0') {
        int size = FitFont(banner, Ui(48), maxW);
        DrawOutlinedCentered(banner, sw / 2, sh / 2 - size - Ui(24), size, bannerColor);
    }

    if (paused && state != GameState::MatchOver) {
        DrawRectangle(0, 0, sw, sh, RGBA(0, 0, 0, 120));
        int size = FitFont("PAUSED", Ui(64), maxW);
        int sub = FitFont("ESC TO RESUME", Ui(22), maxW);
        DrawOutlinedCentered("PAUSED", sw / 2, sh / 2 - size, size, WHITE);
        DrawOutlinedCentered("ESC TO RESUME", sw / 2, sh / 2 + Ui(8), sub, RGBA(220, 220, 220));
    }

    if (state == GameState::MatchOver) {
        DrawRectangle(0, 0, sw, sh, RGBA(0, 0, 0, 150));
        const char* title = winner >= 0 ? players[winner].Def().name : "DRAW";
        Color c = winner >= 0 ? players[winner].Def().accent : WHITE;
        int titleSize = FitFont(title, Ui(64), maxW);
        int subSize = FitFont("WINS THE DUEL", Ui(28), maxW);
        char line[64];
        std::snprintf(line, sizeof(line), "P1  %d    -    %d  P2", players[0].kills, players[1].kills);
        int scoreSize = FitFont(line, Ui(24), maxW);
        int rematchSize = FitFont("ENTER  REMATCH", Ui(20), maxW);
        int backSize = FitFont("BACKSPACE  CHANGE BROS", Ui(20), maxW);
        int y = sh / 2 - (titleSize + subSize + scoreSize + rematchSize + backSize) / 2;
        DrawOutlinedCentered(title, sw / 2, y, titleSize, c);
        y += titleSize + Ui(2);
        DrawOutlinedCentered("WINS THE DUEL", sw / 2, y, subSize, RGBA(255, 230, 180));
        y += subSize + Ui(4);
        DrawOutlinedCentered(line, sw / 2, y, scoreSize, WHITE);
        y += scoreSize + Ui(6);
        DrawOutlinedCentered("ENTER  REMATCH", sw / 2, y, rematchSize, RGBA(200, 255, 200));
        y += rematchSize + Ui(2);
        DrawOutlinedCentered("BACKSPACE  CHANGE BROS", sw / 2, y, backSize, RGBA(200, 210, 255));
    }
}

}  // namespace bro
