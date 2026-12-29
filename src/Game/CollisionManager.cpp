/* The collision queries against the stage's land and the collision objects (USA (GUPE8P)
 * 0x8001E858-0x800221A8; the file is named after its class, whose name is inferred). */
/* Sorting these includes changes the order of five s_instance pointers in .sbss. */
#include "Game/RangeTriangle.h"
#include "Game/UnkLock_800379E4.h"
#include "Game/CollisionManager.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/HandleUser.h"
#include "Game/Singleton.h"
#include "Game/TBlockManage.h"
#include "Game/FileManager.h"
#include "Game/CollisionResultPool.h"
#include "Game/CharaColliAttack.h"
#include "Game/ToRwV3d.h"
#include "Game/CharaColliManager.h"
#include "Game/LandManager.h"
#include "Game/Geometry.h"
#include "rw/rpcollis.h"
#include "rw/rpusrdat.h"
#include "rw/rpworld.h"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilter;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionHitInfo;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionPlaneList;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;
using SonicteamUSA::System::Range::RangeTriangle;

static RpCollisionTriangle *OnSphereTriangle(RpIntersection *intersection, RpWorldSector *sector,
                                             RpCollisionTriangle *triangle, RwReal distance,
                                             void *data);
static RpCollisionTriangle *OnLineTriangle(RpIntersection *intersection, RpWorldSector *sector,
                                           RpCollisionTriangle *triangle, RwReal distance,
                                           void *data);

/* The state of the current world walk, read by the triangle callbacks. */
static CollisionResultList *s_hits;
static CollisionResultList *s_negativeHits;
static u32 s_nearestFlags;
static CollisionFilter s_filter;
static std::intptr_t s_filterContext;

/* The user data flags of a world triangle (behaviour from the callbacks, which read them twice). */
static inline u32 TriangleFlags(RpWorldSector *sector, const RpCollisionTriangle *triangle) {
    if (fn_80452C04(sector) != 0) {
        return static_cast<u32 *>(fn_80452C4C(sector, 0)->data)[triangle->index];
    }
    return 0;
}

/* The unit vector along y (0x80570C00), built by the file's static initialiser. */
Vector3 g_defaultHitNormal(0.0f, 1.0f, 0.0f);
static RpCollisionTriangle s_nearestTriangle;

/* The manager's destructor (USA (GUPE8P) 0x80022150) follows the file's last function, FindHits,
 * which a definition here gives (definitions are in reverse address order). */
CollisionManager::~CollisionManager() {}

CollisionResultList *CollisionManager::FindHits(const Line *segment, int flags, int group,
                                                CollisionFilter filter, std::intptr_t context) {
    CollisionResultList *hits = 0;
    if (flags & 1) {
        UnkHandle_80039ED4 handle = TBlockManage::GetHandle(0);
        TBlockManage *blockManager = static_cast<TBlockManage *>(fn_80045A98(handle));
        if (blockManager != 0) {
            const s16 *entry = blockManager->m_loadedBlocks;
            int index;
            while ((index = *entry++) != -1) {
                BlockPart *part = blockManager->GetPart(index);
                if (part != 0 && part->collisionWorld != 0) {
                    CollisionResult *hit = FindNearestHitInWorld(part->collisionWorld, segment,
                                                                 filter, context, 0, 0.0f);
                    if (hit != 0) {
                        if (hits == 0) {
                            hits = new CollisionResultList;
                            hits->PushFront(hit);
                        } else {
                            hits->InsertByDistance(hit);
                        }
                    }
                }
            }
        }
    }
    if (flags & 2) {
        hits = CharaColliManagerSingleton::Instance()->FindHits(segment, group, true, hits, filter,
                                                                context, g_noAttack);
    }
    return hits;
}

CollisionResult *CollisionManager::FindNearestHit(const Line *segment, int flags, int group,
                                                  CollisionFilter filter, std::intptr_t context) {
    Line line(*segment);
    CollisionResult *nearest = 0;
    if (flags & 1) {
        UnkHandle_80039ED4 handle = TBlockManage::GetHandle(0);
        TBlockManage *blockManager = static_cast<TBlockManage *>(fn_80045A98(handle));
        if (blockManager != 0) {
            const s16 *entry = blockManager->m_loadedBlocks;
            int index;
            while ((index = *entry++) != -1) {
                BlockPart *part = blockManager->GetPart(index);
                if (part != 0 && part->collisionWorld != 0) {
                    float fraction;
                    CollisionResult *hit = FindNearestHitInWorld(part->collisionWorld, &line,
                                                                 filter, context, &fraction, 0.0f);
                    if (hit != 0) {
                        if (nearest != 0) {
                            delete nearest;
                        }
                        nearest = hit;
                        line.end = line.start + (line.end - line.start) * fraction;
                    }
                }
            }
        }
    }
    if (flags & 2) {
        CollisionResult *hit;
        if ((hit = CharaColliManagerSingleton::Instance()->FindNearestHit(
                 &line, group, true, filter, context, g_noAttack)) != 0) {
            if (nearest != 0) {
                delete nearest;
            }
            nearest = hit;
        }
    }
    return nearest;
}

