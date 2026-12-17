#ifndef GAME_FN_8040CAB4_H
#define GAME_FN_8040CAB4_H

#include "Game/fn_8040_vector_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Adds four components in place; signature inferred from the original calls. */
void fn_8040CAB4(Fn8040Vector4 *destination, const Fn8040Vector4 *input);

#ifdef __cplusplus
}

/* Matching workaround: stands in for the original's Fn8040Vector4 sum, which ThrowBomb's
 * UpdateFlying inlines as a call of fn_8040CAB4 with the left operand as its destination. Revisit
 * with the operators in Game/fn_8040C908.h. */
inline Fn8040Vector4 &operator+=(Fn8040Vector4 &left, const Fn8040Vector4 &right) {
    fn_8040CAB4(&left, &right);
    return left;
}
#endif

#endif
