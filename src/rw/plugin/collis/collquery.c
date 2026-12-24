/* RenderWare collision plugin (plugin ID 0x11D): the intersection tests of a world's triangles,
 * which walk the world's sector tree and then the collision trees of its sectors. */
#include "rw/rpcollis.h"
#include "rw/rpworld.h"
#include "rw/rwmath.h"
#include "layout_check.h"

#define RwRealMax2(a, b) ((a) >= (b) ? (a) : (b))

/* A pending part of the line walk of a world's sector tree: a sector and the part of the line,
 * between parameters pa and pb, that may meet it (inferred, after the walk of a collision tree) */
typedef struct CollWorldLineEntry {
    /* 0x0 */ RpSector *sector;
    /* 0x4 */ RwReal pa;
    /* 0x8 */ RwReal pb;
} CollWorldLineEntry;
CHECK_SIZEOF(CollWorldLineEntry, 0xC);

/* A line walk of a world's sector tree (inferred): the line, the reciprocals of its direction's
 * components (0 for a zero component), a tolerance for the split tests per axis, and the entries
 * still to visit */
typedef struct CollWorldLineIt {
    /* 0x000 */ RwV3d start;
    /* 0x00C */ RwV3d delta;
    /* 0x018 */ RwV3d recip;
    /* 0x024 */ RwV3d padding;
    /* 0x030 */ CollWorldLineEntry stack[65];
    /* 0x33C */ CollWorldLineEntry *curr; /* those below it are pending */
} CollWorldLineIt;
CHECK_SIZEOF(CollWorldLineIt, 0x340);

/* The same for a collision tree. The names of these two records and of their members are those of a
 * debug build of another GameCube game with this version of the library. */
typedef struct RpCollSectorLineItNodeInfo {
    /* 0x0 */ RpCollSector *sector;
    /* 0x4 */ RwReal pa;
    /* 0x8 */ RwReal pb;
} RpCollSectorLineItNodeInfo;
CHECK_SIZEOF(RpCollSectorLineItNodeInfo, 0xC);

typedef struct RpCollSectorLineIt {
    /* 0x000 */ RpCollTree *tree;
    /* 0x004 */ RwV3d start;
    /* 0x010 */ RwV3d delta;
    /* 0x01C */ RwV3d recip;
    /* 0x028 */ RwV3d padding;
    /* 0x034 */ RpCollSector dummy; /* the whole tree */
    /* 0x03C */ RpCollSectorLineItNodeInfo stack[33];
    /* 0x1C8 */ RpCollSectorLineItNodeInfo *curr;
} RpCollSectorLineIt;
CHECK_SIZEOF(RpCollSectorLineIt, 0x1CC);

/* Calls callback for the triangles of a world that a line meets, with the distance along the line
 * (0 at its start, 1 at its end); stops when callback returns NULL */
