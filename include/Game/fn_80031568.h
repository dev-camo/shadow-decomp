#ifndef GAME_FN_80031568_H
#define GAME_FN_80031568_H

#include <cmath>

extern "C" {

/* Stores the sine and the cosine of angle through the two pointers (behaviour from its body).
 * Inline: the PS2 release (SLUS-21261) has it expanded in fn_80031504 (0x29B020), and so has the E3
 * 2005 prototype (G9SJ8P) in RotateZ. The original calls it wherever it is used, because its calls
 * of sinf and cosf could be expanded as well; its copy (USA (GUPE8P) 0x80031568) stands behind
 * fn_80031504, its first caller in the game. */
inline void fn_80031568(float *sine, float *cosine, float angle) {
    *sine = sinf(angle);
    *cosine = cosf(angle);
}

} // extern "C"

#endif
