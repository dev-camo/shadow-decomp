/* The tests of a resting sphere against a triangle and of a moving point against a segment
 * (behaviour from the bodies; the original file name is unknown). Addresses in comments are USA
 * (GUPE8P) ones. */
#include "Game/RangeCapsule.h"
#include "Game/RangeTriangle.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionManager.h"
#include "Game/SphereTriangle.h"
#include "rw/rwmath.h"
#include <algorithm>
#include <cmath>

using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionPlaneList;
using SonicteamUSA::System::Collision::CollisionResultIterator;

/* Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first), so these are used before they are defined. */
bool IsSamePlane(const Vector3 *point, const Vector3 *normal, const Vector3 *planePoint,
                 const Vector3 *planeNormal);
float FindNearestPointOnSegment(const RwV3d *point, const RwV3d *end, RwV3d *nearest);
float SegmentDistanceSq(const RwV3d *point, const RwV3d *end);

/* The version for RenderWare's vectors, written with its macros; the version for the game's
 * vectors, below, does the same. */
bool IntersectSegments(const RwV3d *point, const RwV3d *motion, const RwV3d *axis, RwV3d *result) {
    RwV3d end;
    RwV3d cross;
    RwV3d normal;
    RwV3d toAxis;
    /* Matching workaround: tolerance is declared before the three scales and assigned after them.
     * Declared where it gets its value, or as one variable for each of the two tests, it exchanges
     * f26 and f27 with axis->x (7 of 385 words differ, the first at USA 0x80026040). Revisit if a
     * plain form gives these registers. */
    float tolerance;
    RwV3dAdd(&end, point, motion);
    float pointScale =
        std::max(std::max(RwRealAbs(point->x), RwRealAbs(point->y)), RwRealAbs(point->z));
    float motionScale =
        std::max(std::max(RwRealAbs(motion->x), RwRealAbs(motion->y)), RwRealAbs(motion->z));
    float axisScale =
        std::max(std::max(RwRealAbs(axis->x), RwRealAbs(axis->y)), RwRealAbs(axis->z));

    RwV3dCrossProduct(&cross, axis, motion);
    tolerance = 0.0001f * (axisScale * motionScale);
    if (RwRealAbs(cross.x) <= tolerance && RwRealAbs(cross.y) <= tolerance &&
        RwRealAbs(cross.z) <= tolerance) {
        /* The motion runs along the axis (see the other version). */
        RwV3dCrossProduct(&cross, axis, point);
        tolerance = 0.0001f * (axisScale * pointScale);
        if (RwRealAbs(cross.x) <= tolerance && RwRealAbs(cross.y) <= tolerance &&
            RwRealAbs(cross.z) <= tolerance) {
            float startAlong = RwV3dDotProduct(axis, point);
            float endAlong = RwV3dDotProduct(axis, &end);
            float axisLengthSq = RwV3dDotProduct(axis, axis);
            if ((startAlong < 0.0f && endAlong < 0.0f) ||
                (axisLengthSq < startAlong && axisLengthSq < endAlong)) {
                return false;
            }
            if (0.0f <= startAlong && startAlong <= axisLengthSq) {
                if (result != 0) {
                    *result = *point;
                }
                return true;
            }
            if (0.0f <= endAlong && endAlong <= axisLengthSq) {
                if (startAlong < 0.0f) {
                    if (result != 0) {
                        result->x = 0.0f;
                        result->y = 0.0f;
                        result->z = 0.0f;
                    }
                    return true;
                }
                if (result != 0) {
                    *result = *axis;
                }
                return true;
            }
            if (startAlong < 0.0f) {
                if (result != 0) {
                    result->x = result->y = result->z = 0.0f;
                }
            } else if (result != 0) {
                *result = *axis;
            }
            return true;
        }
    }

    RwV3dCrossProduct(&normal, axis, &cross);
    float side = RwV3dDotProduct(point, &normal);
    if (side * RwV3dDotProduct(&end, &normal) > 0.0f) {
        return false;
    }
    RwV3dCrossProduct(&normal, motion, &cross);
    RwV3dSub(&toAxis, axis, point);
    side = -RwV3dDotProduct(point, &normal);
    float after = RwV3dDotProduct(&toAxis, &normal);
    if (side * after > 0.0f) {
        return false;
    }
    if (result != 0) {
        RwV3dScale(result, axis, RwRealAbs(side / (side - after)));
    }
    return true;
}

