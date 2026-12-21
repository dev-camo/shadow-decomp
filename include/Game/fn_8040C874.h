#ifndef GAME_FN_8040C874_H
#define GAME_FN_8040C874_H

#include "Game/fn_8040_vector_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Builds a quaternion from an axis and angle; signature inferred from the original calls. The
 * result is returned by value (inferred): Effect::RW3::EffectLocusRW3::fn_80439B18 receives it in
 * a call temporary's stack slot (r1+0x14 in USA) and copies it with Fn8040Vector4's copy
 * constructor. */
Fn8040Vector4 fn_8040C874(const Fn8040Vector3 *axis, float angle);

#ifdef __cplusplus
}
#endif

#endif
