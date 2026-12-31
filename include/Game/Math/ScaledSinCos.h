#ifndef GAME_MATH_SCALEDSINCOS_H
#define GAME_MATH_SCALEDSINCOS_H

#include <cmath>

/* Sets *sine and *cosine to scale times the sine and cosine of angle (name and behaviour inferred;
 * header name is not original). The callers do not expand it: each calling unit emits a weak copy
 * and the link keeps the copy in ElecCircuitEntrance.cpp (USA (GUPE8P) 0x801F8040). */
inline void ScaledSinCos(float *sine, float *cosine, float angle, float scale) {
    *sine = scale * std::sin(angle);
    *cosine = scale * std::cos(angle);
}

#endif