Line::Line(const Line &other) : start(other.start), end(other.end) {}

CollisionResultList *CollisionManager::FindHits(const UnkSphere_80021C04 *sphere, int flags,
                                                int group, CollisionFilter filter,
                                                std::intptr_t context,
                                                CollisionResultList *negativeHits) {
    CollisionResultList *hits = 0;
    if (flags & 1) {
        UnkHandle_80039ED4 handle = TBlockManage::GetHandle(0);
        TBlockManage *blockManager = static_cast<TBlockManage *>(fn_80045A98(handle));
        if (blockManager != 0) {
            for (int i = 0; i < TBlockManage::BLOCK_MAX; i++) {
                if (blockManager->IsInside(i, TBlockManage::INSIDE_ANY_ROW)) {
                    BlockPart *part = blockManager->GetPart(i);
                    if (part != 0 && part->collisionWorld != 0) {
                        hits = FindHitsInWorld(part->collisionWorld, sphere, filter, context, hits,
                                               negativeHits);
                    }
                }
            }
        }
    }
    if (flags & 2) {
        hits = CharaColliManagerSingleton::Instance()->FindHits(sphere, group, true, hits, filter,
                                                                context, g_noAttack);
    }
    return hits;
}

CollisionResultList *CollisionManager::FindHitsAlongMotion(const UnkSphere_80021C04 *sphere,
                                                           Vector3 *motion, int flags, int group,
                                                           CollisionResultList *previous,
                                                           CollisionFilter filter,
                                                           std::intptr_t context,
                                                           bool skipHitObjects) {
    CollisionResultList *hits = 0;
    if (flags & 1) {
        UnkHandle_80039ED4 handle = TBlockManage::GetHandle(0);
        TBlockManage *blockManager = static_cast<TBlockManage *>(fn_80045A98(handle));
        if (blockManager != 0) {
            for (int i = 0; i < TBlockManage::BLOCK_MAX; i++) {
                if (blockManager->IsInside(i, TBlockManage::INSIDE_ANY_ROW)) {
                    BlockPart *part = blockManager->GetPart(i);
                    if (part != 0 && part->collisionWorld != 0) {
                        hits = FindHitsAlongMotionInWorld(part->collisionWorld, sphere, motion,
                                                          previous, filter, context, hits,
                                                          !skipHitObjects);
                    }
                }
            }
        }
    }
    if (flags & 2) {
        UnkSphere_80021C04 moved(&sphere->m_center, sphere->m_radius);
        if (skipHitObjects) {
            hits = CharaColliManagerSingleton::Instance()->FindHitsAlongMotion(
                &moved, motion, group, true, hits, filter, context, g_noAttack, previous);
        } else {
            hits = CharaColliManagerSingleton::Instance()->FindHitsAlongMotion(
                &moved, motion, group, true, hits, filter, context, g_noAttack, 0);
        }
    }
    return hits;
}

CollisionResult *CollisionManager::FindNearestHitInWorld(RpWorld *rpWorld, const Line *segment,
                                                         CollisionFilter filter,
                                                         std::intptr_t context, float *fraction,
                                                         float length) {
    RpIntersection intersection;
    RwLine line;
    RwV3d point;
    float nearest;
    line.start = ToRwV3d(segment->start);
    line.end = ToRwV3d(segment->end);
    intersection.type = rpINTERSECTLINE;
    intersection.t.line = line;
    nearest = 10000000.0f;
    s_filter = filter;
    s_filterContext = context;
    UnkLockSingleton::Instance()->fn_800379DC();
    RpCollisionWorldForAllIntersections(rpWorld, &intersection, OnLineTriangle, &nearest);
    UnkLockSingleton::Instance()->fn_800379E0();
    if (nearest == 10000000.0f) {
        return 0;
    }
    point.x = line.end.x - line.start.x;
    point.y = line.end.y - line.start.y;
    point.z = line.end.z - line.start.z;
    point.x = point.x * nearest;
    point.y = point.y * nearest;
    point.z = point.z * nearest;
    point.x = point.x + line.start.x;
    point.y = point.y + line.start.y;
    point.z = point.z + line.start.z;
    if (length == 0.0f) {
        length = Distance(segment->start, segment->end);
    }
    RangeTriangle *range = new RangeTriangle(&s_nearestTriangle, s_nearestFlags);
    CollisionHitInfo info(ToVector3(&point), *range->fn_80035E2C(), COLLISION_HIT_FACE, -1,
                          COLLISION_CONTACT_OVERLAPPING, Vector3(0.0f, 0.0f, 0.0f),
                          length * nearest, length * nearest);
    CollisionDetail *detail = new CollisionDetail(range, info);
    CollisionResult *result = new CollisionResult(range, detail, 0);
    if (fraction != 0) {
        *fraction = nearest;
    }
    return result;
}

