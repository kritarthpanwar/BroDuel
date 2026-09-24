#include "Arena.h"

#include "ParticleSystem.h"

namespace bro {

namespace {

ArenaTheme ThemePit() {
    ArenaTheme t{};
    t.name = "BLOOD PIT";
    t.skyTop = RGBA(42, 16, 28);
    t.skyBottom = RGBA(78, 28, 32);
    t.metal = RGBA(58, 52, 60);
    t.metalEdge = RGBA(110, 100, 108);
    t.crate = RGBA(148, 84, 48);
    t.crateDark = RGBA(96, 52, 32);
    t.platform = RGBA(170, 150, 120);
    t.parallax = RGBA(28, 12, 20);
    return t;
}

ArenaTheme ThemeScaffold() {
    ArenaTheme t{};
    t.name = "SCAFFOLD";
    t.skyTop = RGBA(14, 18, 36);
    t.skyBottom = RGBA(28, 36, 64);
    t.metal = RGBA(64, 72, 86);
    t.metalEdge = RGBA(140, 156, 176);
    t.crate = RGBA(120, 96, 64);
    t.crateDark = RGBA(72, 56, 36);
    t.platform = RGBA(180, 190, 200);
    t.parallax = RGBA(10, 14, 28);
    return t;
}

ArenaTheme ThemeBunker() {
    ArenaTheme t{};
    t.name = "BUNKER";
    t.skyTop = RGBA(16, 28, 22);
    t.skyBottom = RGBA(32, 48, 34);
    t.metal = RGBA(54, 62, 56);
    t.metalEdge = RGBA(120, 138, 118);
    t.crate = RGBA(132, 110, 62);
    t.crateDark = RGBA(78, 62, 34);
    t.platform = RGBA(150, 168, 140);
    t.parallax = RGBA(12, 22, 16);
    return t;
}

}  // namespace

const char* Arena::NameOf(int index) {
    switch (index % kCount) {
        case 0: return "BLOOD PIT";
        case 1: return "SCAFFOLD";
        default: return "BUNKER";
    }
}

void Arena::Load(int index) {
    switch (index % kCount) {
        case 0: BuildPit(); break;
        case 1: BuildScaffold(); break;
        default: BuildBunker(); break;
    }
}

bool Arena::InBounds(int x, int y) const {
    return x >= 0 && y >= 0 && x < width && y < height;
}

const Arena::Tile* Arena::TryGet(int x, int y) const {
    if (!InBounds(x, y)) {
        return nullptr;
    }
    return &tiles[static_cast<size_t>(y * width + x)];
}

Arena::Tile* Arena::TryGet(int x, int y) {
    if (!InBounds(x, y)) {
        return nullptr;
    }
    return &tiles[static_cast<size_t>(y * width + x)];
}

// Out-of-bounds left/right/above acts as a wall so bros stay in the stage.
// Below the map is open air: that is the kill plane.
bool Arena::Blocks(int x, int y) const {
    if (x < 0 || x >= width || y < 0) {
        return true;
    }
    if (y >= height) {
        return false;
    }
    const Tile& tile = tiles[static_cast<size_t>(y * width + x)];
    return tile.type == TileType::Solid || tile.type == TileType::Crate;
}

bool Arena::IsPlatform(int x, int y) const {
    const Tile* tile = TryGet(x, y);
    return tile && tile->type == TileType::Platform;
}

void Arena::Clear(int w, int h) {
    width = w;
    height = h;
    tiles.assign(static_cast<size_t>(w * h), Tile{});
}

void Arena::Set(int x, int y, TileType type, int hp) {
    Tile* tile = TryGet(x, y);
    if (!tile) {
        return;
    }
    tile->type = type;
    tile->hp = static_cast<unsigned char>(hp < 0 ? 0 : (hp > 255 ? 255 : hp));
}

void Arena::Fill(int x, int y, int w, int h, TileType type, int hp) {
    for (int ty = y; ty < y + h; ++ty) {
        for (int tx = x; tx < x + w; ++tx) {
            Set(tx, ty, type, hp);
        }
    }
}

void Arena::AddPlatform(int x, int y, int w) {
    Fill(x, y, w, 1, TileType::Platform, 0);
}

void Arena::BuildShell(bool floor) {
    for (int x = 0; x < width; ++x) {
        Set(x, 0, TileType::Solid, 255);
        if (floor) {
            Set(x, height - 1, TileType::Solid, 255);
        }
    }
    for (int y = 0; y < height; ++y) {
        Set(0, y, TileType::Solid, 255);
        Set(width - 1, y, TileType::Solid, 255);
    }
}

void Arena::BuildPit() {
    theme = ThemePit();
    Clear(42, 18);
    BuildShell(true);

    // Low pads both sides, a high center catwalk, and crate cover on the floor.
    // 3 tiles (96px) above the floor — every bro can make that jump.
    // The center catwalk is 6 tiles up, so only Ninja reaches it from the ground.
    AddPlatform(5, 14, 8);
    AddPlatform(29, 14, 8);
    AddPlatform(15, 11, 12);

    Fill(10, 14, 3, 3, TileType::Crate, 3);
    Fill(29, 14, 3, 3, TileType::Crate, 3);
    Fill(18, 14, 6, 3, TileType::Crate, 3);

    spawns[0] = V2(4.5f * kTileSize, 17.f * kTileSize);
    spawns[1] = V2(37.5f * kTileSize, 17.f * kTileSize);
}

void Arena::BuildScaffold() {
    theme = ThemeScaffold();
    Clear(42, 18);
    BuildShell(true);

    // Three-high route. Each step is 3 tiles (96px), which every bro can jump
    // if they hold the button. Ninja can skip a floor.
    AddPlatform(4, 14, 10);
    AddPlatform(28, 14, 10);
    AddPlatform(13, 11, 16);
    AddPlatform(6, 8, 8);
    AddPlatform(28, 8, 8);

    Fill(19, 15, 4, 2, TileType::Crate, 3);
    // Indestructible spine so the middle of the stage never fully disappears.
    Fill(20, 12, 2, 5, TileType::Solid, 255);

    spawns[0] = V2(3.5f * kTileSize, 17.f * kTileSize);
    spawns[1] = V2(38.5f * kTileSize, 17.f * kTileSize);
}

void Arena::BuildBunker() {
    theme = ThemeBunker();
    Clear(42, 18);
    BuildShell(false);

    // Solid floor with a destructible plank bridge over a center pit.
    // Blowing the planks opens a kill hole.
    for (int x = 1; x < width - 1; ++x) {
        if (x >= 15 && x <= 26) {
            Set(x, 17, TileType::Crate, 3);
        } else {
            Set(x, 17, TileType::Solid, 255);
        }
    }
    Set(0, 17, TileType::Solid, 255);
    Set(width - 1, 17, TileType::Solid, 255);

    Fill(8, 14, 3, 3, TileType::Crate, 3);
    Fill(31, 14, 3, 3, TileType::Crate, 3);
    Fill(18, 14, 6, 3, TileType::Crate, 3);

    AddPlatform(2, 14, 5);
    AddPlatform(35, 14, 5);
    AddPlatform(11, 11, 5);
    AddPlatform(26, 11, 5);

    spawns[0] = V2(4.5f * kTileSize, 17.f * kTileSize);
    spawns[1] = V2(37.5f * kTileSize, 17.f * kTileSize);
}

Vector2 Arena::SpawnFeet(int playerIndex) const {
    int index = playerIndex == 0 ? 0 : 1;
    return spawns[index];
}

bool Arena::OverlapsSolid(Rectangle box) const {
    int x0 = static_cast<int>(floorf(box.x / kTileSize));
    int y0 = static_cast<int>(floorf(box.y / kTileSize));
    int x1 = static_cast<int>(floorf((box.x + box.width - 0.01f) / kTileSize));
    int y1 = static_cast<int>(floorf((box.y + box.height - 0.01f) / kTileSize));
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            if (Blocks(x, y)) {
                return true;
            }
        }
    }
    return false;
}

