#ifndef GAME_FN_8004962C_H
#define GAME_FN_8004962C_H

#include "Game/fn_8040_vector_types.h"

/* True when every component of v is near zero under fn_8000B044 (behaviour inferred). Requires
 * non-null v. */
extern "C" bool fn_8004962C(const Vector3 *v);

/* Returns the same rotation matrix as fn_800498A0, constructed directly instead of storing through
 * Matrix34::At (behaviour inferred from its body). Assumes axis is unit-length (does not normalize
 * axis) for callers expecting a rotation matrix. The const reference is inferred (the code is that
 * of a pointer parameter): Player::Shadow::ShadowMotion passes the normalised axis that
 * Vector3::Normalized returns in place (USA (GUPE8P) 0x800B213C-0x800B2154). */
extern "C" Matrix34 fn_80049778(const Vector3 &axis, float angle);

#endif
