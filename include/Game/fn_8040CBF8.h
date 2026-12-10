#ifndef GAME_FN_8040CBF8_H
#define GAME_FN_8040CBF8_H

#include "Game/fn_8040_vector_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Two-component arithmetic (behaviour inferred; original C++ identities unknown). They return
 * the vector by value, as the three-component fn_8040CD74 does: the result goes through the hidden
 * pointer in r3, which operator- (0x801C2800) passes on unchanged from its own caller. */
Fn8040Vector2 fn_8040CBF8(const Fn8040Vector2 *left, const Fn8040Vector2 *right);
Fn8040Vector2 fn_8040CC1C(const Fn8040Vector2 *vector, float factor);
Fn8040Vector2 fn_8040CC38(const Fn8040Vector2 *left, const Fn8040Vector2 *right);

#ifdef __cplusplus
}

/* Returns left - right through fn_8040CBF8 (operator name inferred). The original's copy is in
 * CameraModeGeneral's code (USA (GUPE8P) 0x801C2800), whose fn_801C2510 calls it at 0x801C2638;
 * the code at 0x80271B70 calls it as well. */
Fn8040Vector2 operator-(const Fn8040Vector2 &left, const Fn8040Vector2 &right);
#endif

#endif
