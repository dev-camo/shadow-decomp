#include "Game/fn_8040DB6C.h"

void Fn8040DD24State::Reset() {
    held = notHeld = pressed = released = 0;
    stick.x = stick.y = 0.0f;
    stick.raw[0] = stick.raw[1] = 0;
    substick.x = substick.y = 0.0f;
    substick.raw[0] = substick.raw[1] = 0;
}

Fn8040DD24State::Fn8040DD24State() {
    held = 0;
    notHeld = 0;
    pressed = 0;
    released = 0;
    stick.x = 0.0f;
    stick.y = 0.0f;
    stick.raw[0] = 0;
    stick.raw[1] = 0;
    substick.x = 0.0f;
    substick.y = 0.0f;
    substick.raw[0] = 0;
    substick.raw[1] = 0;
}
