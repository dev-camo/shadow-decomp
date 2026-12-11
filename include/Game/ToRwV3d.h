#ifndef GAME_TORWV3D_H
#define GAME_TORWV3D_H

#include "Game/fn_8040_vector_types.h"
#include <rw/rwcore.h>

/* The vector as an RwV3d (name inferred).
 * Matching workaround: this is an inline function that returns an aggregate built with an
 * initializer list. Its callers build their converted vectors from one zero template in .rodata
 * per file, copied before the components are stored and then copied into the named vector (for
 * example TVehicleCarMove's fn_801BDFA8 at USA (GUPE8P) 0x801BDFC8 and DebugDispLine's Render at
 * 0x802E23A8); an initializer list at each use gives a template for each (measured). Revisit when
 * the original conversion is identified. */
static inline RwV3d ToRwV3d(const Fn8040Vector3 &vector) {
    RwV3d result = {vector.x, vector.y, vector.z};
    return result;
}

#endif
