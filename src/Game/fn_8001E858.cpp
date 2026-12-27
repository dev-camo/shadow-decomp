/* The collision queries against the world's blocks and probes (USA (GUPE8P) 0x8001E858-0x800221A8;
 * the original filename is unknown). */
/* Sorting these includes changes the order of five s_instance pointers in .sbss. */
#include "Game/RangeTriangle.h"
#include "Game/UnkLock_800379E4.h"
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
#include "Game/fn_8040_vector_types.h"
#include "rw/rpcollis.h"
#include "rw/rpusrdat.h"
#include "rw/rpworld.h"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;
using SonicteamUSA::System::Range::RangeTriangle;

extern "C" {
RpCollisionTriangle *fn_80020C24(RpIntersection *intersection, RpWorldSector *sector,
                                 RpCollisionTriangle *triangle, RwReal distance, void *data);
RpCollisionTriangle *fn_80020DC0(RpIntersection *intersection, RpWorldSector *sector,
                                 RpCollisionTriangle *triangle, RwReal distance, void *data);
}

/* The state of the current world walk, read by the triangle callbacks. */
static CollisionResultList *lbl_805EE044;
static CollisionResultList *lbl_805EE048;
static u32 lbl_805EE04C;
static UnkProbePredicate lbl_805EE050;
static std::intptr_t lbl_805EE054;

/* The user data flags of a world triangle (behaviour from the callbacks, which read them twice). */
static inline u32 TriangleFlags(RpWorldSector *sector, const RpCollisionTriangle *triangle) {
    if (fn_80452C04(sector) != 0) {
        return static_cast<u32 *>(fn_80452C4C(sector, 0)->data)[triangle->index];
    }
    return 0;
}

/* The unit vector along y (0x80570C00), built by the file's static initialiser. */
Vector3 lbl_80570C00(0.0f, 1.0f, 0.0f);
static RpCollisionTriangle lbl_80570C0C;

/* The probe world's destructor (USA (GUPE8P) 0x80022150) follows the file's last function,
 * fn_80021FE4, which a definition here gives (definitions are in reverse address order). */
UnkWorld_80020D40::~UnkWorld_80020D40() {}

CollisionResultList *UnkWorld_80020D40::fn_80021FE4(const Line *segment, int flags, int group,
                                                    UnkProbePredicate predicate,
                                                    std::intptr_t context) {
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
                    CollisionResult *hit =
                        fn_80021678(part->collisionWorld, segment, predicate, context, 0, 0.0f);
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
        hits = CharaColliManagerSingleton::Instance()->fn_800C5D74(segment, group, 1, hits,
                                                                   predicate, context, g_noAttack);
    }
    return hits;
}

CollisionResult *UnkWorld_80020D40::fn_80021E24(const Line *segment, int flags, int group,
                                                UnkProbePredicate predicate,
                                                std::intptr_t context) {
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
                    float distance;
                    CollisionResult *hit = fn_80021678(part->collisionWorld, &line, predicate,
                                                       context, &distance, 0.0f);
                    if (hit != 0) {
                        if (nearest != 0) {
                            delete nearest;
                        }
                        nearest = hit;
                        line.end = line.start + (line.end - line.start) * distance;
                    }
                }
            }
        }
    }
    if (flags & 2) {
        CollisionResult *hit;
        if ((hit = CharaColliManagerSingleton::Instance()->fn_800C5938(&line, group, 1, predicate,
                                                                       context, g_noAttack)) != 0) {
            if (nearest != 0) {
                delete nearest;
            }
            nearest = hit;
        }
    }
    return nearest;
}

Line::Line(const Line &other) : start(other.start), end(other.end) {}

CollisionResultList *UnkWorld_80020D40::fn_80021CA4(const UnkSphere_80021C04 *sphere, int flags,
                                                    int group, UnkProbePredicate predicate,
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
                        hits = fn_800215C0(part->collisionWorld, sphere, predicate, context, hits,
                                           negativeHits);
                    }
                }
            }
        }
    }
    if (flags & 2) {
        hits = CharaColliManagerSingleton::Instance()->fn_800C5478(sphere, group, 1, hits,
                                                                   predicate, context, g_noAttack);
    }
    return hits;
}