TileHit Arena::CircleHit(Vector2 center, float radius) const {
    TileHit result;
    int x0 = static_cast<int>(floorf((center.x - radius) / kTileSize));
    int y0 = static_cast<int>(floorf((center.y - radius) / kTileSize));
    int x1 = static_cast<int>(floorf((center.x + radius) / kTileSize));
    int y1 = static_cast<int>(floorf((center.y + radius) / kTileSize));
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            if (!Blocks(x, y)) {
                continue;
            }
            Rectangle tile{x * kTileSize, y * kTileSize, kTileSize, kTileSize};
            if (CheckCollisionCircleRec(center, radius, tile)) {
                result.hit = true;
                result.x = x;
                result.y = y;
                const Tile* t = TryGet(x, y);
                result.destructible = t && t->type == TileType::Crate;
                return result;
            }
        }
    }
    return result;
}

void Arena::ResolveX(Vector2& pos, Vector2& vel, float w, float h) const {
    for (int attempt = 0; attempt < 3; ++attempt) {
        if (!OverlapsSolid(Rectangle{pos.x, pos.y, w, h})) {
            return;
        }
        if (vel.x > 0.f) {
            int tx = static_cast<int>(floorf((pos.x + w - 0.01f) / kTileSize));
            pos.x = tx * kTileSize - w - 0.02f;
            vel.x = 0.f;
        } else if (vel.x < 0.f) {
            int tx = static_cast<int>(floorf(pos.x / kTileSize));
            pos.x = (tx + 1) * kTileSize + 0.02f;
            vel.x = 0.f;
        } else {
            float left = pos.x;
            float right = pos.x;
            bool freed = false;
            for (int i = 0; i < static_cast<int>(kTileSize); ++i) {
                left -= 1.f;
                if (!OverlapsSolid(Rectangle{left, pos.y, w, h})) {
                    pos.x = left;
                    freed = true;
                    break;
                }
                right += 1.f;
                if (!OverlapsSolid(Rectangle{right, pos.y, w, h})) {
                    pos.x = right;
                    freed = true;
                    break;
                }
            }
            if (!freed) {
                return;
            }
        }
    }
}