CollisionResultList *
CollisionManager::FindHitsInWorld(RpWorld *rpWorld, const UnkSphere_80021C04 *sphere,
                                  CollisionFilter filter, std::intptr_t context,
                                  CollisionResultList *hits, CollisionResultList *negativeHits) {
    RwSphere bounds;
    RpIntersection intersection;
    bounds.center = ToRwV3d(sphere->m_center);
    bounds.radius = sphere->m_radius;
    intersection.type = rpINTERSECTSPHERE;
    intersection.t.sphere = bounds;
    s_hits = hits;
    s_negativeHits = negativeHits;
    s_filter = filter;
    s_filterContext = context;
    RpCollisionWorldForAllIntersections(rpWorld, &intersection, OnSphereTriangle, 0);
    return s_hits;
}

CollisionResultList *
CollisionManager::FindHitsAlongMotionInWorld(RpWorld *rpWorld, const UnkSphere_80021C04 *sphere,
                                             Vector3 *motion, CollisionResultList *previous,
                                             CollisionFilter filter, std::intptr_t context,
                                             CollisionResultList *hits, bool useObjectHits) {
    if (motion->LengthSquared() < 0.0001f * 0.0001f) {
        *motion = Vector3(0.0f, 0.0f, 0.0f);
        return FindHitsInWorld(rpWorld, sphere, filter, context, hits, 0);
    }
    RwSphere bounds;
    RwV3d step;
    bounds.center = ToRwV3d(sphere->m_center);
    bounds.radius = sphere->m_radius;
    step = ToRwV3d(*motion);
    hits = SweepSphereInWorld(rpWorld, &bounds, &step, 0, previous, filter, context, hits,
                              useObjectHits, bounds.radius);
    *motion = ToVector3(&step);
    return hits;
}

/* Solves point = edge1 * u + edge2 * v for a point in the plane of a triangle (name inferred). The
 * edges start at one corner and the point is relative to it. Two of the three coordinates are
 * enough for that: the function leaves out y, or z, or x, whichever is the first along which
 * normal, the triangle's unit normal, has a component above 0.001. */
void GetBarycentricCoordsByUnitNormal(const Vector3 *edge1, const Vector3 *edge2,
                                      const Vector3 *point, const RwV3d *normal, float *u,
                                      float *v) {
    float epsilon = 0.001f * (std::fabs(edge1->x) + std::fabs(edge1->y) + std::fabs(edge1->z));
    if (std::fabs(normal->y) > 0.001f ||
        (normal->y != 0.0f && normal->x == 0.0f && normal->z == 0.0f)) {
        *v = edge1->z * point->x - edge1->x * point->z;
        *v = *v / (edge1->z * edge2->x - edge1->x * edge2->z);
        if (std::fabs(edge1->x) > epsilon || edge1->z == 0.0f) {
            *u = (point->x - edge2->x * *v) / edge1->x;
        } else {
            *u = (point->z - edge2->z * *v) / edge1->z;
        }
    } else if (std::fabs(normal->z) > 0.001f || (normal->z != 0.0f && normal->x == 0.0f)) {
        *v = edge1->y * point->x - edge1->x * point->y;
        *v = *v / (edge1->y * edge2->x - edge1->x * edge2->y);
        if (std::fabs(edge1->y) > epsilon || edge1->x == 0.0f) {
            *u = (point->y - edge2->y * *v) / edge1->y;
        } else {
            *u = (point->x - edge2->x * *v) / edge1->x;
        }
    } else {
        *v = edge1->z * point->y - edge1->y * point->z;
        *v = *v / (edge1->z * edge2->y - edge1->y * edge2->z);
        if (std::fabs(edge1->z) > epsilon || edge1->y == 0.0f) {
            *u = (point->z - edge2->z * *v) / edge1->z;
        } else {
            *u = (point->y - edge2->y * *v) / edge1->y;
        }
    }
}

/* GetBarycentricCoordsByUnitNormal for a normal of any length, the cross product edge1 x edge2: its
 * limit for the components grows with the normal, and one denominator is taken from the normal
 * instead of being computed again. */