CollisionResultList *UnkWorld_80020D40::fn_80021934(const UnkSphere_80021C04 *sphere,
                                                    Vector3 *motion, int flags, int group,
                                                    CollisionResultList *previous,
                                                    UnkProbePredicate predicate,
                                                    std::intptr_t context, bool arg8) {
    CollisionResultList *hits = 0;
    if (flags & 1) {
        UnkHandle_80039ED4 handle = TBlockManage::GetHandle(0);
        TBlockManage *blockManager = static_cast<TBlockManage *>(fn_80045A98(handle));
        if (blockManager != 0) {
            for (int i = 0; i < TBlockManage::BLOCK_MAX; i++) {
                if (blockManager->IsInside(i, TBlockManage::INSIDE_ANY_ROW)) {
                    BlockPart *part = blockManager->GetPart(i);
                    if (part != 0 && part->collisionWorld != 0) {
                        hits = fn_80021480(part->collisionWorld, sphere, motion, previous,
                                           predicate, context, hits, !arg8);
                    }
                }
            }
        }
    }
    if (flags & 2) {
        UnkSphere_80021C04 moved(&sphere->m_center, sphere->m_radius);
        if (arg8) {
            hits = CharaColliManagerSingleton::Instance()->fn_800C4DE0(
                &moved, motion, group, 1, hits, predicate, context, g_noAttack, previous);
        } else {
            hits = CharaColliManagerSingleton::Instance()->fn_800C4DE0(
                &moved, motion, group, 1, hits, predicate, context, g_noAttack, 0);
        }
    }
    return hits;
}

CollisionResult *UnkWorld_80020D40::fn_80021678(RpWorld *rpWorld, const Line *segment,
                                                UnkProbePredicate predicate, std::intptr_t context,
                                                float *distance, float length) {
    RpIntersection intersection;
    RwLine line;
    RwV3d point;
    float nearest;
    line.start = ToRwV3d(segment->start);
    line.end = ToRwV3d(segment->end);
    intersection.type = rpINTERSECTLINE;
    intersection.t.line = line;
    nearest = 10000000.0f;
    lbl_805EE050 = predicate;
    lbl_805EE054 = context;
    UnkLockSingleton::Instance()->fn_800379DC();
    RpCollisionWorldForAllIntersections(rpWorld, &intersection, fn_80020DC0, &nearest);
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
    RangeTriangle *range = new RangeTriangle(&lbl_80570C0C, lbl_805EE04C);
    UnkProbeHitPart_8001E9E8 part(ToVector3(&point), *range->fn_80035E2C(), PROBE_HIT_FACE, -1, 1,
                                  Vector3(0.0f, 0.0f, 0.0f), length * nearest, length * nearest);
    UnkProbeHit_8001E9BC *hit = new UnkProbeHit_8001E9BC(range, part);
    CollisionResult *result = new CollisionResult(range, hit, 0);
    if (distance != 0) {
        *distance = nearest;
    }
    return result;
}

CollisionResultList *
UnkWorld_80020D40::fn_800215C0(RpWorld *rpWorld, const UnkSphere_80021C04 *sphere,
                               UnkProbePredicate predicate, std::intptr_t context,
                               CollisionResultList *hits, CollisionResultList *negativeHits) {
    RwSphere bounds;
    RpIntersection intersection;
    bounds.center = ToRwV3d(sphere->m_center);
    bounds.radius = sphere->m_radius;
    intersection.type = rpINTERSECTSPHERE;
    intersection.t.sphere = bounds;
    lbl_805EE044 = hits;
    lbl_805EE048 = negativeHits;
    lbl_805EE050 = predicate;
    lbl_805EE054 = context;
    RpCollisionWorldForAllIntersections(rpWorld, &intersection, fn_80020C24, 0);
    return lbl_805EE044;
}

CollisionResultList *
UnkWorld_80020D40::fn_80021480(RpWorld *rpWorld, const UnkSphere_80021C04 *sphere, Vector3 *motion,
                               CollisionResultList *previous, UnkProbePredicate predicate,
                               std::intptr_t context, CollisionResultList *hits, bool arg8) {
    if (motion->LengthSquared() < 0.0001f * 0.0001f) {
        *motion = Vector3(0.0f, 0.0f, 0.0f);
        return fn_800215C0(rpWorld, sphere, predicate, context, hits, 0);
    }
    RwSphere bounds;
    RwV3d step;
    bounds.center = ToRwV3d(sphere->m_center);
    bounds.radius = sphere->m_radius;
    step = ToRwV3d(*motion);
    hits = fn_8001EE0C(rpWorld, &bounds, &step, 0, previous, predicate, context, hits, arg8,
                       bounds.radius);
    *motion = ToVector3(&step);
    return hits;
}