static void WorldForAllTriIntsecLine(RpWorld *world, RpIntersection *intersection,
                                     RpIntersectionCallBackWorldTriangle callback, void *data) {
    CollWorldLineIt worldIt;
    RpCollSectorLineIt treeIt;
    RpCollisionTriangle collTri;

    worldIt.start = intersection->t.line.start;
    worldIt.delta.x = intersection->t.line.end.x - intersection->t.line.start.x;
    worldIt.delta.y = intersection->t.line.end.y - intersection->t.line.start.y;
    worldIt.delta.z = intersection->t.line.end.z - intersection->t.line.start.z;
    worldIt.recip.x = (0.0f != worldIt.delta.x) ? 1.0f / worldIt.delta.x : 0.0f;
    worldIt.recip.y = (0.0f != worldIt.delta.y) ? 1.0f / worldIt.delta.y : 0.0f;
    worldIt.recip.z = (0.0f != worldIt.delta.z) ? 1.0f / worldIt.delta.z : 0.0f;
    worldIt.padding.x =
        RwRealMax2(RwRealAbs(intersection->t.line.start.x), RwRealAbs(intersection->t.line.end.x));
    worldIt.padding.y =
        RwRealMax2(RwRealAbs(intersection->t.line.start.y), RwRealAbs(intersection->t.line.end.y));
    worldIt.padding.z =
        RwRealMax2(RwRealAbs(intersection->t.line.start.z), RwRealAbs(intersection->t.line.end.z));
    worldIt.padding.x = 1e-6f * worldIt.padding.x;
    worldIt.padding.y = 1e-6f * worldIt.padding.y;
    worldIt.padding.z = 1e-6f * worldIt.padding.z;

    worldIt.stack[0].sector = world->rootSector;
    worldIt.stack[0].pa = 0.0f;
    worldIt.stack[0].pb = 1.0f;
    worldIt.curr = &worldIt.stack[1];

    while (worldIt.curr > worldIt.stack) {
        RpWorldSector *sector;
        RpCollTree *tree;
        RpTriangle *triangles;
        RwV3d *vertices;

        /* move to the next world sector the line may meet, pushing the far side of each split the
         * line crosses */
        worldIt.curr--;
        while (worldIt.curr->sector->type >= 0) {
            RpPlaneSector *plane = (RpPlaneSector *)worldIt.curr->sector;
            /* the line's coordinates along the split axis at the walk's two parameters, and the
             * split's two extents widened by the tolerance */
            RwReal lineStart;
            RwReal lineDelta;
            RwReal p1;
            RwReal p0;
            RwReal tolerance;
            RwReal rightLo;
            RwReal leftHi;
            RwReal recip;

            lineStart = RwV3dGetCoord(worldIt.start, plane->type);
            lineDelta = RwV3dGetCoord(worldIt.delta, plane->type);
            p1 = worldIt.curr->pb * lineDelta + lineStart;
            p0 = worldIt.curr->pa * lineDelta + lineStart;
            tolerance = RwV3dGetCoord(worldIt.padding, plane->type);
            rightLo = plane->rightValue - tolerance;
            leftHi = plane->leftValue + tolerance;

            if (lineDelta > 0.0f) {
                if (rightLo > p1) {
                    worldIt.curr->sector = plane->leftSubTree;
                } else if (leftHi < p0) {
                    worldIt.curr->sector = plane->rightSubTree;
                } else {
                    worldIt.curr++;
                    recip = RwV3dGetCoord(worldIt.recip, plane->type);
                    worldIt.curr->sector = plane->leftSubTree;
                    worldIt.curr->pa = worldIt.curr[-1].pa;
                    worldIt.curr->pb = worldIt.curr[-1].pb;
                    if (leftHi < p1) {
                        worldIt.curr->pb += recip * (leftHi - p1);
                    }
                    worldIt.curr[-1].sector = plane->rightSubTree;
                    if (rightLo > p0) {
                        worldIt.curr[-1].pa += recip * (rightLo - p0);
                    }
                }
            } else {
                if (leftHi < p1) {
                    worldIt.curr->sector = plane->rightSubTree;
                } else if (rightLo > p0) {
                    worldIt.curr->sector = plane->leftSubTree;
                } else {
                    worldIt.curr++;
                    recip = RwV3dGetCoord(worldIt.recip, plane->type);
                    worldIt.curr->sector = plane->rightSubTree;
                    worldIt.curr->pa = worldIt.curr[-1].pa;
                    worldIt.curr->pb = worldIt.curr[-1].pb;
                    if (rightLo > p1) {
                        worldIt.curr->pb += recip * (rightLo - p1);
                    }
                    worldIt.curr[-1].sector = plane->leftSubTree;
                    if (leftHi < p0) {
                        worldIt.curr[-1].pa += recip * (leftHi - p0);
                    }
                }
            }
        }
        sector = (RpWorldSector *)worldIt.curr->sector;
        tree = RWPLUGINOFFSET(RpCollisionData, sector, _rpCollisionWorldSectorDataOffset)->tree;
        if (tree == NULL) {
            continue;
        }
        triangles = sector->triangles;
        vertices = sector->vertices;

        treeIt.tree = tree;
        treeIt.dummy.index = 0;
        treeIt.dummy.contents = 0xFF;
        if (tree->numSplits == 0) {
            treeIt.dummy.contents = tree->numEntries;
        }
        treeIt.start = worldIt.start;
        treeIt.delta = worldIt.delta;
        treeIt.recip = worldIt.recip;
        treeIt.padding = worldIt.padding;
        treeIt.stack[0].sector = &treeIt.dummy;
        treeIt.stack[0].pa = worldIt.curr->pa;
        treeIt.stack[0].pb = worldIt.curr->pb;
        treeIt.curr = &treeIt.stack[1];

        while (treeIt.curr > treeIt.stack) {
            RpCollSector *branch;
            RwInt32 axis;
            RpCollSectorLineItNodeInfo *curr; /* the entry being descended */
            RwUInt16 i;
            RwUInt16 start;
            RwUInt8 count;

            treeIt.curr--;

            /* descend the same way to the leaves of the sector's tree */
            /* cppcheck-suppress uninitvar ; each stack entry is set before it is read */
            while ((branch = (curr = treeIt.curr)->sector)->contents == 0xFF) {
                RpCollSplit *split;
                RwReal lineStart;
                RwReal lineDelta;
                RwReal p1;
                RwReal p0;
                RwReal tolerance;
                RwReal rightLo;
                RwReal leftHi;
                RwReal recip;

                split = &treeIt.tree->splits[branch->index];
                axis = split->leftSector.type & 0xC;
                lineStart = RwV3dGetCoord(treeIt.start, axis);
                lineDelta = RwV3dGetCoord(treeIt.delta, axis);
                p1 = curr->pb * lineDelta + lineStart;
                p0 = curr->pa * lineDelta + lineStart;
                tolerance = RwV3dGetCoord(treeIt.padding, axis);
                rightLo = split->rightSector.value - tolerance;
                leftHi = split->leftSector.value + tolerance;

                if (lineDelta > 0.0f) {
                    if (rightLo > p1) {
                        curr->sector = &split->leftSector;
                    } else if (leftHi < p0) {
                        curr->sector = &split->rightSector;
                    } else {
                        treeIt.curr++;
                        recip = RwV3dGetCoord(treeIt.recip, axis);
                        treeIt.curr->sector = &split->leftSector;
                        treeIt.curr->pa = treeIt.curr[-1].pa;
                        treeIt.curr->pb = treeIt.curr[-1].pb;
                        if (leftHi < p1) {
                            treeIt.curr->pb += recip * (leftHi - p1);
                        }
                        treeIt.curr[-1].sector = &split->rightSector;
                        if (rightLo > p0) {
                            treeIt.curr[-1].pa += recip * (rightLo - p0);
                        }
                    }
                } else {
                    if (leftHi < p1) {
                        curr->sector = &split->rightSector;
                    } else if (rightLo > p0) {
                        curr->sector = &split->leftSector;
                    } else {
                        treeIt.curr++;
                        recip = RwV3dGetCoord(treeIt.recip, axis);
                        treeIt.curr->sector = &split->rightSector;
                        treeIt.curr->pa = treeIt.curr[-1].pa;
                        treeIt.curr->pb = treeIt.curr[-1].pb;
                        if (rightLo > p1) {
                            treeIt.curr->pb += recip * (rightLo - p1);
                        }
                        treeIt.curr[-1].sector = &split->leftSector;
                        if (leftHi < p0) {
                            treeIt.curr[-1].pa += recip * (leftHi - p0);
                        }
                    }
                }
            }

            /* test the leaf's triangles */
            start = branch->index;
            count = branch->contents;
            for (i = start; i < start + count; i++) {
                RwInt32 triIndex;
                RpTriangle *triangle;
                RwV3d *v0;
                RwV3d *v1;
                RwV3d *v2;
                RwV3d edge1;
                RwV3d edge2;
                RwV3d tVec;
                RwV3d pVec;
                RwV3d qVec;
                RwReal det;
                RwReal distance;
                RwBool result;

                triIndex = (tree->map != NULL) ? tree->map[i] : i;
                triangle = &triangles[triIndex];
                v0 = &vertices[triangle->vertIndex[0]];
                v1 = &vertices[triangle->vertIndex[1]];
                v2 = &vertices[triangle->vertIndex[2]];

                /* the line-triangle test of RenderWare's intersection toolkit */
                edge1.x = v1->x - v0->x;
                edge1.y = v1->y - v0->y;
                edge1.z = v1->z - v0->z;
                edge2.x = v2->x - v0->x;
                edge2.y = v2->y - v0->y;
                edge2.z = v2->z - v0->z;
                pVec.x = worldIt.delta.y * edge2.z - worldIt.delta.z * edge2.y;
                pVec.y = worldIt.delta.z * edge2.x - worldIt.delta.x * edge2.z;
                pVec.z = worldIt.delta.x * edge2.y - worldIt.delta.y * edge2.x;
                det = edge1.x * pVec.x + edge1.y * pVec.y + edge1.z * pVec.z;
                result = det > 1e-8f;
                if (result) {
                    RwReal lo;
                    RwReal hi;
                    RwReal u;

                    lo = -det * 1e-5f;
                    hi = det - lo;
                    tVec.x = worldIt.start.x - v0->x;
                    tVec.y = worldIt.start.y - v0->y;
                    tVec.z = worldIt.start.z - v0->z;
                    u = tVec.x * pVec.x + tVec.y * pVec.y + tVec.z * pVec.z;
                    result = (u >= lo) && (u <= hi);
                    if (result) {
                        RwReal v;

                        qVec.x = tVec.y * edge1.z - tVec.z * edge1.y;
                        qVec.y = tVec.z * edge1.x - tVec.x * edge1.z;
                        qVec.z = tVec.x * edge1.y - tVec.y * edge1.x;
                        v = worldIt.delta.x * qVec.x + worldIt.delta.y * qVec.y +
                            worldIt.delta.z * qVec.z;
                        result = (v >= lo) && (u + v <= hi);
                        if (result) {
                            distance = edge2.x * qVec.x + edge2.y * qVec.y + edge2.z * qVec.z;
                            result = (distance >= lo) && (distance <= hi);
                            if (result) {
                                distance /= det;
                            }
                        }
                    }
                }

                if (result) {
                    RwV3d a;
                    RwV3d b;
                    RwReal recipLength;

                    collTri.point = *v0;
                    collTri.index = triIndex;
                    collTri.vertices[0] = v0;
                    collTri.vertices[1] = v1;
                    collTri.vertices[2] = v2;
                    a.x = v1->x - v0->x;
                    a.y = v1->y - v0->y;
                    a.z = v1->z - v0->z;
                    b.x = v2->x - v0->x;
                    b.y = v2->y - v0->y;
                    b.z = v2->z - v0->z;
                    collTri.normal.x = a.y * b.z - a.z * b.y;
                    collTri.normal.y = a.z * b.x - a.x * b.z;
                    collTri.normal.z = a.x * b.y - a.y * b.x;
                    recipLength = _rwInvSqrt(collTri.normal.x * collTri.normal.x +
                                             collTri.normal.y * collTri.normal.y +
                                             collTri.normal.z * collTri.normal.z);
                    collTri.normal.x *= recipLength;
                    collTri.normal.y *= recipLength;
                    collTri.normal.z *= recipLength;
                    if (callback(intersection, sector, &collTri, distance, data) == NULL) {
                        return;
                    }
                }
            }
        }
    }
}

