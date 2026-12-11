#ifndef GAME_FN_8007A34C_H
#define GAME_FN_8007A34C_H

#include "Game/fn_8040_vector_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Copies four quaternion components (signature inferred from its callers). C++ code takes source
 * by const reference (inferred): with it, Player::Executer::fn_800A7700 passes fn_800934FC's
 * by-value result straight through and compiles to the original. C sees the same argument as a
 * pointer. */
#ifdef __cplusplus
void fn_8007A34C(Fn8040Vector4 *destination, const Fn8040Vector4 &source);
#else
void fn_8007A34C(Fn8040Vector4 *destination, const Fn8040Vector4 *source);
#endif

#ifdef __cplusplus
}
#endif

#endif
