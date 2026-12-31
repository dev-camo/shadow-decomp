#ifndef GAME_MATH_ANGLECONVERSION_H
#define GAME_MATH_ANGLECONVERSION_H

#include "Game/Math/SharedConstants.h"

/* Angle helpers shared by game units. The header name is not original. */

/* Converts degrees to radians (name inferred). The PS2 release (SLUS-21261) has a copy at
 * 0x2B2B40. */
inline float DegreesToRadians(float degrees) {
    return degrees * (g_pi / 180.0f);
}

/* Converts radians to degrees (name inferred, the counterpart of DegreesToRadians).
 * Matching workaround: the helper is inferred. In DevilDoomCtrlUnit_WingControl's command
 * handler the original multiplies the argument by the quotient (fmuls with the argument first).
 * BkLarva's model placement (0x8018B12C, USA (GUPE8P)) and SetAngleCommand's text (0x801DBB70)
 * compute 180 / pi before they load an angle. This call gives both orders and the expression
 * written out in place does not. Revisit if the original angle helpers are found. */
inline float RadiansToDegrees(float radians) {
    return radians * (180.0f / g_pi);
}

/* Does the same through DegreesToRadians (name inferred). An inline function whose uses all stay
 * calls because of the call in it; its only linked copy (USA (GUPE8P) 0x8000AB90) stands behind its
 * first two calls. The PS2 release expands it and calls the copy of DegreesToRadians instead: 22 of
 * the 24 functions that call it here do so there as often, and the other two convert in place. */
inline float ToRadians(float degrees) {
    return DegreesToRadians(degrees);
}

#endif