void GetBarycentricCoords(const Vector3 *edge1, const Vector3 *edge2, const Vector3 *point,
                          const Vector3 *normal, float *u, float *v) {
    float normalEpsilon =
        0.001f * (std::fabs(normal->x) + std::fabs(normal->y) + std::fabs(normal->z));
    float edgeEpsilon = 0.001f * (std::fabs(edge1->x) + std::fabs(edge1->y) + std::fabs(edge1->z));
    if (std::fabs(normal->y) > normalEpsilon ||
        (normal->y != 0.0f && normal->x == 0.0f && normal->z == 0.0f)) {
        *v = edge1->z * point->x - edge1->x * point->z;
        *v = *v / normal->y;
        if (std::fabs(edge1->x) > edgeEpsilon || edge1->z == 0.0f) {
            *u = (point->x - edge2->x * *v) / edge1->x;
        } else {
            *u = (point->z - edge2->z * *v) / edge1->z;
        }
    } else if (std::fabs(normal->z) > normalEpsilon || (normal->z != 0.0f && normal->x == 0.0f)) {
        *v = edge1->y * point->x - edge1->x * point->y;
        *v = *v / -normal->z;
        if (std::fabs(edge1->y) > edgeEpsilon || edge1->x == 0.0f) {
            *u = (point->y - edge2->y * *v) / edge1->y;
        } else {
            *u = (point->x - edge2->x * *v) / edge1->x;
        }
    } else {
        *v = edge1->z * point->y - edge1->y * point->z;
        *v = *v / -normal->x;
        if (std::fabs(edge1->z) > edgeEpsilon || edge1->y == 0.0f) {
            *u = (point->z - edge2->z * *v) / edge1->z;
        } else {
            *u = (point->y - edge2->y * *v) / edge1->y;
        }
    }
}

static RpCollisionTriangle *OnLineTriangle(RpIntersection *intersection, RpWorldSector *sector,
                                           RpCollisionTriangle *triangle, RwReal distance,
                                           void *data) {
    float *nearest = static_cast<float *>(data);
    u32 flags = TriangleFlags(sector, triangle);
    CollisionFilterRecord record = {triangle->vertices, 0, 0, flags, s_filterContext};
    if (s_filter == 0 || s_filter(&record)) {
        if (distance < *nearest) {
            *nearest = distance;
            s_nearestTriangle = *triangle;
            if (fn_80452C04(sector) != 0) {
                s_nearestFlags = static_cast<u32 *>(fn_80452C4C(sector, 0)->data)[triangle->index];
            } else {
                s_nearestFlags = 0;
            }
        }
    }
    return triangle;
}

static RpCollisionTriangle *OnSphereTriangle(RpIntersection *intersection, RpWorldSector *sector,
                                             RpCollisionTriangle *triangle, RwReal distance,
                                             void *data) {
    u32 flags = TriangleFlags(sector, triangle);
    CollisionFilterRecord record = {triangle->vertices, 0, 0, flags, s_filterContext};
    if (s_filter == 0 || s_filter(&record)) {
        if (s_negativeHits == 0 && distance < 0.0f) {
            return triangle;
        }
        CollisionManagerSingleton::Instance()->AddTriangleHit(intersection, sector, triangle,
                                                              distance);
    }
    return triangle;
}

/* Finds the point of a triangle's edge from start to end that is nearest to point and returns their
 * squared distance (name inferred; static because the North American Xbox release passes its
 * arguments at 0x2EAC0 in registers, as its compiler does only for a function that no other file
 * can call). closest, unless it is 0, receives that point. kind and index receive what it lies on:
 * COLLISION_HIT_EDGE and edgeIndex between the two ends, COLLISION_HIT_CORNER and startIndex or
 * endIndex at one of them. */
static float FindNearestPointOnEdge(const Vector3 *point, RwV3d start, RwV3d end, Vector3 *closest,
                                    int startIndex, int edgeIndex, int endIndex,
                                    CollisionHitKind *kind, int *index) {
    Vector3 direction(end.x - start.x, end.y - start.y, end.z - start.z);
    Vector3 toPoint(point->x - start.x, point->y - start.y, point->z - start.z);
    float t = Dot(toPoint, direction);
    if (t > 0.0f) {
        float lengthSquared = Dot(direction, direction);
        if (t >= lengthSquared) {
            if (closest != 0) {
                *closest = ToVector3(&end);
            }
            *kind = COLLISION_HIT_CORNER;
            *index = endIndex;
            return DistanceSquared(*point, ToVector3(&end));
        }
        Vector3 nearest(ToVector3(&start) + direction * (t / lengthSquared));
        if (closest != 0) {
            *closest = nearest;
        }
        *kind = COLLISION_HIT_EDGE;
        *index = edgeIndex;
        return DistanceSquared(*point, nearest);
    }
    if (closest != 0) {
        *closest = ToVector3(&start);
    }
    *kind = COLLISION_HIT_CORNER;
    *index = startIndex;
    return toPoint.LengthSquared();
}

Line::Line(const Vector3 &start, const Vector3 &end) : start(start), end(end) {}

/* Records the hit of the query's sphere on one triangle of the land (name inferred). distance is
 * the one that RenderWare passes to the callback of a sphere's test: that of the centre from the
 * triangle's plane, divided by the radius and negative behind the triangle.
 *
 * The centre's projection onto the plane decides what is hit. Inside the triangle it is the face,
 * at the projection (COLLISION_HIT_COINCIDENT when the centre lies in the plane). Outside it is the
 * nearest point of an edge or a corner; index is then the number of the edge, 0 from corner 0 to 1,
 * 1 from 0 to 2 and 2 from 1 to 2, or of the corner.
 *
 * With a negative distance only a face counts, and it goes to s_negativeHits when the query has
 * that list. Every other hit goes to s_hits, which the first one creates. The new range, detail and
 * result are used without null checks; their operators new take a pool block or a heap block and
 * write through it unchecked themselves. */
