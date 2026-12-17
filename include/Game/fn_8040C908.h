#ifndef GAME_FN_8040C908_H
#define GAME_FN_8040C908_H

#include "Game/fn_8040_vector_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Quaternion operations (behaviours inferred); original names and member scope are unknown. */
/* Sets the four components to 0, 0, 0, 1. */
void fn_8040C908(Fn8040Vector4 *result);
/* Scales all four input components. */
Fn8040Vector4 fn_8040C924(const Fn8040Vector4 *input, float scale);
/* If squared length >= 1e-5, scales each component by 1.0f / sqrt(squared length);
 * otherwise sets all components to zero (behaviour inferred). */
void fn_8040C958(Fn8040Vector4 *value);
/* Hamilton product of two four-component quaternions. */
Fn8040Vector4 fn_8040CA10(const Fn8040Vector4 *left, const Fn8040Vector4 *right);

#ifdef __cplusplus
}

/* Matching workaround: Fn8040Vector4 has no operators in the recovered headers; these stand in for
 * the original's. Units that use them emit weak out-of-line copies (USA (GUPE8P) 0x8020B9F4 and
 * 0x8020B9C8 in ThrowBomb's file); ThrowBomb and EggPierrot call those copies. Revisit when the
 * original's vector header is recovered. */
inline Fn8040Vector4 operator*(const Fn8040Vector4 &left, const Fn8040Vector4 &right) {
    return fn_8040CA10(&left, &right);
}

inline Fn8040Vector4 operator*(const Fn8040Vector4 &vector, float scale) {
    return fn_8040C924(&vector, scale);
}
#endif

#endif