/* WIP: solves for the parameters along two lines (behaviour from its body; names inferred). */
extern "C" void fn_800211F0(const Vector3 *a, const Vector3 *b, const Vector3 *c, const RwV3d *d,
                            float *t1, float *t2) {
    float epsilon = 0.001f * (std::fabs(a->x) + std::fabs(a->y) + std::fabs(a->z));
    if (std::fabs(d->y) > 0.001f || (d->y != 0.0f && d->x == 0.0f && d->z == 0.0f)) {
        *t2 = a->z * c->x - a->x * c->z;
        *t2 = *t2 / (a->z * b->x - a->x * b->z);
        if (std::fabs(a->x) > epsilon || a->z == 0.0f) {
            *t1 = (c->x - b->x * *t2) / a->x;
        } else {
            *t1 = (c->z - b->z * *t2) / a->z;
        }
    } else if (std::fabs(d->z) > 0.001f || (d->z != 0.0f && d->x == 0.0f)) {
        *t2 = a->y * c->x - a->x * c->y;
        *t2 = *t2 / (a->y * b->x - a->x * b->y);
        if (std::fabs(a->y) > epsilon || a->x == 0.0f) {
            *t1 = (c->y - b->y * *t2) / a->y;
        } else {
            *t1 = (c->x - b->x * *t2) / a->x;
        }
    } else {
        *t2 = a->z * c->y - a->y * c->z;
        *t2 = *t2 / (a->z * b->y - a->y * b->z);
        if (std::fabs(a->z) > epsilon || a->y == 0.0f) {
            *t1 = (c->z - b->z * *t2) / a->z;
        } else {
            *t1 = (c->y - b->y * *t2) / a->y;
        }
    }
}

/* WIP: the same solve as fn_800211F0 with d as the cross product of the two directions
 * (behaviour from its body; names inferred). */
extern "C" void fn_80020F48(const Vector3 *a, const Vector3 *b, const Vector3 *c, const Vector3 *d,
                            float *t1, float *t2) {
    float epsilonD = 0.001f * (std::fabs(d->x) + std::fabs(d->y) + std::fabs(d->z));
    float epsilonA = 0.001f * (std::fabs(a->x) + std::fabs(a->y) + std::fabs(a->z));
    if (std::fabs(d->y) > epsilonD || (d->y != 0.0f && d->x == 0.0f && d->z == 0.0f)) {
        *t2 = a->z * c->x - a->x * c->z;
        *t2 = *t2 / d->y;
        if (std::fabs(a->x) > epsilonA || a->z == 0.0f) {
            *t1 = (c->x - b->x * *t2) / a->x;
        } else {
            *t1 = (c->z - b->z * *t2) / a->z;
        }
    } else if (std::fabs(d->z) > epsilonD || (d->z != 0.0f && d->x == 0.0f)) {
        *t2 = a->y * c->x - a->x * c->y;
        *t2 = *t2 / -d->z;
        if (std::fabs(a->y) > epsilonA || a->x == 0.0f) {
            *t1 = (c->y - b->y * *t2) / a->y;
        } else {
            *t1 = (c->x - b->x * *t2) / a->x;
        }
    } else {
        *t2 = a->z * c->y - a->y * c->z;
        *t2 = *t2 / -d->x;
        if (std::fabs(a->z) > epsilonA || a->y == 0.0f) {
            *t1 = (c->z - b->z * *t2) / a->z;
        } else {
            *t1 = (c->y - b->y * *t2) / a->y;
        }
    }
}