void CollisionManager::AddTriangleHit(RpIntersection *intersection, RpWorldSector *sector,
                                      RpCollisionTriangle *triangle, float distance) {
    u32 flags = TriangleFlags(sector, triangle);
    RangeTriangle *range = new RangeTriangle(triangle, flags);
    int index = 0;
    float u;
    float v;
    CollisionHitKind kind;
    float depth = intersection->t.sphere.radius * distance;
    RwV3d projected;
    projected.x = triangle->normal.x * -depth;
    projected.y = triangle->normal.y * -depth;
    projected.z = triangle->normal.z * -depth;
    projected.x += intersection->t.sphere.center.x;
    projected.y += intersection->t.sphere.center.y;
    projected.z += intersection->t.sphere.center.z;
    Vector3 edge1;
    Vector3 edge2;
    Vector3 offset;
    edge1.x = triangle->vertices[1]->x - triangle->vertices[0]->x;
    edge1.y = triangle->vertices[1]->y - triangle->vertices[0]->y;
    edge1.z = triangle->vertices[1]->z - triangle->vertices[0]->z;
    edge2.x = triangle->vertices[2]->x - triangle->vertices[0]->x;
    edge2.y = triangle->vertices[2]->y - triangle->vertices[0]->y;
    edge2.z = triangle->vertices[2]->z - triangle->vertices[0]->z;
    offset.x = projected.x - triangle->vertices[0]->x;
    offset.y = projected.y - triangle->vertices[0]->y;
    offset.z = projected.z - triangle->vertices[0]->z;
    GetBarycentricCoordsByUnitNormal(&edge1, &edge2, &offset, &triangle->normal, &u, &v);

    Vector3 closest;
    Vector3 point(ToVector3(&intersection->t.sphere.center));
    float nearest;
    if (u < -0.0001f) {
        if (v < -0.0001f) {
            Vector3 closest1;
            CollisionHitKind kind1;
            int index1;
            float distance1 =
                FindNearestPointOnEdge(&point, *triangle->vertices[0], *triangle->vertices[1],
                                       &closest1, 0, 0, 1, &kind1, &index1);
            float distance2 =
                FindNearestPointOnEdge(&point, *triangle->vertices[0], *triangle->vertices[2],
                                       &closest, 0, 1, 2, &kind, &index);
            if (distance1 < distance2) {
                closest = closest1;
                nearest = std::sqrt(distance1);
                kind = kind1;
                index = index1;
            } else {
                nearest = std::sqrt(distance2);
            }
        } else if (u + v > 1.0001f) {
            Vector3 closest1;
            CollisionHitKind kind1;
            int index1;
            float distance1 =
                FindNearestPointOnEdge(&point, *triangle->vertices[2], *triangle->vertices[0],
                                       &closest1, 2, 1, 0, &kind1, &index1);
            float distance2 =
                FindNearestPointOnEdge(&point, *triangle->vertices[2], *triangle->vertices[1],
                                       &closest, 2, 2, 1, &kind, &index);
            if (distance1 < distance2) {
                closest = closest1;
                nearest = std::sqrt(distance1);
                kind = kind1;
                index = index1;
            } else {
                nearest = std::sqrt(distance2);
            }
        } else {
            Line edge(ToVector3(triangle->vertices[0]), ToVector3(triangle->vertices[2]));
            nearest = DistanceToSegment(&point, &edge, &closest);
            kind = COLLISION_HIT_EDGE;
            index = 1;
        }
    } else if (v < -0.0001f) {
        if (u + v > 1.0001f) {
            Vector3 closest1;
            CollisionHitKind kind1;
            int index1;
            float distance1 =
                FindNearestPointOnEdge(&point, *triangle->vertices[1], *triangle->vertices[0],
                                       &closest1, 1, 0, 0, &kind1, &index1);
            float distance2 =
                FindNearestPointOnEdge(&point, *triangle->vertices[1], *triangle->vertices[2],
                                       &closest, 1, 2, 2, &kind, &index);
            if (distance1 < distance2) {
                closest = closest1;
                nearest = std::sqrt(distance1);
                kind = kind1;
                index = index1;
            } else {
                nearest = std::sqrt(distance2);
            }
        } else {
            Line edge(ToVector3(triangle->vertices[0]), ToVector3(triangle->vertices[1]));
            nearest = DistanceToSegment(&point, &edge, &closest);
            kind = COLLISION_HIT_EDGE;
            index = 0;
        }
    } else if (u + v > 1.0001f) {
        Line edge(ToVector3(triangle->vertices[1]), ToVector3(triangle->vertices[2]));
        nearest = DistanceToSegment(&point, &edge, &closest);
        kind = COLLISION_HIT_EDGE;
        index = 2;
    } else {
        nearest = std::fabs(depth);
        closest = point - ToVector3(&triangle->normal) * depth;
        kind = depth == 0.0f ? COLLISION_HIT_COINCIDENT : COLLISION_HIT_FACE;
        index = 0;
    }

    CollisionResult *result;
    if (kind == COLLISION_HIT_EDGE || kind == COLLISION_HIT_CORNER) {
        CollisionHitInfo info(closest, g_defaultHitNormal, kind, index,
                              COLLISION_CONTACT_OVERLAPPING, *range->fn_80035E2C(), nearest,
                              nearest - intersection->t.sphere.radius);
        CollisionDetail *detail = new CollisionDetail(range, info);
        result = new CollisionResult(range, detail, 0);
    } else {
        /* Matching workaround: the original builds the zero vector and fetches the normal before it
         * reads kind and index for the constructor. Passing either expression directly reads kind
         * first and changes two words (the edge branch above takes its normal directly). Revisit if
         * the original form of this branch is found. */
        const Vector3 &zero = Vector3(0.0f, 0.0f, 0.0f);
        const Vector3 &normal = *range->fn_80035E2C();
        CollisionHitInfo info(closest, normal, kind, index, COLLISION_CONTACT_OVERLAPPING, zero,
                              nearest, nearest - intersection->t.sphere.radius);
        CollisionDetail *detail = new CollisionDetail(range, info);
        result = new CollisionResult(range, detail, 0);
    }

    if (distance < 0.0f && s_negativeHits != 0) {
        if (kind == COLLISION_HIT_FACE) {
            CollisionDetail *detail = result->GetDetail();
            detail->m_info.m_distance = distance * intersection->t.sphere.radius;
            detail->m_info.SetSeparation((distance - 1.0f) * intersection->t.sphere.radius);
            s_negativeHits->InsertByDistance(result);
        } else if (result != 0) {
            delete result;
        }
    } else if (s_hits == 0) {
        s_hits = new CollisionResultList;
        s_hits->PushFront(result);
    } else {
        s_hits->InsertByDistance(result);
    }
}

