#ifndef GAME_FN_8040C874_H
#define GAME_FN_8040C874_H

#include "Game/fn_8040_vector_types.h"

extern "C" {

/* Builds a quaternion from an axis and angle; signature inferred from the original calls. The
 * result is returned by value (inferred): Effect::RW3::EffectLocusRW3::fn_80439B18 receives it in
 * a call temporary's stack slot (r1+0x14 in USA) and copies it with Quat's copy
 * constructor. */
Quat fn_8040C874(const Vector3 *axis, float angle);
}

#endif
