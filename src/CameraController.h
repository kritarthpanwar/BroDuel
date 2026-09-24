#pragma once

// Camera keeps both bros inside the view. Zoom widens as they separate and
// eases back in during close fights. Trauma from explosions drives the shake;
// the offset is in screen pixels so it stays the same strength at any zoom.

#include "utils/Types.h"

namespace bro {

class CameraController {
public:
    void Reset(Vector2 focus);
    void AddTrauma(float amount);
    void Update(Vector2 a, Vector2 b, Rectangle world, float dt, int screenW, int screenH);
    Camera2D View(int screenW, int screenH) const;
    Vector2 Target() const { return target; }

private:
    Vector2 target{};
    float zoom = 1.f;
    float trauma = 0.f;
    Vector2 shake{};
};

}  // namespace bro
