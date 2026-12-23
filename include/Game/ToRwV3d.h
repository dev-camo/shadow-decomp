#ifndef GAME_TORWV3D_H
#define GAME_TORWV3D_H

#include "Game/fn_8040_vector_types.h"
#include <rw/rwcore.h>

/* The vector as an RwV3d (name inferred). Where the result is assigned, the original calls the
 * function: in the path manager, whose file has the copy (USA (GUPE8P) 0x8001DFE8), in the queries
 * against the world (Game/fn_8001E858.cpp) and in the range classes. Where it initializes a vector,
 * as in the constructors of the ranges' shapes (0x80035CEC for the sphere), the function is
 * expanded. The PS2 release (SLUS-21261) calls its copy at 0x291D70 in both cases: in
 * RangeSphere::UnkSlot5 (0x29EE70) and for the sphere's constructor, which is expanded there in
 * that of the debug sphere (0x2B22C0). */
inline RwV3d ToRwV3d(const Vector3 &vector) {
    RwV3d result = {vector.x, vector.y, vector.z};
    return result;
}

#endif