/* The box that a sphere of the given radius around center covers while it moves by motion
 * (inferred: SweepSphereInWorld builds it three times with the same code). */
static inline void SweptSphereBBox(RwBBox *box, const RwV3d *center, const RwV3d *motion,
                                   RwReal radius) {
    if (motion->x < 0.0f) {
        box->sup.x = center->x + radius;
        box->inf.x = motion->x + (center->x - radius);
    } else {
        box->sup.x = motion->x + (center->x + radius);
        box->inf.x = center->x - radius;
    }
    if (motion->y < 0.0f) {
        box->sup.y = center->y + radius;
        box->inf.y = motion->y + (center->y - radius);
    } else {
        box->sup.y = motion->y + (center->y + radius);
        box->inf.y = center->y - radius;
    }
    if (motion->z < 0.0f) {
        box->sup.z = center->z + radius;
        box->inf.z = motion->z + (center->z - radius);
    } else {
        box->sup.z = motion->z + (center->z + radius);
        box->inf.z = center->z - radius;
    }
}

/* The squared length of vector (inferred helper: SweepSphereInWorld computes it the same way three
 * times). */
static inline float SquaredLength(const RwV3d *vector) {
    return vector->x * vector->x + vector->y * vector->y + vector->z * vector->z;
}

/* Collects the land's triangles that the sphere meets while it moves by motion (name inferred). It
 * walks the world's sectors and the branches of their collision trees that the box swept by the
 * sphere meets, and passes each triangle that filter accepts to fn_800221A8. planes, previous and
 * useObjectHits limit what counts as a hit there (see its declaration). A hit shortens motion:
 * after a branch with a hit the box is rebuilt for the tree walks of later sectors, and after such
 * a sector the world walk's own copy of it is rebuilt too. When a hit leaves motion shorter than
 * 0.001 the sphere rests: hits is deleted and set to null, and the remaining triangles go to
 * fn_80024AC8 with the motion it started with. Each hit becomes a new RangeTriangle,
 * CollisionDetail and CollisionResult, inserted into hits with InsertNearest while moving or
 * InsertBySortKey once resting; the first one creates the list. Returns hits. rpWorld, sphere and
 * motion must be valid and a new list is used without a null check. A sector with any user data
 * array (fn_80452C04 nonzero) must have a flag word for each triangle in array 0, and a non-null
 * hits passed in must have a first result if the sphere comes to rest, because the range of that
 * result is cast (all unchecked). */
