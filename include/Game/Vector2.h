#ifndef GAME_VECTOR2_H
#define GAME_VECTOR2_H

#include "layout_check.h"

struct Vector2 {
    Vector2() {}
    Vector2(float x_, float y_) : x(x_), y(y_) {}

    /* 0x00 */ float x;
    /* 0x04 */ float y;
};
CHECK_SIZEOF(Vector2, 0x8);

#endif
