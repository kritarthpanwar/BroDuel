#pragma once

// Top-level state machine: Menu -> CharacterSelect -> Playing <-> RoundOver -> MatchOver.
// Playing is the live fight. RoundOver is a short banner after a kill while the
// match keeps running. MatchOver freezes the action on first to 5.

#include "Arena.h"
#include "CameraController.h"
#include "ParticleSystem.h"
#include "Player.h"
#include "Projectile.h"
#include "systems/Combat.h"
#include "systems/Input.h"
#include "utils/AudioBank.h"

namespace bro {

class Game {
public:
    Game() = default;
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void Run();

private:
    void Update(float dt);
    void Draw();

    void UpdateMenu(float dt);
    void UpdateSelect(float dt);
    void UpdateMatch(float dt);
    void UpdateMatchOver(float dt);

    void DrawMenu();
    void DrawSelect();
    void DrawMatch();
    void DrawHud();
    void DrawBanner();

    void StartMatch();
    void RespawnPlayer(int index);
    void HandleCombatEvents(const CombatEvents& events);
    void SeparatePlayers();

    GameState state = GameState::Menu;
    Player players[2];
    PlayerInput inputs[2];
    int picked[2] = {0, 1};
    bool locked[2] = {false, false};
    float readyDelay = 0.f;

    int arenaCursor = 0;
    Arena arena;
    ProjectilePool projectiles;
    ParticleSystem particles;
    CameraController camera;
    AudioBank audio;

    float countdown = 0.f;
    float fightBanner = 0.f;
    float overlayTimer = 0.f;
    float hintTimer = 0.f;
    float clock = 0.f;
    float hitStop = 0.f;
    float screenFlash = 0.f;
    int winner = -1;
    bool paused = false;
    char banner[80]{};
    Color bannerColor = {255, 255, 255, 255};
};

}  // namespace bro
