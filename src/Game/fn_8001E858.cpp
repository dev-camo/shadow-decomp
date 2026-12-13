/* The collision queries against the world's blocks and probes (USA (GUPE8P) 0x8001E858-0x800221A8;
 * the original filename is unknown). */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/HandleUser.h"
#include "Game/RangeTriangle.h"
#include "Game/Singleton.h"
#include "Game/TBlockManage.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkLock_800379E4.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "rw/rpcollis.h"
#include "rw/rpusrdat.h"
#include "rw/rpworld.h"
#include <cmath>

using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;
using SonicteamUSA::System::Range::RangeTriangle;

/* WIP declarations (to move into the headers once the unit is settled). */
struct UnkBlockPart_8003A540 {
    /* 0x00 */ u8 field_0x0[0xB8];
    /* 0xB8 */ RpWorld *world;
};

extern "C" {
UnkBlockPart_8003A540 *fn_8003A540(TBlockManage *block, int index);
CollisionResult *fn_80021678(UnkWorld_80020D40 *world, RpWorld *rpWorld,
                             const UnkSegment_80020A20 *segment, UnkProbePredicate predicate,
                             void *context, float *distance, float arg6);
CollisionResultList *fn_800215C0(UnkWorld_80020D40 *world, RpWorld *rpWorld,
                                 const UnkSphere_80021C04 *sphere, UnkProbePredicate predicate,
                                 void *context, CollisionResultList *hits,
                                 CollisionResultList *negativeHits);
CollisionResultList *
fn_800C5478(UnkWorld_80021B08 *world, const UnkSphere_80021C04 *sphere, int arg2, int arg3,
            CollisionResultList *hits, UnkProbePredicate predicate, void *context,
            boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack);
CollisionResult *
fn_800C5938(UnkWorld_80021B08 *world, const UnkSegment_80020A20 *segment, int arg2, int arg3,
            UnkProbePredicate predicate, void *context,
            boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack);
}

extern UnkHandle_80039ED4 lbl_80571484[];

