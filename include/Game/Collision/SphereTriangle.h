#ifndef GAME_COLLISION_SPHERETRIANGLE_H
#define GAME_COLLISION_SPHERETRIANGLE_H

#include "Game/Collision/CollisionDetail.h"
#include "Game/Collision/CollisionPlane.h"
#include "Game/Math/Geometry.h"
#include "rw/rwcore.h"
#include <cmath>

namespace SonicteamUSA {
namespace System {
namespace Collision {

class CollisionResultList;

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

/* The tests of a sphere against a triangle of the land, defined in SweepSphereTriangle.cpp and
 * TestSphereTriangle.cpp, and what they are made of. The names are inferred from the bodies.
 * The place of radius among the parameters is from the North American Xbox release, which passes
 * all of them on the stack (0x31B60-0x34CF0); the GameCube passes floats in registers of their own.
 * Pointers must be valid where nothing else is said (unchecked). */

/* The two tests of CollisionManager's SweepSphereInWorld (their types are inferred from its calls
 * and from how the callees read their arguments). It calls SweepSphereTriangle while the sphere
 * moves and TestSphereTriangle, with the motion it started with, once the sphere rests. Both return
 * whether the sphere meets the triangle with corners corners[0..2] and fill contactPoint, distance,
 * kind (an edge or a corner for the cases that SweepSphereInWorld builds a direction for) and index
 * (which SweepSphereInWorld sets to -1 first).
 *
 * planes and previous limit what counts as a hit. Either may be null, and previous is used only
 * when planes is: a triangle that lies wholly behind one of the planes, or behind the plane of one
 * of the previous hits, is left out. Hits on collision objects are used only with useObjectHits.
 * With bothSides the sphere's centre may also lie behind the triangle, a plane leaves out only a
 * triangle that lies in it, and the hits on objects are always used; SweepSphereInWorld passes
 * false.
 *
 * sphere points to const: both read the centre ahead of stores to their local vectors (USA (GUPE8P)
 * 0x80024B34-0x80024B48 before 0x80024B54), which the compiler does only for a parameter that
 * points to const. */
bool SweepSphereTriangle(const RwSphere *sphere, float radius, RwV3d *motion, RwV3d **corners,
                         RwV3d *contactPoint, float *distance, CollisionHitKind *kind, int *index,
                         SonicteamUSA::System::Collision::CollisionPlaneList *planes,
                         SonicteamUSA::System::Collision::CollisionResultList *previous,
                         bool useObjectHits);
bool TestSphereTriangle(const RwSphere *sphere, float radius, RwV3d **corners, RwV3d *contactPoint,
                        float *distance, CollisionHitKind *kind, int *index,
                        SonicteamUSA::System::Collision::CollisionPlaneList *planes,
                        SonicteamUSA::System::Collision::CollisionResultList *previous,
                        RwV3d *motion, bool useObjectHits, bool bothSides);

/* Moves a sphere of the given radius, whose centre is at offset from a point, along motion until it
 * touches the point. A sphere that touches it already (the squared length of offset is at most the
 * squared radius plus 0.001) stays: motion becomes zero, distance the length of offset, and the
 * result is true. When motion does not lead towards the point the result is false. Otherwise it
 * solves for where the surface meets the point (SolveQuadratic): when a solution lies in [0, 1] it
 * scales motion down to it, stores the radius in distance and returns true, else it returns false.
 * distance may be null. */
bool SweepSpherePoint(const RwV3d *offset, float radius, RwV3d *motion, float *distance);

/* Moves point along motion and returns whether it meets the segment from the origin to axis. result
 * may be null; otherwise it receives where, which is the first point of the segment it reaches when
 * the motion runs along the segment's line. The second function does the same for RenderWare's
 * vectors. */
bool IntersectSegments(const Vector3 *point, const Vector3 *motion, const Vector3 *axis,
                       Vector3 *result);
bool IntersectSegments(const RwV3d *point, const RwV3d *motion, const RwV3d *axis, RwV3d *result);

/* Solves for the triangle coordinates of point, which lies in the triangle's plane: point = edge1 *
 * u + edge2 * v (the function of CollisionManager.h for RenderWare's vectors). */
void GetBarycentricCoords(const RwV3d *edge1, const RwV3d *edge2, const RwV3d *point,
                          const RwV3d *normal, float *u, float *v);

/* The squared distance between two points. The PS2 release (SLUS-21261) keeps a copy of it at
 * 0x2BE1B0 and calls that where the GameCube calls Distance. */
inline float DistanceSq(const RwV3d *a, const RwV3d *b) {
    return (a->x - b->x) * (a->x - b->x) + (a->y - b->y) * (a->y - b->y) +
           (a->z - b->z) * (a->z - b->z);
}

/* The distance between two points. The copy that both files call is at USA (GUPE8P) 0x80024570,
 * behind SweepSphereEdge, its first caller; the North American Xbox release has one at 0x31B20. */
inline float Distance(const RwV3d *a, const RwV3d *b) {
    return std::sqrt(DistanceSq(a, b));
}

/* The distance of corner from the plane through point, times the length of the plane's normal.
 * Matching workaround: the function is inferred; no release has a copy. The original calls
 * RangeTriangle::GetNormal once for each corner and uses all three components of the normal that it
 * returns (USA (GUPE8P) 0x80022644, 0x80022698 and 0x800226EC in SweepSphereTriangle, 0x80024D68,
 * 0x80024DBC and 0x80024E10 in TestSphereTriangle), as for the argument of an expanded function;
 * written out, the expression calls it three times for each corner. The PS2 (SLUS-21261) and Xbox
 * releases also call it once for each corner. That the function returns the distance and not the
 * result of the comparison is taken from the size of SweepSphereTriangle, which is 29 instructions
 * longer with the latter. Revisit if a copy or the original's name is found. */
static inline float PlaneDistance(const RwV3d *corner, const Vector3 &point,
                                  const Vector3 &normal) {
    return normal.x * (corner->x - point.x) + normal.y * (corner->y - point.y) +
           normal.z * (corner->z - point.z);
}

#endif
