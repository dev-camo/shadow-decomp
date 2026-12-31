#ifndef GAME_MATH_VIEWANGLES_H
#define GAME_MATH_VIEWANGLES_H

#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* The horizontal (x) and the vertical (y) view angle of a camera, in radians (name inferred).
 *
 * This is not Vector2, although both are two floats: the linker keeps one copy of an inline
 * function, and the game has two of the constructor, USA (GUPE8P) 0x80171D6C for the view angles
 * and 0x80272E70 for Vector2. The PS2 release (SLUS-21261) has two of the constructor (0x31BDD0 and
 * 0x3186B0) and two of the assignment (0x2B2F30 and 0x31AFF0). It is not Angle2 (Angle.h)
 * either, whose default constructor sets both angles to zero: with such a constructor the code of
 * CameraScreenManager's constructor changes (tested). */
struct ViewAngles {
    ViewAngles() {}
    ViewAngles(float x_, float y_) : x(x_), y(y_) {}

    /* 0x0 */ float x;
    /* 0x4 */ float y;
};
CHECK_SIZEOF(ViewAngles, 0x8);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