extern "C" RpCollisionTriangle *fn_80020DC0(RpIntersection *intersection, RpWorldSector *sector,
                                            RpCollisionTriangle *triangle, RwReal distance,
                                            void *data) {
    float *nearest = static_cast<float *>(data);
    u32 flags = TriangleFlags(sector, triangle);
    UnkProbeFilterRecord record = {triangle->vertices, 0, 0, flags, lbl_805EE054};
    if (lbl_805EE050 == 0 || lbl_805EE050(&record)) {
        if (distance < *nearest) {
            *nearest = distance;
            lbl_80570C0C = *triangle;
            if (fn_80452C04(sector) != 0) {
                lbl_805EE04C = static_cast<u32 *>(fn_80452C4C(sector, 0)->data)[triangle->index];
            } else {
                lbl_805EE04C = 0;
            }
        }
    }
    return triangle;
}

extern "C" RpCollisionTriangle *fn_80020C24(RpIntersection *intersection, RpWorldSector *sector,
                                            RpCollisionTriangle *triangle, RwReal distance,
                                            void *data) {
    u32 flags = TriangleFlags(sector, triangle);
    UnkProbeFilterRecord record = {triangle->vertices, 0, 0, flags, lbl_805EE054};
    if (lbl_805EE050 == 0 || lbl_805EE050(&record)) {
        if (lbl_805EE048 == 0 && distance < 0.0f) {
            return triangle;
        }
        ProbeWorldSingleton::Instance()->fn_800201D4(intersection, sector, triangle, distance);
    }
    return triangle;
}

/* The point of the segment from start to end nearest to point (behaviour from its body; names
 * inferred). Stores it in closest when that is not null, stores PROBE_HIT_EDGE in kind and
 * middleValue in value when it lies inside the segment, or PROBE_HIT_CORNER and startValue or
 * endValue when it is an end, and returns the squared distance from point to it (DistanceSquared;
 * Vector3::LengthSquared for the start). */
extern "C" float fn_80020A60(const Vector3 *point, RwV3d start, RwV3d end, Vector3 *closest,
                             int startValue, int middleValue, int endValue,
                             UnkProbeHitKind_8001E9E8 *kind, int *value) {
    Vector3 direction(end.x - start.x, end.y - start.y, end.z - start.z);
    Vector3 toPoint(point->x - start.x, point->y - start.y, point->z - start.z);
    float t = Dot(toPoint, direction);
    if (t > 0.0f) {
        float lengthSquared = Dot(direction, direction);
        if (t >= lengthSquared) {
            if (closest != 0) {
                *closest = ToVector3(&end);
            }
            *kind = PROBE_HIT_CORNER;
            *value = endValue;
            return DistanceSquared(*point, ToVector3(&end));
        }
        Vector3 nearest(ToVector3(&start) + direction * (t / lengthSquared));
        if (closest != 0) {
            *closest = nearest;
        }
        *kind = PROBE_HIT_EDGE;
        *value = middleValue;
        return DistanceSquared(*point, nearest);
    }
    if (closest != 0) {
        *closest = ToVector3(&start);
    }
    *kind = PROBE_HIT_CORNER;
    *value = startValue;
    return toPoint.LengthSquared();
}

Line::Line(const Vector3 &start, const Vector3 &end) : start(start), end(end) {}

/* Records the hit of the query sphere on one world triangle (behaviour from its body; names
 * inferred). The sphere's centre is projected onto the triangle's plane, at distance (the
 * callback's fraction of the motion) times the radius along the normal, and solved for its
 * parameters along the two edges from the first vertex. Inside the triangle the hit is a face
 * hit (PROBE_HIT_COINCIDENT when the depth is 0) at the projection; outside it is the nearest point
 * of the nearest edge (value the edge as fn_8001E9F8 numbers them) or vertex (value the
 * vertex). Hits behind the motion's start (distance < 0) go to lbl_805EE048, which takes
 * only face hits; the others go to lbl_805EE044, which is created on the first hit. The new
 * range, hit and node are used without null checks; their operators new take a pool block or a
 * heap block and write through it unchecked themselves. */