extern "C" {
RwV3d fn_8001DFE8(const Fn8040Vector3 *vector);
CollisionResultList *fn_8001EE0C(UnkWorld_80020D40 *world, RpWorld *rpWorld, RwSphere *sphere,
                                 RwV3d *motion, int arg4, CollisionResultList *previous,
                                 UnkProbePredicate predicate, void *context,
                                 CollisionResultList *hits, bool arg9, float radius);
CollisionResultList *
fn_800C4DE0(UnkWorld_80021B08 *world, const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
            int arg3, int arg4, CollisionResultList *hits, UnkProbePredicate predicate,
            void *context,
            boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack,
            CollisionResultList *previous);
void fn_800201D4(UnkWorld_80020D40 *world, RpIntersection *intersection, RpWorldSector *sector,
                 RpCollisionTriangle *triangle, float distance);
CollisionResultList *fn_80021480(UnkWorld_80020D40 *world, RpWorld *rpWorld,
                                 const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                                 CollisionResultList *previous, UnkProbePredicate predicate,
                                 void *context, CollisionResultList *hits, bool arg8);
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
static void *lbl_805EE054;
static RpCollisionTriangle lbl_80570C0C;

/* The user data flags of a world triangle (behaviour from the callbacks, which read them twice). */
static inline u32 TriangleFlags(RpWorldSector *sector, const RpCollisionTriangle *triangle) {
    if (fn_80452C04(sector) != 0) {
        return static_cast<u32 *>(fn_80452C4C(sector, 0)->data)[triangle->index];
    }
    return 0;
}

/* The unit vector along y (0x80570C00), built by the file's static initialiser. */
Fn8040Vector3 lbl_80570C00(0.0f, 1.0f, 0.0f);

CollisionResultList *fn_80021FE4(UnkWorld_80020D40 *world, const UnkSegment_80020A20 *segment,
                                 int flags, int arg3, UnkProbePredicate predicate, void *context) {
    CollisionResultList *hits = 0;
    if (flags & 1) {
        UnkHandle_80039ED4 handle = fn_80021C80(0);
        TBlockManage *block = static_cast<TBlockManage *>(fn_80045A98(handle));
        if (block != 0) {
            const s16 *entry = block->field_0x828;
            int index;
            while ((index = *entry++) != -1) {
                UnkBlockPart_8003A540 *part = fn_8003A540(block, index);
                if (part != 0 && part->world != 0) {
                    CollisionResult *hit =
                        fn_80021678(world, part->world, segment, predicate, context, 0, 0.0f);
                    if (hit != 0) {
                        if (hits == 0) {
                            hits = new CollisionResultList;
                            hits->fn_80026BB4(hit);
                        } else {
                            hits->fn_80026D8C(hit);
                        }
                    }
                }
            }
        }
    }
    if (flags & 2) {
        hits = fn_800C5D74(fn_80021B08(), segment, arg3, 1, hits, predicate, context, lbl_805EE6A0);
    }
    return hits;
}

CollisionResult *fn_80021E24(UnkWorld_80020D40 *world, const UnkSegment_80020A20 *segment,
                             int flags, int arg3, UnkProbePredicate predicate, void *context) {
    UnkSegment_80020A20 line(*segment);
    CollisionResult *nearest = 0;
    if (flags & 1) {
        UnkHandle_80039ED4 handle = fn_80021C80(0);
        TBlockManage *block = static_cast<TBlockManage *>(fn_80045A98(handle));
        if (block != 0) {
            const s16 *entry = block->field_0x828;
            int index;
            while ((index = *entry++) != -1) {
                UnkBlockPart_8003A540 *part = fn_8003A540(block, index);
                if (part != 0 && part->world != 0) {
                    float distance;
                    CollisionResult *hit =
                        fn_80021678(world, part->world, &line, predicate, context, &distance, 0.0f);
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
        if ((hit = fn_800C5938(fn_80021B08(), &line, arg3, 1, predicate, context, lbl_805EE6A0)) !=
            0) {
            if (nearest != 0) {
                delete nearest;
            }
            nearest = hit;
        }
    }
    return nearest;
}

UnkSegment_80020A20::UnkSegment_80020A20(const UnkSegment_80020A20 &other)
    : start(other.start), end(other.end) {}

CollisionResultList *fn_80021CA4(UnkWorld_80020D40 *world, const UnkSphere_80021C04 *sphere,
                                 int flags, int arg3, UnkProbePredicate predicate, void *context,
                                 CollisionResultList *negativeHits) {
    CollisionResultList *hits = 0;
    if (flags & 1) {
        UnkHandle_80039ED4 handle = fn_80021C80(0);
        TBlockManage *block = static_cast<TBlockManage *>(fn_80045A98(handle));
        if (block != 0) {
            for (int i = 0; i < 0xA8; i++) {
                if (fn_8003AA30(block, i, 0)) {
                    UnkBlockPart_8003A540 *part = fn_8003A540(block, i);
                    if (part != 0 && part->world != 0) {
                        hits = fn_800215C0(world, part->world, sphere, predicate, context, hits,
                                           negativeHits);
                    }
                }
            }
        }
    }
    if (flags & 2) {
        hits = fn_800C5478(fn_80021B08(), sphere, arg3, 1, hits, predicate, context, lbl_805EE6A0);
    }
    return hits;
}

UnkHandle_80039ED4 fn_80021C80(int index) {
    return lbl_80571484[index];
}

CollisionResultList *fn_80021934(UnkWorld_80020D40 *world, const UnkSphere_80021C04 *sphere,
                                 Fn8040Vector3 *motion, int flags, int arg4,
                                 CollisionResultList *arg5, UnkProbePredicate predicate,
                                 void *context, bool arg8) {
    CollisionResultList *hits = 0;
    if (flags & 1) {
        UnkHandle_80039ED4 handle = fn_80021C80(0);
        TBlockManage *block = static_cast<TBlockManage *>(fn_80045A98(handle));
        if (block != 0) {
            for (int i = 0; i < 0xA8; i++) {
                if (fn_8003AA30(block, i, 0)) {
                    UnkBlockPart_8003A540 *part = fn_8003A540(block, i);
                    if (part != 0 && part->world != 0) {
                        hits = fn_80021480(world, part->world, sphere, motion, arg5, predicate,
                                           context, hits, !arg8);
                    }
                }
            }
        }
    }
    if (flags & 2) {
        UnkSphere_80021C04 moved(&sphere->m_center, sphere->m_radius);
        if (arg8) {
            hits = fn_800C4DE0(fn_80021B08(), &moved, motion, arg4, 1, hits, predicate, context,
                               lbl_805EE6A0, arg5);
        } else {
            hits = fn_800C4DE0(fn_80021B08(), &moved, motion, arg4, 1, hits, predicate, context,
                               lbl_805EE6A0, 0);
        }
    }
    return hits;
}

CollisionResult *fn_80021678(UnkWorld_80020D40 *world, RpWorld *rpWorld,
                             const UnkSegment_80020A20 *segment, UnkProbePredicate predicate,
                             void *context, float *distance, float length) {
    RpIntersection intersection;
    RwLine line;
    RwV3d point;
    float nearest;
    line.start = fn_8001DFE8(&segment->start);
    line.end = fn_8001DFE8(&segment->end);
    intersection.type = rpINTERSECTLINE;
    intersection.t.line = line;
    nearest = 10000000.0f;
    lbl_805EE050 = predicate;
    lbl_805EE054 = context;
    UnkLockSingleton::Instance()->fn_800379DC();
    fn_80442AA4(rpWorld, &intersection, fn_80020DC0, &nearest);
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
        length = fn_8040D1B4(&segment->start, &segment->end);
    }
    RangeTriangle *range = new RangeTriangle(&lbl_80570C0C, lbl_805EE04C);
    UnkProbeHitPart_8001E9E8 part(fn_800169F8(&point), *range->fn_80035E2C(), 0, -1, 1,
                                  Fn8040Vector3(0.0f, 0.0f, 0.0f), length * nearest,
                                  length * nearest);
    UnkProbeHit_8001E9BC *hit = new UnkProbeHit_8001E9BC(range, part);
    CollisionResult *result = new CollisionResult(range, hit, 0);
    if (distance != 0) {
        *distance = nearest;
    }
    return result;
}

CollisionResultList *fn_800215C0(UnkWorld_80020D40 *world, RpWorld *rpWorld,
                                 const UnkSphere_80021C04 *sphere, UnkProbePredicate predicate,
                                 void *context, CollisionResultList *hits,
                                 CollisionResultList *negativeHits) {
    RwSphere bounds;
    RpIntersection intersection;
    bounds.center = fn_8001DFE8(&sphere->m_center);
    bounds.radius = sphere->m_radius;
    intersection.type = rpINTERSECTSPHERE;
    intersection.t.sphere = bounds;
    lbl_805EE044 = hits;
    lbl_805EE048 = negativeHits;
    lbl_805EE050 = predicate;
    lbl_805EE054 = context;
    fn_80442AA4(rpWorld, &intersection, fn_80020C24, 0);
    return lbl_805EE044;
}

extern "C" CollisionResultList *fn_80021480(UnkWorld_80020D40 *world, RpWorld *rpWorld,
                                            const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                                            CollisionResultList *previous,
                                            UnkProbePredicate predicate, void *context,
                                            CollisionResultList *hits, bool arg8) {
    if (fn_8040CF2C(*motion) < 0.00000001f) {
        *motion = Fn8040Vector3(0.0f, 0.0f, 0.0f);
        return fn_800215C0(world, rpWorld, sphere, predicate, context, hits, 0);
    }
    RwSphere bounds;
    RwV3d step;
    bounds.center = fn_8001DFE8(&sphere->m_center);
    bounds.radius = sphere->m_radius;
    step = fn_8001DFE8(motion);
    hits = fn_8001EE0C(world, rpWorld, &bounds, &step, 0, previous, predicate, context, hits, arg8,
                       bounds.radius);
    *motion = fn_800169F8(&step);
    return hits;
}

/* WIP: solves for the parameters along two lines (behaviour from its body; names inferred). */
extern "C" void fn_800211F0(const Fn8040Vector3 *a, const Fn8040Vector3 *b, const Fn8040Vector3 *c,
                            const RwV3d *d, float *t1, float *t2) {
    float epsilon = 0.001f * (fn_8000A980(a->x) + fn_8000A980(a->y) + fn_8000A980(a->z));
    if (fn_8000A980(d->y) > 0.001f || (d->y != 0.0f && d->x == 0.0f && d->z == 0.0f)) {
        *t2 = a->z * c->x - a->x * c->z;
        *t2 = *t2 / (a->z * b->x - a->x * b->z);
        if (fn_8000A980(a->x) > epsilon || a->z == 0.0f) {
            *t1 = (c->x - b->x * *t2) / a->x;
        } else {
            *t1 = (c->z - b->z * *t2) / a->z;
        }
    } else if (fn_8000A980(d->z) > 0.001f || (d->z != 0.0f && d->x == 0.0f)) {
        *t2 = a->y * c->x - a->x * c->y;
        *t2 = *t2 / (a->y * b->x - a->x * b->y);
        if (fn_8000A980(a->y) > epsilon || a->x == 0.0f) {
            *t1 = (c->y - b->y * *t2) / a->y;
        } else {
            *t1 = (c->x - b->x * *t2) / a->x;
        }
    } else {
        *t2 = a->z * c->y - a->y * c->z;
        *t2 = *t2 / (a->z * b->y - a->y * b->z);
        if (fn_8000A980(a->z) > epsilon || a->y == 0.0f) {
            *t1 = (c->z - b->z * *t2) / a->z;
        } else {
            *t1 = (c->y - b->y * *t2) / a->y;
        }
    }
}

/* WIP: the same solve as fn_800211F0 with d as the cross product of the two directions
 * (behaviour from its body; names inferred). */
extern "C" void fn_80020F48(const Fn8040Vector3 *a, const Fn8040Vector3 *b, const Fn8040Vector3 *c,
                            const Fn8040Vector3 *d, float *t1, float *t2) {
    float epsilonD = 0.001f * (fn_8000A980(d->x) + fn_8000A980(d->y) + fn_8000A980(d->z));
    float epsilonA = 0.001f * (fn_8000A980(a->x) + fn_8000A980(a->y) + fn_8000A980(a->z));
    if (fn_8000A980(d->y) > epsilonD || (d->y != 0.0f && d->x == 0.0f && d->z == 0.0f)) {
        *t2 = a->z * c->x - a->x * c->z;
        *t2 = *t2 / d->y;
        if (fn_8000A980(a->x) > epsilonA || a->z == 0.0f) {
            *t1 = (c->x - b->x * *t2) / a->x;
        } else {
            *t1 = (c->z - b->z * *t2) / a->z;
        }
    } else if (fn_8000A980(d->z) > epsilonD || (d->z != 0.0f && d->x == 0.0f)) {
        *t2 = a->y * c->x - a->x * c->y;
        *t2 = *t2 / -d->z;
        if (fn_8000A980(a->y) > epsilonA || a->x == 0.0f) {
            *t1 = (c->y - b->y * *t2) / a->y;
        } else {
            *t1 = (c->x - b->x * *t2) / a->x;
        }
    } else {
        *t2 = a->z * c->y - a->y * c->z;
        *t2 = *t2 / -d->x;
        if (fn_8000A980(a->z) > epsilonA || a->y == 0.0f) {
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
        fn_800201D4(fn_80020D40(), intersection, sector, triangle, distance);
    }
    return triangle;
}

/* The point of the segment from start to end nearest to point (behaviour from its body; names
 * inferred). Stores it in closest when that is not null, stores 1 in kind and middleValue in value
 * when it lies inside the segment, or 2 and startValue or endValue when it is an end, and returns
 * the squared distance from point to it (fn_8040D180; fn_8040CF2C for the start). */
extern "C" float fn_80020A60(const Fn8040Vector3 *point, RwV3d start, RwV3d end,
                             Fn8040Vector3 *closest, int startValue, int middleValue, int endValue,
                             int *kind, int *value) {
    Fn8040Vector3 direction(end.x - start.x, end.y - start.y, end.z - start.z);
    Fn8040Vector3 toPoint(point->x - start.x, point->y - start.y, point->z - start.z);
    float t = fn_8040CF90(toPoint, direction);
    if (t > 0.0f) {
        float lengthSquared = fn_8040CF90(direction, direction);
        if (t >= lengthSquared) {
            if (closest != 0) {
                *closest = fn_800169F8(&end);
            }
            *kind = 2;
            *value = endValue;
            const Fn8040Vector3 &endPoint = fn_800169F8(&end);
            return fn_8040D180(point, &endPoint);
        }
        Fn8040Vector3 nearest(fn_800169F8(&start) + direction * (t / lengthSquared));
        if (closest != 0) {
            *closest = nearest;
        }
        *kind = 1;
        *value = middleValue;
        return fn_8040D180(point, &nearest);
    }
    if (closest != 0) {
        *closest = fn_800169F8(&start);
    }
    *kind = 2;
    *value = startValue;
    return fn_8040CF2C(toPoint);
}

UnkSegment_80020A20::UnkSegment_80020A20(const Fn8040Vector3 &start, const Fn8040Vector3 &end)
    : start(start), end(end) {}

/* Records the hit of the query sphere on one world triangle (behaviour from its body; names
 * inferred). The sphere's centre is projected onto the triangle's plane, at distance (the
 * callback's fraction of the motion) times the radius along the normal, and solved for its
 * parameters along the two edges from the first vertex. Inside the triangle the hit is a face
 * hit (kind 0, or 4 when the depth is 0) at the projection; outside it is the nearest point of
 * the nearest edge (kind 1, value the edge as fn_8001E9F8 numbers them) or vertex (kind 2, value
 * the vertex). Hits behind the motion's start (distance < 0) go to lbl_805EE048, which takes
 * only face hits; the others go to lbl_805EE044, which is created on the first hit. The new
 * range, hit and node are used without null checks; their operators new take a pool block or a
 * heap block and write through it unchecked themselves. */
void fn_800201D4(UnkWorld_80020D40 *world, RpIntersection *intersection, RpWorldSector *sector,
                 RpCollisionTriangle *triangle, float distance) {
    u32 flags = TriangleFlags(sector, triangle);
    RangeTriangle *range = new RangeTriangle(triangle, flags);
    int value = 0;
    float t1;
    float t2;
    int kind;
    float depth = intersection->t.sphere.radius * distance;
    RwV3d projected;
    projected.x = triangle->normal.x * -depth;
    projected.y = triangle->normal.y * -depth;
    projected.z = triangle->normal.z * -depth;
    projected.x += intersection->t.sphere.center.x;
    projected.y += intersection->t.sphere.center.y;
    projected.z += intersection->t.sphere.center.z;
    Fn8040Vector3 edge1;
    Fn8040Vector3 edge2;
    Fn8040Vector3 offset;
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

    Fn8040Vector3 closest;
    Fn8040Vector3 point(fn_800169F8(&intersection->t.sphere.center));
    float nearest;
    if (t1 < -0.0001f) {
        if (t2 < -0.0001f) {
            Fn8040Vector3 closest1;
            int kind1;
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
            Fn8040Vector3 closest1;
            int kind1;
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
            UnkSegment_80020A20 edge(fn_800169F8(triangle->vertices[0]),
                                     fn_800169F8(triangle->vertices[2]));
            nearest = fn_8003C63C(&point, &edge, &closest);
            kind = 1;
            value = 1;
        }
    } else if (t2 < -0.0001f) {
        if (t1 + t2 > 1.0001f) {
            Fn8040Vector3 closest1;
            int kind1;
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
            UnkSegment_80020A20 edge(fn_800169F8(triangle->vertices[0]),
                                     fn_800169F8(triangle->vertices[1]));
            nearest = fn_8003C63C(&point, &edge, &closest);
            kind = 1;
            value = 0;
        }
    } else if (t1 + t2 > 1.0001f) {
        UnkSegment_80020A20 edge(fn_800169F8(triangle->vertices[1]),
                                 fn_800169F8(triangle->vertices[2]));
        nearest = fn_8003C63C(&point, &edge, &closest);
        kind = 1;
        value = 2;
    } else {
        nearest = fn_8000A980(depth);
        closest = point - fn_800169F8(&triangle->normal) * depth;
        kind = depth == 0.0f ? 4 : 0;
        value = 0;
    }

    CollisionResult *result;
    if (kind == 1 || kind == 2) {
        UnkProbeHitPart_8001E9E8 part(closest, lbl_80570C00, kind, value, 1, *range->fn_80035E2C(),
                                      nearest, nearest - intersection->t.sphere.radius);
        UnkProbeHit_8001E9BC *hit = new UnkProbeHit_8001E9BC(range, part);
        result = new CollisionResult(range, hit, 0);
    } else {
        /* Matching workaround: the original builds the zero vector and fetches the normal
         * before it reads kind and value for the constructor. Passing either expression
         * directly reads kind first and changes two words (the edge branch above takes its
         * normal directly). Revisit if the original form of this branch is found. */
        const Fn8040Vector3 &zero = Fn8040Vector3(0.0f, 0.0f, 0.0f);
        const Fn8040Vector3 &normal = *range->fn_80035E2C();
        UnkProbeHitPart_8001E9E8 part(closest, normal, kind, value, 1, zero, nearest,
                                      nearest - intersection->t.sphere.radius);
        UnkProbeHit_8001E9BC *hit = new UnkProbeHit_8001E9BC(range, part);
        result = new CollisionResult(range, hit, 0);
    }

    if (distance < 0.0f && lbl_805EE048 != 0) {
        if (kind == 0) {
            UnkProbeHit_8001E9BC *hit = result->hit;
            hit->field_0xC.field_0xC = distance * intersection->t.sphere.radius;
            hit->field_0xC.field_0x10 = (distance - 1.0f) * intersection->t.sphere.radius;
            lbl_805EE048->fn_80026D8C(result);
        } else if (result != 0) {
            delete result;
        }
    } else if (lbl_805EE044 == 0) {
        lbl_805EE044 = new CollisionResultList;
        lbl_805EE044->fn_80026BB4(result);
    } else {
        lbl_805EE044->fn_80026D8C(result);
    }
}

void *RangeTriangle::operator new(unsigned long size) {
    RangeTriangle *block = 0;
    RangeTrianglePool::Instance()->Take(&block);
    if (block != 0) {
        block->m_poolHeap = false;
    } else {
        block = static_cast<RangeTriangle *>(fn_80049B90(size, 2));
        if (block != 0) {
            block->m_poolHeap = true;
        }
    }
    block->m_poolNext = 0;
    block->m_poolPrev = 0;
    return block;
}

UnkProbeHitPart_8001E9E8::UnkProbeHitPart_8001E9E8(const Fn8040Vector3 &point,
                                                   const Fn8040Vector3 &normal, int arg2, int arg3,
                                                   int arg4, const Fn8040Vector3 &arg5, float arg6,
                                                   float arg7)
    : field_0x0(point), field_0xC(arg6), field_0x10(arg7), field_0x14(normal), field_0x20(arg5),
      field_0x2C(arg2), field_0x30(arg3), field_0x34(arg4) {}

UnkProbeHitPart_8001E9E8::UnkProbeHitPart_8001E9E8()
    : field_0x2C(0), field_0x30(-1), field_0x34(1) {}

void *UnkProbeHit_8001E9BC::operator new(unsigned long size) {
    UnkProbeHit_8001E9BC *block = 0;
    UnkProbeHitPool::Instance()->Take(&block);
    if (block != 0) {
        block->m_poolHeap = false;
    } else {
        block = static_cast<UnkProbeHit_8001E9BC *>(fn_80049B90(size, 2));
        if (block != 0) {
            block->m_poolHeap = true;
        }
    }
    block->m_poolNext = 0;
    block->m_poolPrev = 0;
    return block;
}

CollisionResult::CollisionResult(SonicteamUSA::System::Range::RangeBase *range,
                                 UnkProbeHit_8001E9BC *hit, int arg2)
    : field_0x8(arg2), field_0xC(range), field_0x10(0), hit(hit) {}

void *CollisionResultList::operator new(unsigned long size) {
    CollisionResultList *block = 0;
    UnkResultListPool::Instance()->fn_800268B0(&block);
    if (block != 0) {
        block->m_poolHeap = false;
    } else {
        block = static_cast<CollisionResultList *>(fn_80049B90(size, 2));
        if (block != 0) {
            block->m_poolHeap = true;
        }
    }
    block->m_poolNext = 0;
    block->m_poolPrev = 0;
    return block;
}

CollisionResult *CollisionResultList::fn_8001EE04() {
    return first;
}

/* The word at 0x3C of the hit (its part's word at 0x30; behaviour from its body). */
extern "C" int fn_8001EDF4(UnkProbeHit_8001E9BC *hit) {
    return hit->field_0xC.field_0x30;
}

CollisionResult *CollisionResultList::fn_8001EDEC() {
    return end;
}

/* Removes the edge and vertex hits that duplicate a face hit (behaviour from its body; names
 * inferred): a node whose hit lies on an edge (kind 1) or a vertex (kind 2) of its triangle is
 * deleted when a later node's face hit (kind 0) is on a triangle with the same edge, in either
 * direction, or the same vertex. Only nodes whose range is live (its word at 0x14 is -1) take
 * part; the ranges of kind 1 and 2 hits are RangeTriangle objects. */
extern "C" void fn_8001E9F8(CollisionResultList *hits) {
    if (hits == 0) {
        return;
    }
    UnkProbeIterator_80027374 other;
    UnkProbeIterator_80027374 it;
    UnkProbeIterator_80027374 current;
    for (it = UnkProbeIterator_80027374(hits->fn_8001EE04()); it != hits->fn_8001EDEC();) {
        current = it;
        fn_80027374(&it, 0);
        UnkProbeHit_8001E9BC *hit = current.node->hit;
        RangeTriangle *triangle = static_cast<RangeTriangle *>(current.node->field_0xC);
        if (triangle == 0 || triangle->field_0x14 != -1) {
            continue;
        }
        int kind = fn_8001E9F0(hit);
        if (kind != 1 && kind != 2) {
            continue;
        }
        for (other = it; other != hits->fn_8001EDEC(); fn_80027374(&other, 0)) {
            RangeTriangle *face = static_cast<RangeTriangle *>(other.node->field_0xC);
            UnkProbeHit_8001E9BC *faceHit = other.node->hit;
            if (face == 0 || face->field_0x14 != -1 || fn_8001E9F0(faceHit) != 0) {
                continue;
            }
            /* The edge index (kind 1) or vertex index (kind 2) of the hit. It must be 0 to 2:
             * for any other value the edge ends below are read uninitialised and
             * fn_80035F0C reads outside the vertices (unchecked). */
            int index = fn_8001EDF4(hit);
            if (kind == 1) {
                Fn8040Vector3 edgeStart;
                Fn8040Vector3 edgeEnd;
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
                    Fn8040Vector3 faceStart;
                    Fn8040Vector3 faceEnd;
                    faceStart = face->fn_80035F0C(i);
                    faceEnd = face->fn_80035F0C((i + 1) % 3);
                    if ((edgeStart == faceStart && edgeEnd == faceEnd) ||
                        (edgeStart == faceEnd && edgeEnd == faceStart)) {
                        hits->fn_80026AAC(current);
                        /* Leaves both inner loops for the next node; a flag tested by the
                         * loops does not give the original's direct branch. */
                        goto next;
                    }
                }
            } else {
                Fn8040Vector3 vertex = triangle->fn_80035F0C(index);
                for (int i = 0; i < 3; i++) {
                    Fn8040Vector3 faceVertex;
                    faceVertex = face->fn_80035F0C(i);
                    if (vertex == faceVertex) {
                        hits->fn_80026AAC(current);
                        goto next;
                    }
                }
            }
        }
    next:;
    }
}

int fn_8001E9F0(UnkProbeHit_8001E9BC *hit) {
    return hit->field_0xC.field_0x2C;
}

float fn_8001E9E8(UnkProbeHitPart_8001E9E8 *part) {
    return part->field_0x10;
}

Fn8040Vector3 *fn_8001E9C4(UnkProbeHit_8001E9BC *hit) {
    int kind = hit->field_0xC.field_0x2C;
    if (kind == 1 || kind == 2) {
        return &hit->field_0xC.field_0x20;
    }
    return &hit->field_0xC.field_0x14;
}

Fn8040Vector3 *fn_8001E9BC(UnkProbeHit_8001E9BC *hit) {
    return &hit->field_0xC.field_0x0;
}

Fn8040Vector3 fn_8001E858(UnkWorld_80020D40 *world, UnkProbeHit_8001E9BC *hit,
                          const Fn8040Vector3 *center, float radius) {
    UnkProbeHitPart_8001E9E8 *part = &hit->field_0xC;
    switch (fn_8001E9F0(hit)) {
    case 0:
    case 3:
    case 4:
        return *fn_8001E9C4(hit) * -fn_8001E9E8(part);
    case 1:
    case 2: {
        float along = fn_8040CF90(fn_80016284(*fn_8001E9C4(hit)), *fn_8001E9BC(hit) - *center);
        Fn8040Vector3 nearest = *fn_8001E9BC(hit) + *fn_8001E9C4(hit) * along;
        float depth = std::sqrt(radius * radius - fn_8040D180(&nearest, center));
        return *fn_8001E9C4(hit) * (depth - along);
    }
    default:
        return Fn8040Vector3(0.0f, 0.0f, 0.0f);
    }
}
