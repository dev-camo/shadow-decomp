#ifndef GAME_FN_8040CAB4_H
#define GAME_FN_8040CAB4_H

#include "Game/fn_8040_vector_types.h"

extern "C" {

/* Adds four components in place; signature inferred from the original calls. */
void fn_8040CAB4(Quat *destination, const Quat *input);
}

/* Matching workaround: stands in for the original's Quat sum, which ThrowBomb's
 * UpdateFlying inlines as a call of fn_8040CAB4 with the left operand as its destination. Revisit
 * with the operators in Game/fn_8040C908.h. */
inline Quat &operator+=(Quat &left, const Quat &right) {
    fn_8040CAB4(&left, &right);
    return left;
}

#endif
