/* RenderWare intersection tests of triangles with spheres and boxes. */
#include "rw/rwcore.h"

/* The bits of a real, for testing its sign. The reads are plain: with the volatile members of
 * RwSplitBits the compiler loads the third value of a test first, and the original loads it last
 * (USA (GUPE8P) 0x8047B80C). */
#define REALBITS(real) (*(const RwInt32 *)&(real))

/* Rejects a triangle whose vertex offsets from the sphere's center along one axis all lie beyond
 * the radius on the same side. n is 0 when no offset is negative, and -3 when all of them are. */
#define SPHEREAXISREJECT(a, b, c, radius)                                                          \
    do {                                                                                           \
        RwInt32 n = (REALBITS(a) >> 31) + (REALBITS(b) >> 31) + (REALBITS(c) >> 31);               \
                                                                                                   \
        if (n == 0) {                                                                              \
            RwReal r1 = (a) - (radius);                                                            \
            RwReal r2 = (b) - (radius);                                                            \
            RwReal r3 = (c) - (radius);                                                            \
                                                                                                   \
            if ((REALBITS(r1) | REALBITS(r2) | REALBITS(r3)) >= 0) {                               \
                return FALSE;                                                                      \
            }                                                                                      \
        } else if (n == -3) {                                                                      \
            RwReal r1 = (a) + (radius);                                                            \
            RwReal r2 = (b) + (radius);                                                            \
            RwReal r3 = (c) + (radius);                                                            \
                                                                                                   \
            if ((REALBITS(r1) & REALBITS(r2) & REALBITS(r3)) < 0) {                                \
                return FALSE;                                                                      \
            }                                                                                      \
        }                                                                                          \
    } while (0)

RwBool RtIntersectionSphereTriangle(const RwSphere *sphere, const RwV3d *v0, const RwV3d *v1,
                                    const RwV3d *v2, RwV3d *normal, RwReal *distance) {
    /* These are the variables of the debug build. It has none for the squared distances of the
     * vertices; that vN holds them, before it holds the closest points, is inferred. The registers
     * of the edge tests (USA (GUPE8P) 0x8047BC80 to 0x8047BD74) are those of a vector and a factor
     * that were used before. */
    RwV3d vc0; /* each vertex from the sphere's center */
    RwV3d vc1;
    RwV3d vc2;
    RwV3d vAtoB;
    RwV3d vN;
    RwReal nDotN;
    RwReal distToPlane;
    RwReal sphereRadiusSquared;
    RwV3d vTmp;
    RwV3d vTmp2;
    RwReal length2;
    RwReal factor;

    RwV3dSub(&vc0, v0, &sphere->center);
    RwV3dSub(&vc1, v1, &sphere->center);
    RwV3dSub(&vc2, v2, &sphere->center);

    SPHEREAXISREJECT(vc0.x, vc1.x, vc2.x, sphere->radius);
    SPHEREAXISREJECT(vc0.y, vc1.y, vc2.y, sphere->radius);
    SPHEREAXISREJECT(vc0.z, vc1.z, vc2.z, sphere->radius);

    RwV3dSub(&vTmp, v1, v0);
    RwV3dSub(&vTmp2, v2, v0);
    RwV3dCrossProduct(normal, &vTmp, &vTmp2);
    length2 = RwV3dDotProduct(normal, normal);
    if (length2 <= 0.0f) {
        /* a degenerate triangle */
        return FALSE;
    }
    factor = _rwInvSqrt(length2);
    RwV3dScale(normal, normal, factor);

    distToPlane = RwV3dDotProduct(&vc0, normal);
    if (distToPlane < -sphere->radius || distToPlane > sphere->radius) {
        return FALSE;
    }
    *distance = -distToPlane;

    /* a vertex inside the sphere; x, y and z are the squared distances of the three vertices */
    sphereRadiusSquared = sphere->radius * sphere->radius;
    vN.x = RwV3dDotProduct(&vc0, &vc0);
    if (vN.x <= sphereRadiusSquared) {
        return TRUE;
    }
    vN.y = RwV3dDotProduct(&vc1, &vc1);
    if (vN.y <= sphereRadiusSquared) {
        return TRUE;
    }
    vN.z = RwV3dDotProduct(&vc2, &vc2);
    if (vN.z <= sphereRadiusSquared) {
        return TRUE;
    }

    /* the triangle lies beyond its vertex closest to the center */
    if (vN.x < vN.y) {
        if (vN.z < vN.x) {
            if (RwV3dDotProduct(&vc2, &vc0) > vN.z && RwV3dDotProduct(&vc2, &vc1) > vN.z) {
                return FALSE;
            }
        } else if (RwV3dDotProduct(&vc0, &vc1) > vN.x && RwV3dDotProduct(&vc0, &vc2) > vN.x) {
            return FALSE;
        }
    } else if (vN.z < vN.y) {
        if (RwV3dDotProduct(&vc2, &vc0) > vN.z && RwV3dDotProduct(&vc2, &vc1) > vN.z) {
            return FALSE;
        }
    } else if (RwV3dDotProduct(&vc1, &vc0) > vN.y && RwV3dDotProduct(&vc1, &vc2) > vN.y) {
        return FALSE;
    }

    /* the point of an edge's line closest to the center lies outside the sphere, and the third
     * vertex lies beyond that point, seen from the center */
    RwV3dSub(&vAtoB, &vc1, &vc0);
    factor = RwV3dDotProduct(&vAtoB, &vc0) / RwV3dDotProduct(&vAtoB, &vAtoB);
    RwV3dScale(&vN, &vAtoB, factor);
    RwV3dSub(&vN, &vc0, &vN);
    nDotN = RwV3dDotProduct(&vN, &vN);
    if (nDotN > sphereRadiusSquared && nDotN < RwV3dDotProduct(&vN, &vc2)) {
        return FALSE;
    }

    RwV3dSub(&vAtoB, &vc2, &vc1);
    factor = RwV3dDotProduct(&vAtoB, &vc1) / RwV3dDotProduct(&vAtoB, &vAtoB);
    RwV3dScale(&vN, &vAtoB, factor);
    RwV3dSub(&vN, &vc1, &vN);
    nDotN = RwV3dDotProduct(&vN, &vN);
    if (nDotN > sphereRadiusSquared && nDotN < RwV3dDotProduct(&vN, &vc0)) {
        return FALSE;
    }

    RwV3dSub(&vAtoB, &vc0, &vc2);
    factor = RwV3dDotProduct(&vAtoB, &vc2) / RwV3dDotProduct(&vAtoB, &vAtoB);
    RwV3dScale(&vN, &vAtoB, factor);
    RwV3dSub(&vN, &vc2, &vN);
    nDotN = RwV3dDotProduct(&vN, &vN);
    if (nDotN > sphereRadiusSquared && nDotN < RwV3dDotProduct(&vN, &vc1)) {
        return FALSE;
    }
    return TRUE;
}

