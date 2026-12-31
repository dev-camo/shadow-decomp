#ifndef GAME_COLLISION_COLLISIONMANAGER_H
#define GAME_COLLISION_COLLISIONMANAGER_H

#include "Game/Collision/CollisionFilter.h"
#include "Game/Collision/CollisionPlane.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/Common/CullingGroup.h"
#include "Game/Math/Geometry.h"
#include "Game/System/Singleton.h"
#include "rw/rwcore.h"
#include <cstdint>

struct RpCollisionTriangle;
struct RpIntersection;
struct RpWorld;
struct RpWorldSector;

/* What a query of the collision manager tests (names inferred). */
enum CollisionQueryFlag {
    COLLISION_QUERY_LAND = 1,    /* the collision worlds of the stage's blocks */
    COLLISION_QUERY_OBJECTS = 2, /* the collision objects of CharaColliManager */
    COLLISION_QUERY_ALL = COLLISION_QUERY_LAND | COLLISION_QUERY_OBJECTS
};

namespace SonicteamUSA {
namespace System {
namespace Collision {

/* Answers what a segment or a sphere hits, on the stage's land and among the collision objects
 * (name inferred). It has no members that the code reads: its creating function (USA (GUPE8P)
 * 0x80020D74) constructs nothing and registers the destructor (0x80022150), which is defined out of
 * line in CollisionManager.cpp. The empty inline constructor is inferred: without a
 * constructor the compiler expands the creating function into the accessor, while the original
 * keeps it as a function of its own. The functions are members: the North American Xbox release
 * passes the manager in ecx to each of them, and they remove only their other arguments from the
 * stack. That stack also shows where the float parameters stand among the others; the GameCube
 * passes them in registers of their own. */
class CollisionManager {
  public:
    CollisionManager() {}
    ~CollisionManager();

    /* The queries return a new list or result that the caller deletes, or 0 when nothing is hit.
     * flags combines values of CollisionQueryFlag. Of the collision objects, those are tested whose
     * group meets group (CullingGroup). filter, unless it is 0, is asked before each test, with
     * context in its record. */

    /* Collects the hits along segment, ordered by their distance. */
    CollisionResultList *FindHits(const Sonicteam::System::Geometry::Line *segment, int flags,
                                  int group, CollisionFilter filter, std::intptr_t context);
    /* Collects the hits of sphere. A triangle that has the sphere's centre behind it is no hit;
     * when negativeHits is not 0, those whose face the sphere touches are collected there, with a
     * negative distance. */
    CollisionResultList *FindHits(const Sonicteam::System::Geometry::Sphere *sphere, int flags,
                                  int group, CollisionFilter filter, std::intptr_t context,
                                  CollisionResultList *negativeHits);
    /* Collects the hits of sphere moved along motion, which the tests shorten to the way up to the
     * first hit. previous is the list that the previous call of a loop returned, or 0, and stays
     * the caller's: a triangle that lies wholly behind the plane of one of its hits is no hit. With
     * skipHitObjects only its hits on the land count for that, and its objects are not tested
     * again. */
    CollisionResultList *FindHitsAlongMotion(const Sonicteam::System::Geometry::Sphere *sphere,
                                             Vector3 *motion, int flags, int group,
                                             CollisionResultList *previous, CollisionFilter filter,
                                             std::intptr_t context, bool skipHitObjects);
    /* The hit along segment that is nearest to its start. */
    CollisionResult *FindNearestHit(const Sonicteam::System::Geometry::Line *segment, int flags,
                                    int group, CollisionFilter filter, std::intptr_t context);
    /* The movement along the hit's face normal that takes a sphere of the given radius at center
     * out of the surface it touches (behaviour inferred from its body). */
    Vector3 GetPushOutVector(CollisionDetail *detail, const Vector3 *center, float radius);

    /* The tests of one block's collision world, which the queries above call for each block. Those
     * that take hits add to it, or return a new list when it is 0. */

    /* fraction, unless it is 0, receives where on segment the hit lies, from 0 at the start to 1 at
     * the end. length is the length of segment, or 0 to have it computed. */
    CollisionResult *FindNearestHitInWorld(RpWorld *rpWorld,
                                           const Sonicteam::System::Geometry::Line *segment,
                                           float length, CollisionFilter filter,
                                           std::intptr_t context, float *fraction);
    CollisionResultList *FindHitsInWorld(RpWorld *rpWorld,
                                         const Sonicteam::System::Geometry::Sphere *sphere,
                                         CollisionFilter filter, std::intptr_t context,
                                         CollisionResultList *hits,
                                         CollisionResultList *negativeHits);
    /* useObjectHits is the opposite of FindHitsAlongMotion's skipHitObjects. */
    CollisionResultList *
    FindHitsAlongMotionInWorld(RpWorld *rpWorld, const Sonicteam::System::Geometry::Sphere *sphere,
                               Vector3 *motion, CollisionResultList *previous,
                               CollisionFilter filter, std::intptr_t context,
                               CollisionResultList *hits, bool useObjectHits);
    CollisionResultList *SweepSphereInWorld(RpWorld *rpWorld, RwSphere *sphere, float radius,
                                            RwV3d *motion, CollisionPlaneList *planes,
                                            CollisionResultList *previous, CollisionFilter filter,
                                            std::intptr_t context, CollisionResultList *hits,
                                            bool useObjectHits);
    /* Called by the triangle callback of FindHitsInWorld. */
    void AddTriangleHit(RpIntersection *intersection, RpWorldSector *sector,
                        RpCollisionTriangle *triangle, float distance);
};

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

/* Instance() and Create() are kept in CollisionManager.cpp's object (USA (GUPE8P) 0x80020D40
 * and 0x80020D74), the first file in the link that calls them; the copies the other callers compile
 * are discarded by the linker. */
typedef Sonicteam::System::Singleton<
    SonicteamUSA::System::Collision::CollisionManager,
    Sonicteam::System::CreateStatic<SonicteamUSA::System::Collision::CollisionManager> >
    CollisionManagerSingleton;

/* Deletes the edge and corner hits of the list that a face hit makes redundant (see the
 * definition). */
void RemoveSharedEdgeHits(SonicteamUSA::System::Collision::CollisionResultList *hits);

/* Solves point = edge1 * u + edge2 * v for a point in the plane of the two edges (names inferred;
 * see the definitions). normal is edge1 x edge2 for the first function and the unit normal for the
 * second. */
void GetBarycentricCoords(const Vector3 *edge1, const Vector3 *edge2, const Vector3 *point,
                          const Vector3 *normal, float *u, float *v);
void GetBarycentricCoordsByUnitNormal(const Vector3 *edge1, const Vector3 *edge2,
                                      const Vector3 *point, const RwV3d *normal, float *u,
                                      float *v);

#endif
