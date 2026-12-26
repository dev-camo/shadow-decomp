#ifndef GAME_UNKVIEWANGLES_80171D6C_H
#define GAME_UNKVIEWANGLES_80171D6C_H

#include "layout_check.h"

/* The horizontal and the vertical view angle of a camera, in radians (placeholder name after the
 * constructor's copy at USA (GUPE8P) 0x80171D6C; the original class is unknown).
 *
 * This is not Vector2, although both are two floats: the linker keeps one copy of an inline
 * function, and the game has two of the constructor, 0x80171D6C for the view angles and 0x80272E70
 * for Vector2. The PS2 release (SLUS-21261) has two of the constructor (0x31BDD0 and 0x3186B0) and
 * two of the assignment (0x2B2F30 and 0x31AFF0). It may be the same class as UnkRotation2
 * (Game/Vector3.h), which also holds two angles; nothing found so far tells. */
struct UnkViewAngles_80171D6C {
    UnkViewAngles_80171D6C() {}
    UnkViewAngles_80171D6C(float x_, float y_) : x(x_), y(y_) {}

    /* 0x0 */ float x;
    /* 0x4 */ float y;
};
CHECK_SIZEOF(UnkViewAngles_80171D6C, 0x8);

#endif
