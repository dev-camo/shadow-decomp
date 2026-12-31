#ifndef GAME_MATH_SINECOSINE_H
#define GAME_MATH_SINECOSINE_H

#include <cmath>

/* Stores the sine and the cosine of angle (in radians) through the two pointers, which must be
 * non-null, unchecked (name inferred). Inline: the PS2 release (SLUS-21261) has it expanded in
 * GetDirectionSineCosine (0x29B020), and so has the E3 2005 prototype (G9SJ8P) in RotateZ. The
 * original calls it wherever it is used, because its calls of sinf and cosf could be expanded as
 * well; its copy (USA (GUPE8P) 0x80031568) stands behind GetDirectionSineCosine, its first caller
 * in the game. */
inline void GetSineCosine(float *sine, float *cosine, float angle) {
    *sine = sinf(angle);
    *cosine = cosf(angle);
}

#endif