bool IntersectSegments(const Vector3 *point, const Vector3 *motion, const Vector3 *axis,
                       Vector3 *result) {
    Vector3 end = *point + *motion;
    /* Matching workaround: motionScale is declared before pointScale and assigned after it. When
     * the two are declared with their values in this order, they exchange f30 and f31 (8 of 283
     * words differ, the first at USA (GUPE8P) 0x80025A68); with motionScale first, 8 words differ
     * as well. The version for RwV3d, above, declares them with their values. Revisit if a plain
     * form gives these registers. */
    float motionScale;
    float pointScale;
    pointScale = std::max(std::max(std::fabs(point->x), std::fabs(point->y)), std::fabs(point->z));
    motionScale =
        std::max(std::max(std::fabs(motion->x), std::fabs(motion->y)), std::fabs(motion->z));
    float axisScale =
        std::max(std::max(std::fabs(axis->x), std::fabs(axis->y)), std::fabs(axis->z));
    Vector3 cross = axis->Cross(*motion);

    float tolerance = 0.0001f * (axisScale * motionScale);
    if (std::fabs(cross.x) <= tolerance && std::fabs(cross.y) <= tolerance &&
        std::fabs(cross.z) <= tolerance) {
        /* The motion runs along the axis: it meets the segment only when the point lies on the
         * axis line, and then the segment's part it reaches decides the result. */
        cross = axis->Cross(*point);
        tolerance = 0.0001f * (axisScale * pointScale);
        if (std::fabs(cross.x) <= tolerance && std::fabs(cross.y) <= tolerance &&
            std::fabs(cross.z) <= tolerance) {
            float startAlong = axis->Dot(*point);
            float endAlong = axis->Dot(end);
            float axisLengthSq = axis->LengthSquared();
            if ((startAlong < 0.0f && endAlong < 0.0f) ||
                (axisLengthSq < startAlong && axisLengthSq < endAlong)) {
                return false;
            }
            if (0.0f <= startAlong && startAlong <= axisLengthSq) {
                if (result != 0) {
                    *result = *point;
                }
                return true;
            }
            if (0.0f <= endAlong && endAlong <= axisLengthSq) {
                if (startAlong < 0.0f) {
                    if (result != 0) {
                        *result = g_zeroVector;
                    }
                    return true;
                }
                if (result != 0) {
                    *result = *axis;
                }
                return true;
            }
            if (startAlong < 0.0f) {
                if (result != 0) {
                    *result = g_zeroVector;
                }
            } else if (result != 0) {
                *result = *axis;
            }
            return true;
        }
    }

    Vector3 normal = axis->Cross(cross);
    float side = point->Dot(normal);
    if (side * end.Dot(normal) > 0.0f) {
        return false;
    }
    normal = motion->Cross(cross);
    Vector3 toAxis = *axis - *point;
    side = -point->Dot(normal);
    float after = toAxis.Dot(normal);
    if (side * after > 0.0f) {
        return false;
    }
    if (result != 0) {
        *result = *axis * std::fabs(side / (side - after));
    }
    return true;
}

/* Tests the sphere, resting with the motion it started with, against the triangle with corners
 * corners[0..2] (behaviour from its body; see the declaration). It returns false when planes or
 * previous leave the triangle out, when motion does not point towards its front, when the centre
 * lies behind it (unless bothSides is set), or when the sphere does not reach it. Otherwise it
 * stores, each when not null, the nearest point of the triangle in contactPoint, that point's
 * distance from the centre in distance, and in kind and index where it lies: on the face (index 0),
 * on an edge (0 from corner 0 to 1, 1 from 0 to 2, 2 from 1 to 2) or at the corner index. */
