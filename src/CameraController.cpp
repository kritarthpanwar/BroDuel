#include "CameraController.h"

namespace bro {

void CameraController::Reset(Vector2 focus) {
    target = focus;
    zoom = 1.f;
    trauma = 0.f;
    shake = V2(0.f, 0.f);
}

void CameraController::AddTrauma(float amount) {
    trauma = Clampf(trauma + amount, 0.f, 1.f);
}

void CameraController::Update(Vector2 a, Vector2 b, Rectangle world, float dt, int screenW, int screenH) {
    Vector2 mid = V2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f - 24.f);
    float dx = fabsf(a.x - b.x);
    float dy = fabsf(a.y - b.y);

    // Pad the pair so neither bro sits under the HUD, then zoom to fit.
    float wantZoom = static_cast<float>(screenW) / (dx + dy * 0.55f + 620.f);
    float zoomY = static_cast<float>(screenH) / (dy + 460.f);
    if (zoomY < wantZoom) {
        wantZoom = zoomY;
    }
    wantZoom = Clampf(wantZoom, 0.62f, 1.32f);

    float blend = 1.f - expf(-dt * 5.f);
    target.x = Lerpf(target.x, mid.x, blend);
    target.y = Lerpf(target.y, mid.y, blend);
    zoom = Lerpf(zoom, wantZoom, blend);

    float viewW = static_cast<float>(screenW) / zoom;
    float viewH = static_cast<float>(screenH) / zoom;
    float minX = world.x + viewW * 0.5f;
    float maxX = world.x + world.width - viewW * 0.5f;
    if (minX > maxX) {
        target.x = world.x + world.width * 0.5f;
    } else {
        target.x = Clampf(target.x, minX, maxX);
    }

    float minY = world.y + viewH * 0.5f - 30.f;
    float maxY = world.y + world.height - viewH * 0.5f + 10.f;
    if (minY > maxY) {
        target.y = world.y + world.height * 0.42f;
    } else {
        target.y = Clampf(target.y, minY, maxY);
    }

    trauma -= dt * 1.7f;
    if (trauma < 0.f) {
        trauma = 0.f;
    }
    if (trauma > 0.001f) {
        float mag = trauma * trauma;
        float ang = Rand01() * 6.2831853f;
        shake = V2(cosf(ang) * mag * 18.f, sinf(ang) * mag * 12.f);
    } else {
        shake = V2(0.f, 0.f);
    }
}

Camera2D CameraController::View(int screenW, int screenH) const {
    Camera2D camera{};
    camera.target = target;
    camera.offset = V2(screenW * 0.5f + shake.x, screenH * 0.5f + shake.y);
    camera.rotation = shake.x * 0.05f;
    camera.zoom = zoom;
    return camera;
}

}  // namespace bro
