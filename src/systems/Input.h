#pragma once

// Local two-player keyboard map. Both bros share one keyboard.
//
// P1: WASD move, W jump, S crouch, E shoot, Q special.
// P2: arrows move, Up jump, Down crouch, / shoot, Right Shift special.
//
// The slash key is the unshifted "/" on a US layout (not "?").
// Keypad divide is accepted as a second bind for the same action.

#include "utils/Types.h"

namespace bro {

struct PlayerInput {
    float move = 0.f;          // -1, 0, or 1
    bool jumpPressed = false;  // edge
    bool jumpHeld = false;
    bool crouch = false;
    bool shootPressed = false;
    bool shootHeld = false;
    bool specialPressed = false;
    bool leftPressed = false;   // character-select edges
    bool rightPressed = false;
};

inline PlayerInput ReadPlayerInput(int index) {
    PlayerInput in;
    if (index == 0) {
        if (IsKeyDown(KEY_A)) in.move -= 1.f;
        if (IsKeyDown(KEY_D)) in.move += 1.f;
        in.jumpPressed = IsKeyPressed(KEY_W);
        in.jumpHeld = IsKeyDown(KEY_W);
        in.crouch = IsKeyDown(KEY_S);
        in.shootPressed = IsKeyPressed(KEY_E);
        in.shootHeld = IsKeyDown(KEY_E);
        in.specialPressed = IsKeyPressed(KEY_Q);
        in.leftPressed = IsKeyPressed(KEY_A);
        in.rightPressed = IsKeyPressed(KEY_D);
    } else {
        if (IsKeyDown(KEY_LEFT)) in.move -= 1.f;
        if (IsKeyDown(KEY_RIGHT)) in.move += 1.f;
        in.jumpPressed = IsKeyPressed(KEY_UP);
        in.jumpHeld = IsKeyDown(KEY_UP);
        in.crouch = IsKeyDown(KEY_DOWN);
        bool slashEdge = IsKeyPressed(KEY_SLASH) || IsKeyPressed(KEY_KP_DIVIDE);
        bool slashDown = IsKeyDown(KEY_SLASH) || IsKeyDown(KEY_KP_DIVIDE);
        in.shootPressed = slashEdge;
        in.shootHeld = slashDown;
        in.specialPressed = IsKeyPressed(KEY_RIGHT_SHIFT);
        in.leftPressed = IsKeyPressed(KEY_LEFT);
        in.rightPressed = IsKeyPressed(KEY_RIGHT);
    }
    return in;
}

}  // namespace bro
