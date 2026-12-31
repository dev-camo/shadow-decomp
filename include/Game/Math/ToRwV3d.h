#ifndef GAME_MATH_TORWV3D_H
#define GAME_MATH_TORWV3D_H

#include "Game/Math/Geometry.h"
#include <rw/rwcore.h>

/* The vector as an RwV3d (name inferred). Where the result is assigned, the original calls the
 * function: in the path manager, whose file has the copy (USA (GUPE8P) 0x8001DFE8), in the queries
 * against the world (CollisionManager.cpp) and in the range classes. Where it initializes a
 * vector, as in the constructors of the ranges' shapes (0x80035CEC for the sphere), the function is
 * expanded. The PS2 release (SLUS-21261) calls its copy at 0x291D70 in both cases: in
 * RangeSphere::SetCenter (0x29EE70) and for the sphere's constructor, which is expanded there in
 * that of the debug sphere (0x2B22C0). */
inline RwV3d ToRwV3d(const Vector3 &vector) {
    RwV3d result = {vector.x, vector.y, vector.z};
    return result;
}

/* Returns the RwV3d as a Vector3 (name inferred). */
inline Vector3 ToVector3(const RwV3d *vector) {
    Vector3 result(vector->x, vector->y, vector->z);
    return result;
}

/* Matching workaround: an unused inline function that stands for an unknown one. Its name, its
 * parameters and what it does are made up; its place and the size of the aggregate it initializes
 * are known. The compiler writes the zero template of such a local aggregate to .rodata when it
 * reads the function, used or not, and the linker keeps the template only in files whose code
 * addresses .rodata through the section's start. In 25 of the game's 52 files of that kind, 0x10
 * zero bytes that no code reads follow the 0xC of ToRwV3d (in TMovieManager.cpp at
 * USA (GUPE8P) 0x804AB128, Japan (GUPJ8P) 0x804AB768 and PAL (GUPP8P) 0x804AC188); the other 27
 * have neither. The 0x10 bytes are one object, because the compiler puts templates of up to 8
 * bytes in .sdata2. The function itself was not found in any release or in the E3 2005 prototype
 * (G9SJ8P). Revisit if it is. */
inline RwSphere UnkToRwSphere(const Vector3 &center, float radius) {
    RwSphere result = {{center.x, center.y, center.z}, radius};
    return result;
}

#endif
