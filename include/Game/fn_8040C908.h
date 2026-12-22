#ifndef GAME_FN_8040C908_H
#define GAME_FN_8040C908_H

#include "Game/fn_8040_vector_types.h"

extern "C" {

/* Quaternion operations (behaviours inferred); original names and member scope are unknown. */
/* Sets the four components to 0, 0, 0, 1. */
void fn_8040C908(Quat *result);
/* Scales all four input components. */
Quat fn_8040C924(const Quat *input, float scale);
/* If squared length >= 1e-5, scales each component by 1.0f / sqrt(squared length);
 * otherwise sets all components to zero (behaviour inferred). */
void fn_8040C958(Quat *value);
/* Hamilton product of two four-component quaternions. */
Quat fn_8040CA10(const Quat *left, const Quat *right);
}

/* Matching workaround: Quat has no operators in the recovered headers; these stand in for
 * the original's. Units that use them emit weak out-of-line copies (USA (GUPE8P) 0x8020B9F4 and
 * 0x8020B9C8 in ThrowBomb's file); ThrowBomb and EggPierrot call those copies. Revisit when the
 * original's vector header is recovered. */
inline Quat operator*(const Quat &left, const Quat &right) {
    return fn_8040CA10(&left, &right);
}

inline Quat operator*(const Quat &vector, float scale) {
    return fn_8040C924(&vector, scale);
}

#endif