CollisionResultList *
CollisionManager::SweepSphereInWorld(RpWorld *rpWorld, RwSphere *sphere, RwV3d *motion,
                                     CollisionPlaneList *planes, CollisionResultList *previous,
                                     CollisionFilter filter, std::intptr_t context,
                                     CollisionResultList *hits, bool useObjectHits, float radius) {
    RwV3d startMotion = *motion;
    bool resting = false;
    RwBBox box;
    CollWorldBoxIt worldIt;
    RpCollSectorBBoxIt treeIt;

    SweptSphereBBox(&box, &sphere->center, motion, radius);
    CollWorldBoxItStartMacro(&worldIt, rpWorld, &box);
    while (worldIt.top > worldIt.stack) {
        RpWorldSector *sector;
        RpCollTree *tree;

        CollWorldBoxItNext(&worldIt);
        sector = (RpWorldSector *)*worldIt.top;
        tree = *RWPLUGINOFFSET(RpCollTree *, sector, _rpCollisionWorldSectorDataOffset);
        if (tree == NULL) {
            continue;
        }
        RpTriangle *triangles = sector->triangles;
        RwV3d *vertices = sector->vertices;
        bool hasFlags = fn_80452C04(sector) != 0;
        bool sectorHit = false;

        CollTreeBoxItStartMacro(&treeIt, tree, &box, &box);
        while (treeIt.curr > treeIt.stack) {
            RwUInt16 start;
            RwUInt16 count;
            RwUInt16 i;
            RwUInt32 clipFlags;
            bool branchHit = false;

            CollTreeBoxItNextMacro(&treeIt, start, count, clipFlags);
            for (i = start; i < start + count; i++) {
                RwInt32 triIndex = (tree->map != NULL) ? tree->map[i] : i;
                RpTriangle *triangle = &triangles[triIndex];
                RwV3d *corners[3];
                RwV3d contactPoint;
                float distance;
                CollisionHitKind kind;
                int index;

                corners[0] = &vertices[triangle->vertIndex[0]];
                corners[1] = &vertices[triangle->vertIndex[1]];
                corners[2] = &vertices[triangle->vertIndex[2]];
                index = -1;
                const u32 flags =
                    hasFlags ? static_cast<u32 *>(fn_80452C4C(sector, 0)->data)[triIndex] : 0;
                CollisionFilterRecord record = {corners, 0, 0, flags, context};
                if (filter != 0 && !filter(&record)) {
                    continue;
                }

                bool found;
                if (resting) {
                    found =
                        fn_80024AC8(sphere, corners, &contactPoint, &distance, &kind, &index,
                                    planes, previous, radius, &startMotion, useObjectHits, false);
                } else {
                    found = fn_800221A8(sphere, motion, corners, &contactPoint, &distance, &kind,
                                        &index, planes, radius, previous, useObjectHits);
                }
                if (!found) {
                    continue;
                }

                if (!resting) {
                    branchHit = true;
                    sectorHit = true;
                }
                if (!resting && SquaredLength(motion) < 0.001f * 0.001f) {
                    if (hits != 0) {
                        /* The original casts the first hit's range and discards the result. */
                        CollisionResultIterator first(hits->Begin());
                        (void)dynamic_cast<RangeTriangle *>((*first)->m_range);
                    }
                    resting = true;
                    if (hits != 0) {
                        delete hits;
                        hits = 0;
                    }
                }

                RpCollisionTriangle collTri;
                RwV3d a;
                RwV3d b;
                RwReal recipLength;

                collTri.point = *corners[0];
                collTri.index = triIndex;
                collTri.vertices[0] = corners[0];
                collTri.vertices[1] = corners[1];
                collTri.vertices[2] = corners[2];
                a.x = corners[1]->x - corners[0]->x;
                a.y = corners[1]->y - corners[0]->y;
                a.z = corners[1]->z - corners[0]->z;
                b.x = corners[2]->x - corners[0]->x;
                b.y = corners[2]->y - corners[0]->y;
                b.z = corners[2]->z - corners[0]->z;
                collTri.normal.x = a.y * b.z - a.z * b.y;
                collTri.normal.y = a.z * b.x - a.x * b.z;
                collTri.normal.z = a.x * b.y - a.y * b.x;
                recipLength = _rwInvSqrt(collTri.normal.x * collTri.normal.x +
                                         collTri.normal.y * collTri.normal.y +
                                         collTri.normal.z * collTri.normal.z);
                collTri.normal.x *= recipLength;
                collTri.normal.y *= recipLength;
                collTri.normal.z *= recipLength;

                CollisionContact contact;
                if (radius - 0.001f <= distance && distance <= radius + 0.001f) {
                    contact = COLLISION_CONTACT_TOUCHING;
                } else {
                    contact = COLLISION_CONTACT_OVERLAPPING;
                }
                RangeTriangle *range = new RangeTriangle(&collTri, flags);
                CollisionDetail *detail;
                if (kind == COLLISION_HIT_EDGE || kind == COLLISION_HIT_CORNER) {
                    Vector3 point(ToVector3(&contactPoint));
                    /* the sphere's centre at the end of motion */
                    Vector3 end(sphere->center.x + motion->x, sphere->center.y + motion->y,
                                sphere->center.z + motion->z);
                    /* the direction from the hit to that centre */
                    CollisionHitInfo info(point, (end - point).Normalized(), kind, index, contact,
                                          ToVector3(&collTri.normal), distance, distance - radius);
                    detail = new CollisionDetail(range, info, SquaredLength(motion));
                } else {
                    CollisionHitInfo info(ToVector3(&contactPoint), ToVector3(&collTri.normal),
                                          kind, index, contact, Vector3(0.0f, 0.0f, 0.0f), distance,
                                          distance - radius);
                    detail = new CollisionDetail(range, info, SquaredLength(motion));
                }
                CollisionResult *result = new CollisionResult(range, detail, 0);
                if (hits == 0) {
                    hits = new CollisionResultList;
                    hits->PushFront(result);
                } else if (resting) {
                    hits->InsertBySortKey(result);
                } else {
                    hits->InsertNearest(result);
                }
            }
            if (branchHit) {
                SweptSphereBBox(&box, &sphere->center, motion, radius);
            }
        }
        if (sectorHit) {
            SweptSphereBBox(&worldIt.box, &sphere->center, motion, radius);
        }
    }
    return hits;
}