/* The outcode bits of a point outside a box: beyond its sup or below its inf on an axis */
#define BBOXOUTX_SUP 0x1
#define BBOXOUTX_INF 0x2
#define BBOXOUTY_SUP 0x4
#define BBOXOUTY_INF 0x8
#define BBOXOUTZ_SUP 0x10
#define BBOXOUTZ_INF 0x20

/* The outcode of a point: a bit for each face of the box that it lies beyond */
#define BBOXOUTCODE(point, box)                                                                    \
    ((((point)->x > (box)->sup.x)   ? BBOXOUTX_SUP                                                 \
      : ((point)->x < (box)->inf.x) ? BBOXOUTX_INF                                                 \
                                    : 0) |                                                         \
     (((point)->y > (box)->sup.y)   ? BBOXOUTY_SUP                                                 \
      : ((point)->y < (box)->inf.y) ? BBOXOUTY_INF                                                 \
                                    : 0) |                                                         \
     (((point)->z > (box)->sup.z)   ? BBOXOUTZ_SUP                                                 \
      : ((point)->z < (box)->inf.z) ? BBOXOUTZ_INF                                                 \
                                    : 0))

/* Accepts the triangle when an edge crossing a face of the box crosses it inside the box's other
 * two axes; offset is the edge start's offset from the face, along the edge's delta on that axis */
#define BBOXFACECROSSING(offset, delta, delta1, sup1, inf1, delta2, sup2, inf2)                    \
    do {                                                                                           \
        RwReal tmp = (offset) * (delta1);                                                          \
                                                                                                   \
        if ((delta) < 0.0f) {                                                                      \
            if (tmp < (sup1) * (delta) && tmp > (inf1) * (delta)) {                                \
                tmp = (offset) * (delta2);                                                         \
                if (tmp < (sup2) * (delta) && tmp > (inf2) * (delta)) {                            \
                    return TRUE;                                                                   \
                }                                                                                  \
            }                                                                                      \
        } else if (tmp > (sup1) * (delta) && tmp < (inf1) * (delta)) {                             \
            tmp = (offset) * (delta2);                                                             \
            if (tmp > (sup2) * (delta) && tmp < (inf2) * (delta)) {                                \
                return TRUE;                                                                       \
            }                                                                                      \
        }                                                                                          \
    } while (0)

/* Accepts the triangle when the edge from start to end, whose outcodes share no bit, crosses a
 * face of the box inside it */