/* Calls callback for the triangles of a world that meet a box, with distance 0; stops when callback
 * returns NULL */
static void WorldForAllTriIntsecBBox(RpWorld *world, RpIntersection *intersection,
                                     RpIntersectionCallBackWorldTriangle callback, void *data) {
    CollWorldBoxIt worldIt;
    RpCollSectorBBoxIt treeIt;
    RpCollisionTriangle collTri;

    CollWorldBoxItStartMacro(&worldIt, world, &intersection->t.box);
    while (worldIt.top > worldIt.stack) {
        RpWorldSector *sector;
        RpCollTree *tree;
        RpTriangle *triangles;
        RwV3d *vertices;

        CollWorldBoxItNext(&worldIt);
        sector = (RpWorldSector *)*worldIt.top;
        tree = RWPLUGINOFFSET(RpCollisionData, sector, _rpCollisionWorldSectorDataOffset)->tree;
        if (tree == NULL) {
            continue;
        }
        triangles = sector->triangles;
        vertices = sector->vertices;

        CollTreeBoxItStartMacro(&treeIt, tree, &intersection->t.box, &intersection->t.box);
        while (treeIt.curr > treeIt.stack) {
            RwUInt16 start;
            RwUInt16 count;
            RwUInt16 i;
            RwUInt32 clipFlags;

            CollTreeBoxItNextMacro(&treeIt, start, count, clipFlags);

            /* the triangles; those of a branch inside the clip box need no test */
            for (i = start; i < start + count; i++) {
                RwInt32 triIndex;
                RpTriangle *triangle;
                RwV3d *v0;
                RwV3d *v1;
                RwV3d *v2;
                RwV3d a;
                RwV3d b;
                RwReal recipLength;

                triIndex = (tree->map != NULL) ? tree->map[i] : i;
                triangle = &triangles[triIndex];
                v0 = &vertices[triangle->vertIndex[0]];
                v1 = &vertices[triangle->vertIndex[1]];
                v2 = &vertices[triangle->vertIndex[2]];
                if (clipFlags != 0 &&
                    !RtIntersectionBBoxTriangle(&intersection->t.box, v0, v1, v2)) {
                    continue;
                }

                collTri.point = *v0;
                collTri.index = triIndex;
                collTri.vertices[0] = v0;
                collTri.vertices[1] = v1;
                collTri.vertices[2] = v2;
                a.x = v1->x - v0->x;
                a.y = v1->y - v0->y;
                a.z = v1->z - v0->z;
                b.x = v2->x - v0->x;
                b.y = v2->y - v0->y;
                b.z = v2->z - v0->z;
                collTri.normal.x = a.y * b.z - a.z * b.y;
                collTri.normal.y = a.z * b.x - a.x * b.z;
                collTri.normal.z = a.x * b.y - a.y * b.x;
                recipLength = _rwInvSqrt(collTri.normal.x * collTri.normal.x +
                                         collTri.normal.y * collTri.normal.y +
                                         collTri.normal.z * collTri.normal.z);
                collTri.normal.x *= recipLength;
                collTri.normal.y *= recipLength;
                collTri.normal.z *= recipLength;
                if (callback(intersection, sector, &collTri, 0.0f, data) == NULL) {
                    return;
                }
            }
        }
    }
}