bool TestSphereTriangle(const RwSphere *sphere, RwV3d **corners, RwV3d *contactPoint,
                        float *distance, CollisionHitKind *kind, int *index,
                        CollisionPlaneList *planes,
                        SonicteamUSA::System::Collision::CollisionResultList *previous,
                        float radius, RwV3d *motion, bool useObjectHits, bool bothSides) {
    RwV3d rel;
    RwV3d edge1;
    RwV3d edge2;
    RwV3d normal;
    RwV3d nearest;
    RwV3d inPlane;
    RwV3d onEdge;

    RwV3dSub(&edge1, corners[1], corners[0]);
    RwV3dSub(&edge2, corners[2], corners[0]);
    RwV3dSub(&rel, &sphere->center, corners[0]);
    RwV3dCrossProduct(&normal, &edge1, &edge2);

    if (planes != 0) {
        for (CollisionPlaneList::iterator it = planes->begin(); it != planes->end(); it++) {
            if (!bothSides) {
                if (PlaneDistance(corners[0], it->point, it->normal) < 0.0001f &&
                    PlaneDistance(corners[1], it->point, it->normal) < 0.0001f &&
                    PlaneDistance(corners[2], it->point, it->normal) < 0.0001f) {
                    return false;
                }
            } else if (IsSamePlane(reinterpret_cast<const Vector3 *>(corners[0]),
                                   reinterpret_cast<const Vector3 *>(&normal), &it->point,
                                   &it->normal)) {
                return false;
            }
        }
    } else if (previous != 0) {
        CollisionResultIterator it;
        for (it = previous->Begin(); it != previous->End(); it++) {
            SonicteamUSA::System::Collision::CollisionResult *result = *it;
            SonicteamUSA::System::Range::RangeBase *range = result->m_range;
            if (range->m_type == RANGE_TRIANGLE) {
                if (!bothSides) {
                    CollisionDetail *detail = result->m_detail;
                    if (detail != 0) {
                        const Vector3 *point = &detail->GetPoint();
                        SonicteamUSA::System::Range::RangeTriangle *triangle =
                            static_cast<SonicteamUSA::System::Range::RangeTriangle *>(range);
                        if (PlaneDistance(corners[0], *point, *triangle->GetNormal()) < 0.0001f &&
                            PlaneDistance(corners[1], *point, *triangle->GetNormal()) < 0.0001f &&
                            PlaneDistance(corners[2], *point, *triangle->GetNormal()) < 0.0001f) {
                            return false;
                        }
                    }
                } else {
                    CollisionDetail *detail = result->m_detail;
                    if (detail != 0) {
                        const Vector3 *point = &detail->GetPoint();
                        if (IsSamePlane(reinterpret_cast<const Vector3 *>(corners[0]),
                                        reinterpret_cast<const Vector3 *>(&normal), point,
                                        &detail->GetNormal())) {
                            return false;
                        }
                    }
                }
            } else if (!bothSides) {
                if (useObjectHits) {
                    CollisionDetail *detail = result->m_detail;
                    if (detail != 0) {
                        const Vector3 *point = &detail->GetPoint();
                        const Vector3 *hitNormal = &detail->GetNormal();
                        if (PlaneDistance(corners[0], *point, *hitNormal) < 0.0001f &&
                            PlaneDistance(corners[1], *point, *hitNormal) < 0.0001f &&
                            PlaneDistance(corners[2], *point, *hitNormal) < 0.0001f) {
                            return false;
                        }
                    }
                }
            } else {
                CollisionDetail *detail = result->m_detail;
                if (detail != 0) {
                    const Vector3 *point = &detail->GetPoint();
                    const Vector3 *hitNormal = &detail->GetNormal();
                    if (IsSamePlane(reinterpret_cast<const Vector3 *>(corners[0]),
                                    reinterpret_cast<const Vector3 *>(&normal), point, hitNormal)) {
                        return false;
                    }
                }
            }
        }
    }

    if (motion != 0 && RwV3dDotProduct(motion, &normal) >= -0.0001f) {
        return false;
    }
    float centerAlong = RwV3dDotProduct(&rel, &normal);
    if (!bothSides && centerAlong < 0.0f) {
        return false;
    }

    /* The centre's offset from the plane and its projection onto it. */
    RwV3d proj;
    float projSq;
    float normalSq = RwV3dDotProduct(&normal, &normal);
    if (normalSq > 0.001f) {
        float s = centerAlong / normalSq;
        RwV3dScale(&proj, &normal, s);
        projSq = RwV3dDotProduct(&proj, &proj);
        RwV3dSub(&inPlane, &rel, &proj);
    } else {
        proj.x = proj.y = proj.z = 0.0f;
        projSq = 0.0f;
        inPlane = rel;
    }
    if (0.001f + radius * radius < projSq) {
        return false;
    }
    float radiusSq = radius * radius;

    /* Which part of the triangle is nearest: the face, the edge between two of the corners or one
     * corner (names inferred). */
    enum TriangleRegion {
        REGION_FACE = 1,
        REGION_EDGE_01 = 2,
        REGION_EDGE_02 = 4,
        REGION_EDGE_12 = 8,
        REGION_CORNER_0 = 0x10,
        REGION_CORNER_1 = 0x20,
        REGION_CORNER_2 = 0x40
    };
    float u;
    float v;
    GetBarycentricCoords(reinterpret_cast<const Vector3 *>(&edge1),
                         reinterpret_cast<const Vector3 *>(&edge2),
                         reinterpret_cast<const Vector3 *>(&inPlane),
                         reinterpret_cast<const Vector3 *>(&normal), &u, &v);
    TriangleRegion region;
    if (u < 0.0f) {
        if (v < 0.0f) {
            if (RwV3dDotProduct(&edge1, &edge2) < 0.0f) {
                if (RwV3dDotProduct(&edge1, &rel) > 0.0f) {
                    region = REGION_EDGE_01;
                } else if (RwV3dDotProduct(&edge2, &rel) > 0.0f) {
                    region = REGION_EDGE_02;
                } else {
                    region = REGION_CORNER_0;
                }
            } else {
                region = REGION_CORNER_0;
            }
        } else if (u + v > 1.0f) {
            RwV3d side;
            RwV3dSub(&side, &edge1, &edge2);
            if (RwV3dDotProduct(&edge2, &side) > 0.0f) {
                RwV3d to;
                RwV3dSub(&to, &rel, &edge2);
                if (RwV3dDotProduct(&edge2, &to) < 0.0f) {
                    region = REGION_EDGE_02;
                } else if (RwV3dDotProduct(&side, &to) > 0.0f) {
                    region = REGION_EDGE_12;
                } else {
                    region = REGION_CORNER_2;
                }
            } else {
                region = REGION_CORNER_2;
            }
        } else {
            region = REGION_EDGE_02;
        }
    } else if (v < 0.0f) {
        if (u + v > 1.0f) {
            RwV3d side;
            RwV3dSub(&side, &edge2, &edge1);
            if (RwV3dDotProduct(&edge1, &side) > 0.0f) {
                RwV3d to;
                RwV3dSub(&to, &rel, &edge1);
                if (RwV3dDotProduct(&edge1, &to) < 0.0f) {
                    region = REGION_EDGE_01;
                } else if (RwV3dDotProduct(&side, &to) > 0.0f) {
                    region = REGION_EDGE_12;
                } else {
                    region = REGION_CORNER_1;
                }
            } else {
                region = REGION_CORNER_1;
            }
        } else {
            region = REGION_EDGE_01;
        }
    } else if (u + v > 1.0f) {
        region = REGION_EDGE_12;
    } else {
        region = REGION_FACE;
    }

    switch (region) {
    case REGION_FACE:
        RwV3dSub(&nearest, &sphere->center, &proj);
        if (kind != 0) {
            *kind = COLLISION_HIT_FACE;
            if (index != 0) {
                *index = 0;
            }
        }
        break;
    case REGION_CORNER_0:
        if (0.001f + radiusSq < RwV3dDotProduct(&rel, &rel)) {
            return false;
        }
        RwV3dSub(&nearest, &sphere->center, &rel);
        if (kind != 0) {
            *kind = COLLISION_HIT_CORNER;
            if (index != 0) {
                *index = 0;
            }
        }
        break;
    case REGION_CORNER_1:
        RwV3dSub(&rel, &rel, &edge1);
        if (0.001f + radiusSq < RwV3dDotProduct(&rel, &rel)) {
            return false;
        }
        RwV3dSub(&nearest, &sphere->center, &rel);
        if (kind != 0) {
            *kind = COLLISION_HIT_CORNER;
            if (index != 0) {
                *index = 1;
            }
        }
        break;
    case REGION_CORNER_2:
        RwV3dSub(&rel, &rel, &edge2);
        if (0.001f + radiusSq < RwV3dDotProduct(&rel, &rel)) {
            return false;
        }
        RwV3dSub(&nearest, &sphere->center, &rel);
        if (kind != 0) {
            *kind = COLLISION_HIT_CORNER;
            if (index != 0) {
                *index = 2;
            }
        }
        break;
    case REGION_EDGE_01: {
        if (0.001f + radiusSq < SegmentDistanceSq(&rel, &edge1)) {
            return false;
        }
        RwV3d onPlane;
        RwV3dSub(&onPlane, &rel, &proj);
        FindNearestPointOnSegment(&onPlane, &edge1, &onEdge);
        RwV3dSub(&nearest, &onEdge, &rel);
        RwV3dAdd(&nearest, &nearest, &sphere->center);
        if (kind != 0) {
            *kind = COLLISION_HIT_EDGE;
            if (index != 0) {
                *index = 0;
            }
        }
        break;
    }
    case REGION_EDGE_02: {
        if (0.001f + radiusSq < SegmentDistanceSq(&rel, &edge2)) {
            return false;
        }
        RwV3d onPlane;
        RwV3dSub(&onPlane, &rel, &proj);
        FindNearestPointOnSegment(&onPlane, &edge2, &onEdge);
        RwV3dSub(&nearest, &onEdge, &rel);
        RwV3dAdd(&nearest, &nearest, &sphere->center);
        if (kind != 0) {
            *kind = COLLISION_HIT_EDGE;
            if (index != 0) {
                *index = 1;
            }
        }
        break;
    }
    case REGION_EDGE_12: {
        RwV3dSub(&edge2, &edge2, &edge1);
        RwV3dSub(&rel, &rel, &edge1);
        if (0.001f + radiusSq < SegmentDistanceSq(&rel, &edge2)) {
            return false;
        }
        RwV3d onPlane;
        RwV3dSub(&onPlane, &rel, &proj);
        FindNearestPointOnSegment(&onPlane, &edge2, &onEdge);
        RwV3dSub(&nearest, &onEdge, &rel);
        RwV3dAdd(&nearest, &nearest, &sphere->center);
        if (kind != 0) {
            *kind = COLLISION_HIT_EDGE;
            if (index != 0) {
                *index = 2;
            }
        }
        break;
    }
    }

    if (contactPoint != 0) {
        *contactPoint = nearest;
    }
    if (distance != 0) {
        *distance = Distance(&sphere->center, &nearest);
    }
    return true;
}