void Arena::ResolveY(Vector2& pos, Vector2& vel, float w, float h, float prevBottom,
                     bool dropThrough, bool& onGround, bool& onPlatform) const {
    onGround = false;
    onPlatform = false;

    if (vel.y > 0.f) {
        if (OverlapsSolid(Rectangle{pos.x, pos.y, w, h})) {
            int ty = static_cast<int>(floorf((pos.y + h - 0.01f) / kTileSize));
            pos.y = ty * kTileSize - h - 0.02f;
            vel.y = 0.f;
            onGround = true;
            return;
        }
        if (!dropThrough) {
            int x0 = static_cast<int>(floorf(pos.x / kTileSize));
            int x1 = static_cast<int>(floorf((pos.x + w - 0.01f) / kTileSize));
            int ty = static_cast<int>(floorf((pos.y + h - 0.01f) / kTileSize));
            for (int x = x0; x <= x1; ++x) {
                if (!IsPlatform(x, ty)) {
                    continue;
                }
                float top = ty * kTileSize;
                if (prevBottom <= top + 4.f && pos.y + h >= top) {
                    pos.y = top - h - 0.02f;
                    vel.y = 0.f;
                    onGround = true;
                    onPlatform = true;
                    return;
                }
            }
        }
    } else if (vel.y < 0.f) {
        if (OverlapsSolid(Rectangle{pos.x, pos.y, w, h})) {
            int ty = static_cast<int>(floorf(pos.y / kTileSize));
            pos.y = (ty + 1) * kTileSize + 0.02f;
            vel.y = 0.f;
        }
    }
}

Vector2 Arena::MoveUntilSolid(Vector2 topLeft, float w, float h, float dirX, float distance) const {
    Vector2 pos = topLeft;
    float traveled = 0.f;
    const float step = 4.f;
    float dir = dirX >= 0.f ? 1.f : -1.f;
    while (traveled < distance) {
        float stride = distance - traveled;
        if (stride > step) {
            stride = step;
        }
        Vector2 next = pos;
        next.x += dir * stride;
        if (OverlapsSolid(Rectangle{next.x, next.y, w, h})) {
            break;
        }
        pos = next;
        traveled += stride;
    }
    return pos;
}

bool Arena::DamageTile(int tx, int ty, int amount, ParticleSystem& particles) {
    Tile* tile = TryGet(tx, ty);
    if (!tile || tile->type != TileType::Crate || amount <= 0) {
        return false;
    }
    int hp = static_cast<int>(tile->hp) - amount;
    if (hp <= 0) {
        tile->type = TileType::Empty;
        tile->hp = 0;
        Vector2 center = V2((tx + 0.5f) * kTileSize, (ty + 0.5f) * kTileSize);
        particles.Debris(center, theme.crate);
        return true;
    }
    tile->hp = static_cast<unsigned char>(hp);
    return false;
}