void UnkWorld_80020D40::fn_800201D4(RpIntersection *intersection, RpWorldSector *sector,
                                    RpCollisionTriangle *triangle, float distance) {
    u32 flags = TriangleFlags(sector, triangle);
    RangeTriangle *range = new RangeTriangle(triangle, flags);
    int value = 0;
    float t1;
    float t2;
    UnkProbeHitKind_8001E9E8 kind;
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
    fn_800211F0(&edge1, &edge2, &offset, &triangle->normal, &t1, &t2);

    Vector3 closest;
    Vector3 point(ToVector3(&intersection->t.sphere.center));
    float nearest;
    if (t1 < -0.0001f) {
        if (t2 < -0.0001f) {
            Vector3 closest1;
            UnkProbeHitKind_8001E9E8 kind1;
            int value1;
            float distance1 = fn_80020A60(&point, *triangle->vertices[0], *triangle->vertices[1],
                                          &closest1, 0, 0, 1, &kind1, &value1);
            float distance2 = fn_80020A60(&point, *triangle->vertices[0], *triangle->vertices[2],
                                          &closest, 0, 1, 2, &kind, &value);
            if (distance1 < distance2) {
                closest = closest1;
                nearest = std::sqrt(distance1);
                kind = kind1;
                value = value1;
            } else {
                nearest = std::sqrt(distance2);
            }
        } else if (t1 + t2 > 1.0001f) {
            Vector3 closest1;
            UnkProbeHitKind_8001E9E8 kind1;
            int value1;
            float distance1 = fn_80020A60(&point, *triangle->vertices[2], *triangle->vertices[0],
                                          &closest1, 2, 1, 0, &kind1, &value1);
            float distance2 = fn_80020A60(&point, *triangle->vertices[2], *triangle->vertices[1],
                                          &closest, 2, 2, 1, &kind, &value);
            if (distance1 < distance2) {
                closest = closest1;
                nearest = std::sqrt(distance1);
                kind = kind1;
                value = value1;
            } else {
                nearest = std::sqrt(distance2);
            }
        } else {
            Line edge(ToVector3(triangle->vertices[0]), ToVector3(triangle->vertices[2]));
            nearest = DistanceToSegment(&point, &edge, &closest);
            kind = PROBE_HIT_EDGE;
            value = 1;
        }
    } else if (t2 < -0.0001f) {
        if (t1 + t2 > 1.0001f) {
            Vector3 closest1;
            UnkProbeHitKind_8001E9E8 kind1;
            int value1;
            float distance1 = fn_80020A60(&point, *triangle->vertices[1], *triangle->vertices[0],
                                          &closest1, 1, 0, 0, &kind1, &value1);
            float distance2 = fn_80020A60(&point, *triangle->vertices[1], *triangle->vertices[2],
                                          &closest, 1, 2, 2, &kind, &value);
            if (distance1 < distance2) {
                closest = closest1;
                nearest = std::sqrt(distance1);
                kind = kind1;
                value = value1;
            } else {
                nearest = std::sqrt(distance2);
            }
        } else {
            Line edge(ToVector3(triangle->vertices[0]), ToVector3(triangle->vertices[1]));
            nearest = DistanceToSegment(&point, &edge, &closest);
            kind = PROBE_HIT_EDGE;
            value = 0;
        }
    } else if (t1 + t2 > 1.0001f) {
        Line edge(ToVector3(triangle->vertices[1]), ToVector3(triangle->vertices[2]));
        nearest = DistanceToSegment(&point, &edge, &closest);
        kind = PROBE_HIT_EDGE;
        value = 2;
    } else {
        nearest = std::fabs(depth);
        closest = point - ToVector3(&triangle->normal) * depth;
        kind = depth == 0.0f ? PROBE_HIT_COINCIDENT : PROBE_HIT_FACE;
        value = 0;
    }

    CollisionResult *result;
    if (kind == PROBE_HIT_EDGE || kind == PROBE_HIT_CORNER) {
        UnkProbeHitPart_8001E9E8 part(closest, lbl_80570C00, kind, value, 1, *range->fn_80035E2C(),
                                      nearest, nearest - intersection->t.sphere.radius);
        UnkProbeHit_8001E9BC *hit = new UnkProbeHit_8001E9BC(range, part);
        result = new CollisionResult(range, hit, 0);
    } else {
        /* Matching workaround: the original builds the zero vector and fetches the normal
         * before it reads kind and value for the constructor. Passing either expression
         * directly reads kind first and changes two words (the edge branch above takes its
         * normal directly). Revisit if the original form of this branch is found. */
        const Vector3 &zero = Vector3(0.0f, 0.0f, 0.0f);
        const Vector3 &normal = *range->fn_80035E2C();
        UnkProbeHitPart_8001E9E8 part(closest, normal, kind, value, 1, zero, nearest,
                                      nearest - intersection->t.sphere.radius);
        UnkProbeHit_8001E9BC *hit = new UnkProbeHit_8001E9BC(range, part);
        result = new CollisionResult(range, hit, 0);
    }

    if (distance < 0.0f && lbl_805EE048 != 0) {
        if (kind == PROBE_HIT_FACE) {
            UnkProbeHit_8001E9BC *hit = result->GetHit();
            hit->m_info.m_distance = distance * intersection->t.sphere.radius;
            hit->m_info.SetSeparation((distance - 1.0f) * intersection->t.sphere.radius);
            lbl_805EE048->InsertByDistance(result);
        } else if (result != 0) {
            delete result;
        }
    } else if (lbl_805EE044 == 0) {
        lbl_805EE044 = new CollisionResultList;
        lbl_805EE044->PushFront(result);
    } else {
        lbl_805EE044->InsertByDistance(result);
    }
}

