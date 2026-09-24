#pragma once

// Tile arena.
//
// Solids stop movement. Crates are solids that lose HP from explosions and
// heavy weapons (shotgun pellets, rocket punch) and then become empty.
// Platforms are one-way surfaces: they catch a bro falling onto them and
// can be dropped through by holding crouch. The kill plane is below the map,
// so a blown-out floor tile is a real pit.

#include "utils/Types.h"

#include <vector>

namespace bro {

class ParticleSystem;

struct ArenaTheme {
    const char* name;
    Color skyTop;
    Color skyBottom;
    Color metal;
    Color metalEdge;
    Color crate;
    Color crateDark;
    Color platform;
    Color parallax;
};

struct TileHit {
    bool hit = false;
    bool destructible = false;
    int x = 0;
    int y = 0;
};

class Arena {
public:
    static constexpr int kCount = 3;

    void Load(int index);
    static const char* NameOf(int index);

    const char* Name() const { return theme.name; }
    Color SkyTop() const { return theme.skyTop; }
    int Width() const { return width; }
    int Height() const { return height; }
    float PixelWidth() const { return static_cast<float>(width) * kTileSize; }
    float PixelHeight() const { return static_cast<float>(height) * kTileSize; }
    Rectangle Bounds() const { return Rectangle{0.f, 0.f, PixelWidth(), PixelHeight()}; }

    // Feet position (bottom-center) where a bro should spawn.
    Vector2 SpawnFeet(int playerIndex) const;

    bool OverlapsSolid(Rectangle box) const;
    TileHit CircleHit(Vector2 center, float radius) const;

    // Move-and-slide against blocking tiles. Platforms are resolved only
    // while falling, and only if the feet were above the surface last frame.
    void ResolveX(Vector2& pos, Vector2& vel, float w, float h) const;
    void ResolveY(Vector2& pos, Vector2& vel, float w, float h, float prevBottom,
                  bool dropThrough, bool& onGround, bool& onPlatform) const;

    // Dash helper: walks the hitbox along +X or -X and stops before a solid.
    Vector2 MoveUntilSolid(Vector2 topLeft, float w, float h, float dirX, float distance) const;

    bool DamageTile(int tx, int ty, int amount, ParticleSystem& particles);
    void DestroyInRadius(Vector2 center, float radius, ParticleSystem& particles);

    void Draw(Vector2 cameraTarget) const;

private:
    struct Tile {
        TileType type = TileType::Empty;
        unsigned char hp = 0;
    };

    bool InBounds(int x, int y) const;
    bool Blocks(int x, int y) const;
    bool IsPlatform(int x, int y) const;
    const Tile* TryGet(int x, int y) const;
    Tile* TryGet(int x, int y);

    void Clear(int w, int h);
    void Set(int x, int y, TileType type, int hp);
    void Fill(int x, int y, int w, int h, TileType type, int hp);
    void AddPlatform(int x, int y, int w);
    void BuildShell(bool floor);
    void BuildPit();
    void BuildScaffold();
    void BuildBunker();

    int width = 0;
    int height = 0;
    std::vector<Tile> tiles;
    Vector2 spawns[2]{};
    ArenaTheme theme{};
};

}  // namespace bro