void GetBarycentricCoords(const RwV3d *edge1, const RwV3d *edge2, const RwV3d *point,
                          const RwV3d *normal, float *u, float *v) {
    GetBarycentricCoords(
        reinterpret_cast<const Vector3 *>(edge1), reinterpret_cast<const Vector3 *>(edge2),
        reinterpret_cast<const Vector3 *>(point), reinterpret_cast<const Vector3 *>(normal), u, v);
}

/* Returns the squared distance from point to the segment from the origin to end (name inferred).
 * The PS2 release (SLUS-21261) has it as a function of its own at 0x2BE700, between
 * FindNearestPointOnSegment and GetBarycentricCoords, and the North American Xbox release at
 * 0x33F40; both call it three times in TestSphereTriangle. This compiler expands it there, in its
 * only caller, and the linker drops the copy. */
float SegmentDistanceSq(const RwV3d *point, const RwV3d *end) {
    float along = RwV3dDotProduct(point, end);
    if (along > 0.0f) {
        float lengthSq = RwV3dDotProduct(end, end);
        if (lengthSq < 0.001f) {
            return RwV3dDotProduct(point, point);
        }
        if (along >= lengthSq) {
            RwV3d fromEnd;
            RwV3dSub(&fromEnd, point, end);
            return RwV3dDotProduct(&fromEnd, &fromEnd);
        }
        float t = along / lengthSq;
        RwV3d fromSegment;
        fromSegment.x = point->x - t * end->x;
        fromSegment.y = point->y - t * end->y;
        fromSegment.z = point->z - t * end->z;
        return RwV3dDotProduct(&fromSegment, &fromSegment);
    }
    return RwV3dDotProduct(point, point);
}