/* The box that a sphere of the given radius around center covers while it moves by motion
 * (inferred: fn_8001EE0C builds it three times with the same code). */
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

/* The squared length of vector (inferred helper: fn_8001EE0C computes it the same way three
 * times). */
static inline float SquaredLength(const RwV3d *vector) {
    return vector->x * vector->x + vector->y * vector->y + vector->z * vector->z;
}

/* Collects the world triangles that the sphere meets while it moves by motion (behaviour from its
 * body; names inferred). It walks the world sectors and collision tree branches that the box swept
 * by the sphere meets, and passes each triangle that predicate accepts (with flags and context) to
 * fn_800221A8 along with arg4, previous and arg9, whose meanings are unknown. That test can shorten
 * motion (inferred from what follows a hit): after a branch with a hit the box is rebuilt for the
 * tree walks of later sectors, and after such a sector the world walk's own copy of it is rebuilt
 * too. When a hit leaves motion shorter than 0.001 the sphere rests: hits is deleted and set to
 * null, and the remaining triangles go to fn_80024AC8 with the motion it started with. Each hit
 * becomes a new RangeTriangle, UnkProbeHit_8001E9BC and CollisionResult, inserted into hits with
 * fn_80026BF4 while moving or fn_80026EA0 once resting; the first one creates the list. Returns
 * hits. rpWorld, sphere and motion must be valid and a new list is used without a null check. A
 * sector with any user data array (fn_80452C04 nonzero) must have a flag word for each triangle in
 * array 0, and a non-null hits passed in must have a first node if the sphere comes to rest,
 * because the range of that node is cast (all unchecked). */