/* Removes the edge and corner hits that duplicate a face hit (name inferred): a result whose hit
 * lies on an edge or a corner of its triangle is deleted when a later result is the hit on the face
 * of a triangle with the same edge, in either direction, or the same corner. Only results whose
 * range is a triangle of the land (its kind at 0x14 is -1) take part. */
void RemoveSharedEdgeHits(CollisionResultList *hits) {
    if (hits == 0) {
        return;
    }
    CollisionResultIterator other;
    CollisionResultIterator it;
    CollisionResultIterator current;
    for (it = CollisionResultIterator(hits->Begin()); it != hits->End();) {
        current = it;
        it++;
        CollisionDetail *detail = (*current)->GetDetail();
        RangeTriangle *triangle = static_cast<RangeTriangle *>((*current)->m_range);
        if (triangle == 0 || triangle->field_0x14 != -1) {
            continue;
        }
        CollisionHitKind kind = detail->GetKind();
        if (kind != COLLISION_HIT_EDGE && kind != COLLISION_HIT_CORNER) {
            continue;
        }
        for (other = it; other != hits->End(); other++) {
            RangeTriangle *face = static_cast<RangeTriangle *>((*other)->m_range);
            CollisionDetail *faceDetail = (*other)->GetDetail();
            if (face == 0 || face->field_0x14 != -1 ||
                faceDetail->GetKind() != COLLISION_HIT_FACE) {
                continue;
            }
            /* The index of the edge or corner that was hit. It must be 0 to 2: for any other value
             * the edge ends below are read uninitialised and fn_80035F0C reads outside the vertices
             * (unchecked). */
            int index = detail->GetIndex();
            if (kind == COLLISION_HIT_EDGE) {
                Vector3 edgeStart;
                Vector3 edgeEnd;
                switch (index) {
                case 0:
                    edgeStart = triangle->fn_80035F0C(0);
                    edgeEnd = triangle->fn_80035F0C(1);
                    break;
                case 1:
                    edgeStart = triangle->fn_80035F0C(0);
                    edgeEnd = triangle->fn_80035F0C(2);
                    break;
                case 2:
                    edgeStart = triangle->fn_80035F0C(1);
                    edgeEnd = triangle->fn_80035F0C(2);
                    break;
                }
                for (int i = 0; i < 3; i++) {
                    Vector3 faceStart;
                    Vector3 faceEnd;
                    faceStart = face->fn_80035F0C(i);
                    faceEnd = face->fn_80035F0C((i + 1) % 3);
                    if ((edgeStart == faceStart && edgeEnd == faceEnd) ||
                        (edgeStart == faceEnd && edgeEnd == faceStart)) {
                        hits->Erase(current);
                        /* Leaves both inner loops for the next result; a flag tested by the loops
                         * does not give the original's direct branch. */
                        goto next;
                    }
                }
            } else {
                Vector3 vertex = triangle->fn_80035F0C(index);
                for (int i = 0; i < 3; i++) {
                    Vector3 faceVertex;
                    faceVertex = face->fn_80035F0C(i);
                    if (vertex == faceVertex) {
                        hits->Erase(current);
                        goto next;
                    }
                }
            }
        }
    next:;
    }
}

Vector3 CollisionManager::GetPushOutVector(CollisionDetail *detail, const Vector3 *center,
                                           float radius) {
    const CollisionHitInfo *info = &detail->m_info;
    switch (detail->GetKind()) {
    case COLLISION_HIT_FACE:
    case COLLISION_HIT_INSIDE:
    case COLLISION_HIT_COINCIDENT:
        return detail->GetFaceNormal() * -info->GetSeparation();
    case COLLISION_HIT_EDGE:
    case COLLISION_HIT_CORNER: {
        float along = Dot(-detail->GetFaceNormal(), detail->GetPoint() - *center);
        Vector3 nearest = detail->GetPoint() + detail->GetFaceNormal() * along;
        float depth = std::sqrt(radius * radius - DistanceSquared(nearest, *center));
        return detail->GetFaceNormal() * (depth - along);
    }
    default:
        return Vector3(0.0f, 0.0f, 0.0f);
    }
}