/* The box around center that reaches radius along each axis */
static void CollBBoxAround(RwBBox *box, const RwV3d *center, RwReal radius) {
    box->sup = *center;
    box->inf = *center;
    box->inf.x -= radius;
    box->inf.y -= radius;
    box->inf.z -= radius;
    box->sup.x += radius;
    box->sup.y += radius;
    box->sup.z += radius;
}

/* Calls callback for the triangles of a world that meet a sphere, with the distance of the sphere's
 * center from the triangle's plane in units of the radius; stops when callback returns NULL */
static void WorldForAllTriIntsecSphere(RpWorld *world, const RwSphere *sphere,
                                       RpIntersection *intersection,
                                       RpIntersectionCallBackWorldTriangle callback, void *data) {
    CollWorldBoxIt worldIt;
    RpCollSectorBBoxIt treeIt;
    RpCollisionTriangle collTri;
    RwBBox box;
    RwBBox clipBox;
    RwV3d center;
    RwReal distance;
    RwReal recipRadius;
    RwReal clipRadius;

    /* the sphere's bounding box, and a box inside the sphere (the cube in it, made a little
     * smaller): triangles inside it need no test */
    center = sphere->center;
    recipRadius = 1.0f / sphere->radius;
    clipRadius = 0.57f * sphere->radius;
    CollBBoxAround(&box, &center, sphere->radius);
    CollBBoxAround(&clipBox, &center, clipRadius);

    CollWorldBoxItStartMacro(&worldIt, world, &box);
    while (worldIt.top > worldIt.stack) {
        RpWorldSector *sector;
        RpCollTree *tree;
        RpTriangle *triangles;
        RwV3d *vertices;
        RwReal axisDistance;
        RwReal distance2;

        CollWorldBoxItNext(&worldIt);
        sector = (RpWorldSector *)*worldIt.top;
        tree = RWPLUGINOFFSET(RpCollisionData, sector, _rpCollisionWorldSectorDataOffset)->tree;
        if (tree == NULL) {
            continue;
        }

        /* skip trees whose bounding box is outside the sphere */
        axisDistance = (sphere->center.x < tree->bbox.inf.x)   ? tree->bbox.inf.x - sphere->center.x
                       : (sphere->center.x > tree->bbox.sup.x) ? sphere->center.x - tree->bbox.sup.x
                                                               : 0.0f;
        distance2 = axisDistance * axisDistance;
        axisDistance = (sphere->center.y < tree->bbox.inf.y)   ? tree->bbox.inf.y - sphere->center.y
                       : (sphere->center.y > tree->bbox.sup.y) ? sphere->center.y - tree->bbox.sup.y
                                                               : 0.0f;
        distance2 += axisDistance * axisDistance;
        axisDistance = (sphere->center.z < tree->bbox.inf.z)   ? tree->bbox.inf.z - sphere->center.z
                       : (sphere->center.z > tree->bbox.sup.z) ? sphere->center.z - tree->bbox.sup.z
                                                               : 0.0f;
        distance2 += axisDistance * axisDistance;
        if (!(distance2 <= sphere->radius * sphere->radius)) {
            continue;
        }
        triangles = sector->triangles;
        vertices = sector->vertices;

        CollTreeBoxItStartMacro(&treeIt, tree, &box, &clipBox);
        while (treeIt.curr > treeIt.stack) {
            RwUInt16 start;
            RwUInt16 count;
            RwUInt16 i;
            RwUInt32 clipFlags;

            CollTreeBoxItNextMacro(&treeIt, start, count, clipFlags);

            /* the triangles; those of a branch inside the clip box are inside the sphere */
            for (i = start; i < start + count; i++) {
                RwInt32 triIndex;
                RpTriangle *triangle;
                RwV3d *v0;
                RwV3d *v1;
                RwV3d *v2;

                triIndex = (tree->map != NULL) ? tree->map[i] : i;
                triangle = &triangles[triIndex];
                v0 = &vertices[triangle->vertIndex[0]];
                v1 = &vertices[triangle->vertIndex[1]];
                v2 = &vertices[triangle->vertIndex[2]];
                if (clipFlags == 0) {
                    RwV3d a;
                    RwV3d b;
                    RwReal recipLength;
                    RwV3d offset;

                    a.x = v1->x - v0->x;
                    a.y = v1->y - v0->y;
                    a.z = v1->z - v0->z;
                    b.x = v2->x - v0->x;
                    b.y = v2->y - v0->y;
                    b.z = v2->z - v0->z;
                    collTri.normal.x = a.y * b.z - a.z * b.y;
                    collTri.normal.y = a.z * b.x - a.x * b.z;
                    collTri.normal.z = a.x * b.y - a.y * b.x;
                    recipLength = _rwInvSqrt(collTri.normal.x * collTri.normal.x +
                                             collTri.normal.y * collTri.normal.y +
                                             collTri.normal.z * collTri.normal.z);
                    collTri.normal.x *= recipLength;
                    collTri.normal.y *= recipLength;
                    collTri.normal.z *= recipLength;
                    offset.x = sphere->center.x - v0->x;
                    offset.y = sphere->center.y - v0->y;
                    offset.z = sphere->center.z - v0->z;
                    distance = offset.x * collTri.normal.x + offset.y * collTri.normal.y +
                               offset.z * collTri.normal.z;
                } else if (!RtIntersectionSphereTriangle(sphere, v0, v1, v2, &collTri.normal,
                                                         &distance)) {
                    continue;
                }

                distance *= recipRadius;
                collTri.point = *v0;
                collTri.index = triIndex;
                collTri.vertices[0] = v0;
                collTri.vertices[1] = v1;
                collTri.vertices[2] = v2;
                if (callback(intersection, sector, &collTri, distance, data) == NULL) {
                    return;
                }
            }
        }
    }
}

/* Calls callback for the triangles of a world that meet the intersection primitive */
RpWorld *RpCollisionWorldForAllIntersections(RpWorld *world, RpIntersection *intersection,
                                             RpIntersectionCallBackWorldTriangle callback,
                                             void *data) {
    switch (intersection->type) {
    case rpINTERSECTLINE:
        WorldForAllTriIntsecLine(world, intersection, callback, data);
        return world;
    case rpINTERSECTSPHERE:
        WorldForAllTriIntsecSphere(world, &intersection->t.sphere, intersection, callback, data);
        return world;
    case rpINTERSECTBOX:
        WorldForAllTriIntsecBBox(world, intersection, callback, data);
        return world;
    case rpINTERSECTATOMIC: {
        RwSphere sphere = *RpAtomicGetWorldBoundingSphere(intersection->t.object);

        WorldForAllTriIntsecSphere(world, &sphere, intersection, callback, data);
        return world;
    }
    }
    return world;
}