#define BBOXEDGECROSSING(start, end, startCode, endCode)                                           \
    do {                                                                                           \
        if (!((startCode) & (endCode))) {                                                          \
            RwV3d del;                                                                             \
            RwV3d hi;                                                                              \
            RwV3d lo;                                                                              \
                                                                                                   \
            RwV3dSub(&del, end, start);                                                            \
            RwV3dSub(&lo, start, &bbox->inf);                                                      \
            RwV3dSub(&hi, start, &bbox->sup);                                                      \
            if (((startCode) ^ (endCode)) & BBOXOUTX_SUP) {                                        \
                BBOXFACECROSSING(hi.x, del.x, del.y, hi.y, lo.y, del.z, hi.z, lo.z);               \
            }                                                                                      \
            if (((startCode) ^ (endCode)) & BBOXOUTX_INF) {                                        \
                BBOXFACECROSSING(lo.x, del.x, del.y, hi.y, lo.y, del.z, hi.z, lo.z);               \
            }                                                                                      \
            if (((startCode) ^ (endCode)) & BBOXOUTY_SUP) {                                        \
                BBOXFACECROSSING(hi.y, del.y, del.z, hi.z, lo.z, del.x, hi.x, lo.x);               \
            }                                                                                      \
            if (((startCode) ^ (endCode)) & BBOXOUTY_INF) {                                        \
                BBOXFACECROSSING(lo.y, del.y, del.z, hi.z, lo.z, del.x, hi.x, lo.x);               \
            }                                                                                      \
            if (((startCode) ^ (endCode)) & BBOXOUTZ_SUP) {                                        \
                BBOXFACECROSSING(hi.z, del.z, del.x, hi.x, lo.x, del.y, hi.y, lo.y);               \
            }                                                                                      \
            if (((startCode) ^ (endCode)) & BBOXOUTZ_INF) {                                        \
                BBOXFACECROSSING(lo.z, del.z, del.x, hi.x, lo.x, del.y, hi.y, lo.y);               \
            }                                                                                      \
        }                                                                                          \
    } while (0)

RwBool RtIntersectionBBoxTriangle(const RwBBox *bbox, const RwV3d *v0, const RwV3d *v1,
                                  const RwV3d *v2) {
    RwInt32 v0Test;
    RwInt32 v1Test;
    RwInt32 v2Test;
    RwV3d v01;
    RwV3d v02;
    RwV3d norm;
    RwV3d diag;
    RwV3d tVec;
    RwReal det;
    RwReal dist;

    /* a vertex inside the box */
    v0Test = BBOXOUTCODE(v0, bbox);
    if (v0Test == 0) {
        return TRUE;
    }
    v1Test = BBOXOUTCODE(v1, bbox);
    if (v1Test == 0) {
        return TRUE;
    }
    v2Test = BBOXOUTCODE(v2, bbox);
    if (v2Test == 0) {
        return TRUE;
    }

    /* all the vertices beyond the same face */
    if (v0Test & v1Test & v2Test) {
        return FALSE;
    }

    /* an edge crossing a face inside the box */
    BBOXEDGECROSSING(v0, v1, v0Test, v1Test);
    BBOXEDGECROSSING(v0, v2, v0Test, v2Test);
    BBOXEDGECROSSING(v1, v2, v1Test, v2Test);

    /* the box's diagonal facing the triangle's plane crossing the triangle */
    RwV3dSub(&v01, v1, v0);
    RwV3dSub(&v02, v2, v0);
    RwV3dCrossProduct(&norm, &v01, &v02);
    diag.x = bbox->sup.x - bbox->inf.x;
    tVec.x = bbox->inf.x - v0->x;
    if ((REALBITS(norm.x) ^ REALBITS(norm.y)) < 0) {
        diag.y = bbox->inf.y - bbox->sup.y;
        tVec.y = bbox->sup.y - v0->y;
    } else {
        diag.y = bbox->sup.y - bbox->inf.y;
        tVec.y = bbox->inf.y - v0->y;
    }
    if ((REALBITS(norm.x) ^ REALBITS(norm.z)) < 0) {
        diag.z = bbox->inf.z - bbox->sup.z;
        tVec.z = bbox->sup.z - v0->z;
    } else {
        diag.z = bbox->sup.z - bbox->inf.z;
        tVec.z = bbox->inf.z - v0->z;
    }
    det = -RwV3dDotProduct(&diag, &norm);
    dist = RwV3dDotProduct(&tVec, &norm);
    if (det < 0.0f) {
        if (0.0f > dist && dist > det) {
            RwReal u;
            RwReal v;
            RwV3d wVec;

            RwV3dCrossProduct(&wVec, &tVec, &diag);
            u = RwV3dDotProduct(&v02, &wVec);
            if (0.0f > u && u > det) {
                v = -RwV3dDotProduct(&v01, &wVec);
                if (0.0f > v && u + v > det) {
                    return TRUE;
                }
            }
        }
    } else if (0.0f < dist && dist < det) {
        RwReal u;
        RwReal v;
        RwV3d wVec;

        RwV3dCrossProduct(&wVec, &tVec, &diag);
        u = RwV3dDotProduct(&v02, &wVec);
        if (0.0f < u && u < det) {
            v = -RwV3dDotProduct(&v01, &wVec);
            if (0.0f < v && u + v < det) {
                return TRUE;
            }
        }
    }
    return FALSE;
}