CollisionResultList *
UnkWorld_80020D40::fn_8001EE0C(RpWorld *rpWorld, RwSphere *sphere, RwV3d *motion,
                               UnkProbeList_80023AF0 *arg4, CollisionResultList *previous,
                               UnkProbePredicate predicate, std::intptr_t context,
                               CollisionResultList *hits, bool arg9, float radius) {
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
                RwV3d contact;
                float distance;
                UnkProbeHitKind_8001E9E8 kind;
                int index;

                corners[0] = &vertices[triangle->vertIndex[0]];
                corners[1] = &vertices[triangle->vertIndex[1]];
                corners[2] = &vertices[triangle->vertIndex[2]];
                index = -1;
                const u32 flags =
                    hasFlags ? static_cast<u32 *>(fn_80452C4C(sector, 0)->data)[triIndex] : 0;
                UnkProbeFilterRecord record = {corners, 0, 0, flags, context};
                if (predicate != 0 && !predicate(&record)) {
                    continue;
                }

                bool found;
                if (resting) {
                    found = fn_80024AC8(sphere, corners, &contact, &distance, &kind, &index, arg4,
                                        previous, radius, &startMotion, arg9, false);
                } else {
                    found = fn_800221A8(sphere, motion, corners, &contact, &distance, &kind, &index,
                                        arg4, radius, previous, arg9);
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
                        UnkProbeIterator_80027374 first(hits->Begin());
                        (void)dynamic_cast<RangeTriangle *>((*first)->field_0xC);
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

                /* 0 when the hit lies within 0.001 of the sphere's surface */
                int outside;
                if (radius - 0.001f <= distance && distance <= radius + 0.001f) {
                    outside = 0;
                } else {
                    outside = 1;
                }
                RangeTriangle *range = new RangeTriangle(&collTri, flags);
                UnkProbeHit_8001E9BC *hit;
                if (kind == PROBE_HIT_EDGE || kind == PROBE_HIT_CORNER) {
                    Vector3 point(ToVector3(&contact));
                    /* the sphere's centre at the end of motion */
                    Vector3 end(sphere->center.x + motion->x, sphere->center.y + motion->y,
                                sphere->center.z + motion->z);
                    /* the direction from the hit to that centre */
                    UnkProbeHitPart_8001E9E8 part(point, (end - point).Normalized(), kind, index,
                                                  outside, ToVector3(&collTri.normal), distance,
                                                  distance - radius);
                    hit = new UnkProbeHit_8001E9BC(range, part, SquaredLength(motion));
                } else {
                    UnkProbeHitPart_8001E9E8 part(ToVector3(&contact), ToVector3(&collTri.normal),
                                                  kind, index, outside, Vector3(0.0f, 0.0f, 0.0f),
                                                  distance, distance - radius);
                    hit = new UnkProbeHit_8001E9BC(range, part, SquaredLength(motion));
                }
                CollisionResult *result = new CollisionResult(range, hit, 0);
                if (hits == 0) {
                    hits = new CollisionResultList;
                    hits->PushFront(result);
                } else if (resting) {
                    hits->fn_80026EA0(result);
                } else {
                    hits->fn_80026BF4(result);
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

/* Removes the edge and vertex hits that duplicate a face hit (behaviour from its body; names
 * inferred): a node whose hit lies on an edge or a vertex of its triangle is deleted when a later
 * node's face hit is on a triangle with the same edge, in either direction, or the same vertex.
 * Only nodes whose range is live (its word at 0x14 is -1) take part; the ranges of edge and vertex
 * hits are RangeTriangle objects. */
extern "C" void fn_8001E9F8(CollisionResultList *hits) {
    if (hits == 0) {
        return;
    }
    UnkProbeIterator_80027374 other;
    UnkProbeIterator_80027374 it;
    UnkProbeIterator_80027374 current;
    for (it = UnkProbeIterator_80027374(hits->Begin()); it != hits->End();) {
        current = it;
        it++;
        UnkProbeHit_8001E9BC *hit = current.node->GetHit();
        RangeTriangle *triangle = static_cast<RangeTriangle *>(current.node->field_0xC);
        if (triangle == 0 || triangle->field_0x14 != -1) {
            continue;
        }
        UnkProbeHitKind_8001E9E8 kind = hit->GetKind();
        if (kind != PROBE_HIT_EDGE && kind != PROBE_HIT_CORNER) {
            continue;
        }
        for (other = it; other != hits->End(); other++) {
            RangeTriangle *face = static_cast<RangeTriangle *>(other.node->field_0xC);
            UnkProbeHit_8001E9BC *faceHit = other.node->GetHit();
            if (face == 0 || face->field_0x14 != -1 || faceHit->GetKind() != PROBE_HIT_FACE) {
                continue;
            }
            /* The index of the edge or vertex that was hit. It must be 0 to 2: for any other
             * value the edge ends below are read uninitialised and fn_80035F0C reads outside the
             * vertices (unchecked). */
            int index = hit->GetIndex();
            if (kind == PROBE_HIT_EDGE) {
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
                        /* Leaves both inner loops for the next node; a flag tested by the
                         * loops does not give the original's direct branch. */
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

Vector3 UnkWorld_80020D40::fn_8001E858(UnkProbeHit_8001E9BC *hit, const Vector3 *center,
                                       float radius) {
    const UnkProbeHitPart_8001E9E8 *part = &hit->m_info;
    switch (hit->GetKind()) {
    case PROBE_HIT_FACE:
    case PROBE_HIT_INSIDE:
    case PROBE_HIT_COINCIDENT:
        return hit->GetFaceNormal() * -part->GetSeparation();
    case PROBE_HIT_EDGE:
    case PROBE_HIT_CORNER: {
        float along = Dot(-hit->GetFaceNormal(), hit->GetPoint() - *center);
        Vector3 nearest = hit->GetPoint() + hit->GetFaceNormal() * along;
        float depth = std::sqrt(radius * radius - DistanceSquared(nearest, *center));
        return hit->GetFaceNormal() * (depth - along);
    }
    default:
        return Vector3(0.0f, 0.0f, 0.0f);
    }
}