/* Stores the point of the segment from the origin to end that is nearest to point in nearest, when
 * that is not null, and returns the squared distance to it (name inferred). */
float FindNearestPointOnSegment(const RwV3d *point, const RwV3d *end, RwV3d *nearest) {
    float along = point->x * end->x + point->y * end->y + point->z * end->z;

    if (along > 0.0f) {
        float lengthSq = end->x * end->x + end->y * end->y + end->z * end->z;
        if (lengthSq < 0.001f) {
            if (nearest != 0) {
                nearest->x = nearest->y = nearest->z = 0.0f;
            }
            return point->x * point->x + point->y * point->y + point->z * point->z;
        }
        if (along >= lengthSq) {
            float dx = point->x - end->x;
            float dy = point->y - end->y;
            float dz = point->z - end->z;
            if (nearest != 0) {
                *nearest = *end;
            }
            return dx * dx + dy * dy + dz * dz;
        }
        float t = along / lengthSq;
        float x = t * end->x;
        float y = t * end->y;
        float z = t * end->z;
        if (nearest != 0) {
            nearest->x = x;
            nearest->y = y;
            nearest->z = z;
        }
        float dx = point->x - x;
        float dy = point->y - y;
        float dz = point->z - z;
        return dx * dx + dy * dy + dz * dz;
    }
    if (nearest != 0) {
        nearest->x = nearest->y = nearest->z = 0.0f;
    }
    return point->x * point->x + point->y * point->y + point->z * point->z;
}

/* Whether a surface, given by a point of it and its normal of any length, lies in the plane through
 * planePoint with the unit normal planeNormal (name inferred): the normals are nearly parallel (the
 * square of their dot product is above 0.9999 of the square of normal's length) and point lies in
 * the plane, up to 0.0001 of the largest coordinate of its difference from planePoint. */
bool IsSamePlane(const Vector3 *point, const Vector3 *normal, const Vector3 *planePoint,
                 const Vector3 *planeNormal) {
    float lengthSq = normal->x * normal->x + normal->y * normal->y + normal->z * normal->z;
    float along =
        normal->x * planeNormal->x + normal->y * planeNormal->y + normal->z * planeNormal->z;

    if (along * along > 0.9999f * lengthSq) {
        Vector3 offset(point->x - planePoint->x, point->y - planePoint->y,
                       point->z - planePoint->z);
        float tolerance = 0.0001f * std::max(std::max(std::fabs(offset.x), std::fabs(offset.y)),
                                             std::fabs(offset.z));
        return std::fabs(Dot(*planeNormal, offset)) < tolerance;
    }
    return false;
}