void Arena::DestroyInRadius(Vector2 center, float radius, ParticleSystem& particles) {
    int x0 = static_cast<int>(floorf((center.x - radius) / kTileSize));
    int y0 = static_cast<int>(floorf((center.y - radius) / kTileSize));
    int x1 = static_cast<int>(floorf((center.x + radius) / kTileSize));
    int y1 = static_cast<int>(floorf((center.y + radius) / kTileSize));
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            Vector2 tileCenter = V2((x + 0.5f) * kTileSize, (y + 0.5f) * kTileSize);
            float dist = Len(Sub(tileCenter, center));
            if (dist <= radius) {
                // A direct hit deletes a crate. The edge of the blast only cracks it.
                int amount = dist < radius * 0.65f ? 3 : 1;
                DamageTile(x, y, amount, particles);
            }
        }
    }
}

void Arena::Draw(Vector2 cameraTarget) const {
    int skyX = -200;
    int skyY = -240;
    int skyW = static_cast<int>(PixelWidth()) + 400;
    int skyH = static_cast<int>(PixelHeight()) + 480;
    DrawRectangleGradientV(skyX, skyY, skyW, skyH, theme.skyTop, theme.skyBottom);

    // Distant silhouettes scroll slower than the stage (see comment in header
    // callers). Their world position is biased by the camera so they lag.
    for (int i = 0; i < 9; ++i) {
        float anchor = -80.f + i * 180.f;
        float x = anchor + cameraTarget.x * 0.42f;
        float h = 70.f + static_cast<float>(i % 4) * 28.f;
        float y = PixelHeight() - h - 36.f;
        DrawRectangle(static_cast<int>(x), static_cast<int>(y), 54, static_cast<int>(h), theme.parallax);
        DrawRectangle(static_cast<int>(x + 16), static_cast<int>(y - 22), 16, 22, theme.parallax);
    }

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const Tile& tile = tiles[static_cast<size_t>(y * width + x)];
            if (tile.type == TileType::Empty) {
                continue;
            }
            Rectangle rec{x * kTileSize, y * kTileSize, kTileSize, kTileSize};
            if (tile.type == TileType::Platform) {
                DrawRectangle(static_cast<int>(rec.x), static_cast<int>(rec.y),
                              static_cast<int>(rec.width), 7, theme.platform);
                for (int i = 4; i < static_cast<int>(kTileSize); i += 8) {
                    DrawRectangle(static_cast<int>(rec.x) + i, static_cast<int>(rec.y) + 2,
                                  3, 3, RGBA(40, 40, 40, 140));
                }
                continue;
            }

            Color body = tile.type == TileType::Crate ? theme.crate : theme.metal;
            if (tile.type == TileType::Crate && tile.hp <= 1) {
                body = theme.crateDark;
            }
            DrawRectangleRec(rec, body);
            DrawRectangle(static_cast<int>(rec.x), static_cast<int>(rec.y),
                          static_cast<int>(rec.width), 3,
                          tile.type == TileType::Crate ? RGBA(210, 160, 110, 180) : theme.metalEdge);

            if (tile.type == TileType::Crate) {
                DrawRectangle(static_cast<int>(rec.x), static_cast<int>(rec.y + 15),
                              static_cast<int>(rec.width), 2, theme.crateDark);
                DrawRectangle(static_cast<int>(rec.x + 15), static_cast<int>(rec.y),
                              2, static_cast<int>(rec.height), theme.crateDark);
                if (tile.hp < 3) {
                    DrawLine(static_cast<int>(rec.x + 4), static_cast<int>(rec.y + 6),
                             static_cast<int>(rec.x + 20), static_cast<int>(rec.y + 26),
                             RGBA(40, 24, 16, 200));
                }
                if (tile.hp < 2) {
                    DrawLine(static_cast<int>(rec.x + 24), static_cast<int>(rec.y + 4),
                             static_cast<int>(rec.x + 8), static_cast<int>(rec.y + 22),
                             RGBA(40, 24, 16, 200));
                }
            } else if (((x + y) & 1) == 0) {
                DrawRectangle(static_cast<int>(rec.x + 6), static_cast<int>(rec.y + 10), 4, 4,
                              RGBA(30, 28, 32, 180));
            }
        }
    }
}

}  // namespace bro
