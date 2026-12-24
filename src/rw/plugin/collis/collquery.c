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
    RwV3dSub(&worldIt.delta, &intersection->t.line.end, &intersection->t.line.start);
    worldIt.recip.x = (0.0f != worldIt.delta.x) ? 1.0f / worldIt.delta.x : 0.0f;
    worldIt.recip.y = (0.0f != worldIt.delta.y) ? 1.0f / worldIt.delta.y : 0.0f;
    worldIt.recip.z = (0.0f != worldIt.delta.z) ? 1.0f / worldIt.delta.z : 0.0f;
    worldIt.padding.x =
        RwRealMax2(RwRealAbs(intersection->t.line.start.x), RwRealAbs(intersection->t.line.end.x));
    worldIt.padding.y =
        RwRealMax2(RwRealAbs(intersection->t.line.start.y), RwRealAbs(intersection->t.line.end.y));
    worldIt.padding.z =
        RwRealMax2(RwRealAbs(intersection->t.line.start.z), RwRealAbs(intersection->t.line.end.z));
    RwV3dScale(&worldIt.padding, &worldIt.padding, 1e-6f);

    worldIt.stack[0].sector = world->rootSector;
    worldIt.stack[0].pa = 0.0f;
    worldIt.stack[0].pb = 1.0f;
    worldIt.curr = &worldIt.stack[1];

    while (worldIt.curr > worldIt.stack) {
        RpWorldSector *sector;
        RpCollTree *tree;
        RpTriangle *tris;
        RwV3d *verts;

        /* move to the next world sector the line may meet, pushing the far side of each split the
         * line crosses */
        worldIt.curr--;
        while (worldIt.curr->sector->type >= 0) {
            RpPlaneSector *plane = (RpPlaneSector *)worldIt.curr->sector;
            /* the line's coordinates along the split axis at the walk's two parameters, and the
             * split's two extents widened by the tolerance */
            RwReal del;
            RwReal sta;
            RwReal end;
            RwReal rec;
            RwReal pad;
            RwReal padLo;
            RwReal padHi;

            del = RwV3dGetCoord(worldIt.delta, plane->type);
            sta = RwV3dGetCoord(worldIt.start, plane->type);
            end = worldIt.curr->pb * del + sta;
            sta = worldIt.curr->pa * del + sta;
            pad = RwV3dGetCoord(worldIt.padding, plane->type);
            padLo = plane->rightValue - pad;
            padHi = plane->leftValue + pad;

            if (del > 0.0f) {
                if (padLo > end) {
                    worldIt.curr->sector = plane->leftSubTree;
                } else if (padHi < sta) {
                    worldIt.curr->sector = plane->rightSubTree;
                } else {
                    worldIt.curr++;
                    rec = RwV3dGetCoord(worldIt.recip, plane->type);
                    worldIt.curr->sector = plane->leftSubTree;
                    worldIt.curr->pa = worldIt.curr[-1].pa;
                    worldIt.curr->pb = worldIt.curr[-1].pb;
                    if (padHi < end) {
                        worldIt.curr->pb += rec * (padHi - end);
                    }
                    worldIt.curr[-1].sector = plane->rightSubTree;
                    if (padLo > sta) {
                        worldIt.curr[-1].pa += rec * (padLo - sta);
                    }
                }
            } else {
                if (padHi < end) {
                    worldIt.curr->sector = plane->rightSubTree;
                } else if (padLo > sta) {
                    worldIt.curr->sector = plane->leftSubTree;
                } else {
                    worldIt.curr++;
                    rec = RwV3dGetCoord(worldIt.recip, plane->type);
                    worldIt.curr->sector = plane->rightSubTree;
                    worldIt.curr->pa = worldIt.curr[-1].pa;
                    worldIt.curr->pb = worldIt.curr[-1].pb;
                    if (padLo > end) {
                        worldIt.curr->pb += rec * (padLo - end);
                    }
                    worldIt.curr[-1].sector = plane->leftSubTree;
                    if (padHi < sta) {
                        worldIt.curr[-1].pa += rec * (padHi - sta);
                    }
                }
            }
        }
        sector = (RpWorldSector *)worldIt.curr->sector;
        tree = RWPLUGINOFFSET(RpCollisionData, sector, _rpCollisionWorldSectorDataOffset)->tree;
        if (tree == NULL) {
            continue;
        }
        tris = sector->triangles;
        verts = sector->vertices;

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
                RwReal del;
                RwReal sta;
                RwReal end;
                RwReal rec;
                RwReal pad;
                RwReal padLo;
                RwReal padHi;

                split = &treeIt.tree->splits[branch->index];
                axis = split->leftSector.type & 0xC;
                del = RwV3dGetCoord(treeIt.delta, axis);
                sta = RwV3dGetCoord(treeIt.start, axis);
                end = curr->pb * del + sta;
                sta = curr->pa * del + sta;
                pad = RwV3dGetCoord(treeIt.padding, axis);
                padLo = split->rightSector.value - pad;
                padHi = split->leftSector.value + pad;

                if (del > 0.0f) {
                    if (padLo > end) {
                        curr->sector = &split->leftSector;
                    } else if (padHi < sta) {
                        curr->sector = &split->rightSector;
                    } else {
                        treeIt.curr++;
                        rec = RwV3dGetCoord(treeIt.recip, axis);
                        treeIt.curr->sector = &split->leftSector;
                        treeIt.curr->pa = treeIt.curr[-1].pa;
                        treeIt.curr->pb = treeIt.curr[-1].pb;
                        if (padHi < end) {
                            treeIt.curr->pb += rec * (padHi - end);
                        }
                        treeIt.curr[-1].sector = &split->rightSector;
                        if (padLo > sta) {
                            treeIt.curr[-1].pa += rec * (padLo - sta);
                        }
                    }
                } else {
                    if (padHi < end) {
                        curr->sector = &split->rightSector;
                    } else if (padLo > sta) {
                        curr->sector = &split->leftSector;
                    } else {
                        treeIt.curr++;
                        rec = RwV3dGetCoord(treeIt.recip, axis);
                        treeIt.curr->sector = &split->rightSector;
                        treeIt.curr->pa = treeIt.curr[-1].pa;
                        treeIt.curr->pb = treeIt.curr[-1].pb;
                        if (padLo > end) {
                            treeIt.curr->pb += rec * (padLo - end);
                        }
                        treeIt.curr[-1].sector = &split->leftSector;
                        if (padHi < sta) {
                            treeIt.curr[-1].pa += rec * (padHi - sta);
                        }
                    }
                }
            }

            /* test the leaf's triangles */
            start = branch->index;
            count = branch->contents;
            for (i = start; i < start + count; i++) {
                RwInt32 index;
                RpTriangle *tri;
                RwV3d *v0;
                RwV3d *v1;
                RwV3d *v2;
                RwV3d edge1;
                RwV3d edge2;
                RwV3d tVec;
                RwV3d pVec;
                RwV3d qVec;
                RwReal det;
                RwReal dist;
                RwBool result;

                index = (tree->map != NULL) ? tree->map[i] : i;
                tri = &tris[index];
                v0 = &verts[tri->vertIndex[0]];
                v1 = &verts[tri->vertIndex[1]];
                v2 = &verts[tri->vertIndex[2]];

                /* the line-triangle test of RenderWare's intersection toolkit */
                RwV3dSub(&edge1, v1, v0);
                RwV3dSub(&edge2, v2, v0);
                RwV3dCrossProduct(&pVec, &worldIt.delta, &edge2);
                det = RwV3dDotProduct(&edge1, &pVec);
                result = det > 1e-8f;
                if (result) {
                    RwReal lo;
                    RwReal hi;
                    RwReal u;

                    lo = -det * 1e-5f;
                    hi = det - lo;
                    RwV3dSub(&tVec, &worldIt.start, v0);
                    u = RwV3dDotProduct(&tVec, &pVec);
                    result = (u >= lo) && (u <= hi);
                    if (result) {
                        RwReal v;

                        RwV3dCrossProduct(&qVec, &tVec, &edge1);
                        v = RwV3dDotProduct(&worldIt.delta, &qVec);
                        result = (v >= lo) && (u + v <= hi);
                        if (result) {
                            dist = RwV3dDotProduct(&edge2, &qVec);
                            result = (dist >= lo) && (dist <= hi);
                            if (result) {
                                dist /= det;
                            }
                        }
                    }
                }

                if (result) {
                    RwV3d vTmp;
                    RwV3d vTmp2;
                    RwReal recipLength;
                    RwReal lengthSq;

                    collTri.point = *v0;
                    collTri.index = index;
                    collTri.vertices[0] = v0;
                    collTri.vertices[1] = v1;
                    collTri.vertices[2] = v2;
                    RwV3dSub(&vTmp, v1, v0);
                    RwV3dSub(&vTmp2, v2, v0);
                    RwV3dCrossProduct(&collTri.normal, &vTmp, &vTmp2);
                    lengthSq = RwV3dDotProduct(&collTri.normal, &collTri.normal);
                    recipLength = _rwInvSqrt(lengthSq);
                    RwV3dScale(&collTri.normal, &collTri.normal, recipLength);
                    if (callback(intersection, sector, &collTri, dist, data) == NULL) {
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
        RpTriangle *tris;
        RwV3d *verts;

        CollWorldBoxItNext(&worldIt);
        sector = (RpWorldSector *)*worldIt.top;
        tree = RWPLUGINOFFSET(RpCollisionData, sector, _rpCollisionWorldSectorDataOffset)->tree;
        if (tree == NULL) {
            continue;
        }
        tris = sector->triangles;
        verts = sector->vertices;

        CollTreeBoxItStartMacro(&treeIt, tree, &intersection->t.box, &intersection->t.box);
        while (treeIt.curr > treeIt.stack) {
            RwUInt16 start;
            RwUInt16 count;
            RwUInt16 i;
            RwUInt32 clip;

            CollTreeBoxItNextMacro(&treeIt, start, count, clip);

            /* the triangles; those of a branch inside the clip box need no test */
            for (i = start; i < start + count; i++) {
                RwInt32 index;
                RpTriangle *tri;
                RwV3d *v0;
                RwV3d *v1;
                RwV3d *v2;
                RwV3d vTmp;
                RwV3d vTmp2;
                RwReal recipLength;
                RwReal lengthSq;

                index = (tree->map != NULL) ? tree->map[i] : i;
                tri = &tris[index];
                v0 = &verts[tri->vertIndex[0]];
                v1 = &verts[tri->vertIndex[1]];
                v2 = &verts[tri->vertIndex[2]];
                if (clip != 0 && !RtIntersectionBBoxTriangle(&intersection->t.box, v0, v1, v2)) {
                    continue;
                }

                collTri.point = *v0;
                collTri.index = index;
                collTri.vertices[0] = v0;
                collTri.vertices[1] = v1;
                collTri.vertices[2] = v2;
                RwV3dSub(&vTmp, v1, v0);
                RwV3dSub(&vTmp2, v2, v0);
                RwV3dCrossProduct(&collTri.normal, &vTmp, &vTmp2);
                lengthSq = RwV3dDotProduct(&collTri.normal, &collTri.normal);
                recipLength = _rwInvSqrt(lengthSq);
                RwV3dScale(&collTri.normal, &collTri.normal, recipLength);
                if (callback(intersection, sector, &collTri, 0.0f, data) == NULL) {
                    return;
                }
            }
        }
    }
}

/* Calls callback for the triangles of a world that meet a sphere, with the distance of the sphere's
 * center from the triangle's plane in units of the radius; stops when callback returns NULL */
static void WorldForAllTriIntsecSphere(RpWorld *world, const RwSphere *sphere,
                                       RpIntersection *intersection,
                                       RpIntersectionCallBackWorldTriangle callback, void *data) {
    CollWorldBoxIt worldIt;
    RpCollSectorBBoxIt treeIt;
    RpCollisionTriangle collTri;
    RwBBox bbox;
    RwBBox innerBBox;
    RwReal dist;
    RwReal recipRadius;
    RwReal innerSize;

    /* the sphere's bounding box, and a box inside the sphere (the cube in it, made a little
     * smaller): triangles inside it need no test */
    recipRadius = 1.0f / sphere->radius;
    innerSize = 0.57f * sphere->radius;
    bbox.sup = sphere->center;
    bbox.inf = sphere->center;
    bbox.inf.x -= sphere->radius;
    bbox.inf.y -= sphere->radius;
    bbox.inf.z -= sphere->radius;
    bbox.sup.x += sphere->radius;
    bbox.sup.y += sphere->radius;
    bbox.sup.z += sphere->radius;
    innerBBox.sup = sphere->center;
    innerBBox.inf = sphere->center;
    innerBBox.inf.x -= innerSize;
    innerBBox.inf.y -= innerSize;
    innerBBox.inf.z -= innerSize;
    innerBBox.sup.x += innerSize;
    innerBBox.sup.y += innerSize;
    innerBBox.sup.z += innerSize;

    CollWorldBoxItStartMacro(&worldIt, world, &bbox);
    while (worldIt.top > worldIt.stack) {
        RpWorldSector *sector;
        RpCollTree *tree;
        RpTriangle *tris;
        RwV3d *verts;
        RwReal axisDistance;
        RwReal distSq;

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
        distSq = axisDistance * axisDistance;
        axisDistance = (sphere->center.y < tree->bbox.inf.y)   ? tree->bbox.inf.y - sphere->center.y
                       : (sphere->center.y > tree->bbox.sup.y) ? sphere->center.y - tree->bbox.sup.y
                                                               : 0.0f;
        distSq += axisDistance * axisDistance;
        axisDistance = (sphere->center.z < tree->bbox.inf.z)   ? tree->bbox.inf.z - sphere->center.z
                       : (sphere->center.z > tree->bbox.sup.z) ? sphere->center.z - tree->bbox.sup.z
                                                               : 0.0f;
        distSq += axisDistance * axisDistance;
        if (!(distSq <= sphere->radius * sphere->radius)) {
            continue;
        }
        tris = sector->triangles;
        verts = sector->vertices;

        CollTreeBoxItStartMacro(&treeIt, tree, &bbox, &innerBBox);
        while (treeIt.curr > treeIt.stack) {
            RwUInt16 start;
            RwUInt16 count;
            RwUInt16 i;
            RwUInt32 clip;

            CollTreeBoxItNextMacro(&treeIt, start, count, clip);

            /* the triangles; those of a branch inside the clip box are inside the sphere */
            for (i = start; i < start + count; i++) {
                RwInt32 index;
                RpTriangle *tri;
                RwV3d *v0;
                RwV3d *v1;
                RwV3d *v2;

                index = (tree->map != NULL) ? tree->map[i] : i;
                tri = &tris[index];
                v0 = &verts[tri->vertIndex[0]];
                v1 = &verts[tri->vertIndex[1]];
                v2 = &verts[tri->vertIndex[2]];
                if (clip == 0) {
                    RwV3d vTmp;
                    RwV3d vTmp2;
                    RwReal recipLength;
                    RwReal lengthSq;
                    RwV3d offset;

                    RwV3dSub(&vTmp, v1, v0);
                    RwV3dSub(&vTmp2, v2, v0);
                    RwV3dCrossProduct(&collTri.normal, &vTmp, &vTmp2);
                    lengthSq = RwV3dDotProduct(&collTri.normal, &collTri.normal);
                    recipLength = _rwInvSqrt(lengthSq);
                    RwV3dScale(&collTri.normal, &collTri.normal, recipLength);
                    RwV3dSub(&offset, &sphere->center, v0);
                    dist = RwV3dDotProduct(&offset, &collTri.normal);
                } else if (!RtIntersectionSphereTriangle(sphere, v0, v1, v2, &collTri.normal,
                                                         &dist)) {
                    continue;
                }

                dist *= recipRadius;
                collTri.point = *v0;
                collTri.index = index;
                collTri.vertices[0] = v0;
                collTri.vertices[1] = v1;
                collTri.vertices[2] = v2;
                if (callback(intersection, sector, &collTri, dist, data) == NULL) {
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
