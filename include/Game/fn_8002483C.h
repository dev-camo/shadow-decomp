#ifndef GAME_FN_8002483C_H
#define GAME_FN_8002483C_H

#include "Game/fn_8040_vector_types.h"
#include "rw/rwcore.h"
#include <cmath>

/* What the sweeps of Game/fn_800221A8.cpp and Game/fn_8002483C.cpp share. */

/* Solves for the triangle coordinates of point, which lies in the triangle's plane: point = edge1 *
 * u + edge2 * v (fn_80020F48 for RenderWare's vectors). */
extern "C" void fn_80024AA8(const RwV3d *edge1, const RwV3d *edge2, const RwV3d *point,
                            const RwV3d *normal, float *u, float *v);

/* The squared distance between two points (name inferred). The PS2 release (SLUS-21261) keeps a
 * copy of it at 0x2BE1B0 and calls that where the GameCube calls fn_80024570. */
inline float DistanceSq(const RwV3d *a, const RwV3d *b) {
    return (a->x - b->x) * (a->x - b->x) + (a->y - b->y) * (a->y - b->y) +
           (a->z - b->z) * (a->z - b->z);
}

/* The distance between two points (placeholder name). The original calls an out-of-line copy of
 * it (USA (GUPE8P) 0x80024570), placed after fn_80023B28 and fn_80024550, which is consistent with
 * an inline function first used in fn_80023B28. */
extern "C" inline float fn_80024570(const RwV3d *a, const RwV3d *b) {
    return std::sqrt(DistanceSq(a, b));
}

/* The distance of corner from the plane through point, times the length of the plane's normal.
 * Matching workaround: the function and its name are inferred; no release has a copy. The original
 * calls RangeTriangle::fn_80035E2C once for each corner and uses all three components of the normal
 * that it returns (USA (GUPE8P) 0x80022644, 0x80022698 and 0x800226EC in fn_800221A8, 0x80024D68,
 * 0x80024DBC and 0x80024E10 in fn_80024AC8), as for the argument of an expanded function; written
 * out, the expression calls it three times for each corner. The PS2 (SLUS-21261) and Xbox releases
 * also call it once for each corner. That the function returns the distance and not the result of
 * the comparison is taken from the size of fn_800221A8, which is 29 instructions longer with the
 * latter. Revisit if a copy or the original's name is found. */
static inline float PlaneDistance(const RwV3d *corner, const Vector3 &point,
                                  const Vector3 &normal) {
    return normal.x * (corner->x - point.x) + normal.y * (corner->y - point.y) +
           normal.z * (corner->z - point.z);
}

#endif
