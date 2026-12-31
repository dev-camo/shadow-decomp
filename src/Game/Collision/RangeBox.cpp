/* SonicteamUSA::System::Range::RangeBox (USA (GUPE8P) 0x80029378 to 0x8002DC88), followed in the
 * link by RangeCapsule's file. Besides the class's own functions it defines RangeBoxShape's
 * constructor and keeps the out-of-line copies of inline functions that the other range files call
 * too (CollisionHitInfo's accessors, the world matrix and half-size accessors and the angle
 * helper).
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/Collision/RangeBox.h"

#include "Game/Collision/CharaColliBase.h"
#include "Game/Collision/RangeCapsule.h"
#include "Game/Collision/RangeDesc.h"
#include "Game/Collision/RangeSphere.h"
#include "Game/Math/ToRwV3d.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Collision::CollisionHitInfo;

namespace SonicteamUSA {
namespace System {
namespace Range {

RangeBoxShape::RangeBoxShape(const Vector3 &center, const Vector3 &halfSize, const Angle3 &rotation,
                             RotateOrder order)
    : m_center(ToRwV3d(center)), m_halfSize(ToRwV3d(halfSize)), m_rotation(rotation),
      m_order(order) {}

namespace {

/* The axes (names inferred). They are plain integers: the PS2 release (SLUS-21261), whose
 * enumerations take a byte, does not narrow the result of SmallestAxis (0x293A8C and 0x293BC8). */
const int AXIS_X = 0;
const int AXIS_Y = 1;
const int AXIS_Z = 2;

/* The axis of the smallest of three values (names inferred). Matching workaround: TestLocalSphere
 * chooses an axis twice (USA (GUPE8P) 0x8002A88C and 0x8002A9B8) by setting a register to 2, 0 or 1
 * and then switching on it; only this inline helper gives that code, while the same choice written
 * into a local variable in place schedules the comparisons differently. The pattern appears nowhere
 * else in the range code, so the helper stays in this file. */
inline int SmallestAxis(float x, float y, float z) {
    if (x < y) {
        return (z < x) ? AXIS_Z : AXIS_X;
    }
    return (z < y) ? AXIS_Z : AXIS_Y;
}

/* The tests of the first DetectIntersectionByMyMethods, by the type of the other range. */
bool (*s_tests[])(RangeBase *range, RangeBase *other) = {RangeBox::TestRangeSphere,
                                                         RangeBox::TestRangeBox};

} // namespace

RangeBox::RangeBox(const RangeDesc &desc, const Vector3 *position, const Angle3 *rotation,
                   RotateOrder order, boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : RangeBase(RANGE_BOX, *position, desc.flags, desc.id, owner),
      m_box(*static_cast<const RangeBoxShape *>(desc.shape.data)) {
    UpdateTransformFlags();
    SetTransform(position, rotation, order);
    UpdateBoundingRadius();
}

RangeBox::~RangeBox() {}

bool RangeBox::DetectIntersectionByMyMethods(RangeBase *other) {
    return s_tests[other->m_type](this, other);
}

bool RangeBox::DetectIntersectionByMyMethods(RangeBase *other, CollisionHitInfo *info,
                                             CollisionHitInfo *otherInfo) {
    switch (other->m_type) {
    case RANGE_SPHERE: {
        bool hit = false;
        if (otherInfo) {
            float radius;
            other->GetSize(&radius, NULL, NULL);
            hit = TestSphere(Sphere(&other->m_position, radius), otherInfo);
        }
        return hit;
    }
    }
    return false;
}

bool RangeBox::TestLine(const Line *segment, CollisionHitInfo *info) {
    float reach = 0.001f + m_boundingRadius;
    if (DistanceSquaredToSegment(&m_position, segment, NULL) > reach * reach) {
        return false;
    }
    Line local(m_inverseWorld.TransformPoint(segment->start),
               m_inverseWorld.TransformPoint(segment->end));
    bool hit = TestLocalLine(&local, info);
    if (hit && info) {
        info->SetPoint(m_world.TransformPoint(info->GetPoint()));
        info->SetNormal(m_world.TransformDirection(info->GetNormal()));
        info->SetFaceNormal(m_world.TransformDirection(info->GetFaceNormal()));
    }
    return hit;
}

bool RangeBox::TestVerticalLine(const Line *segment, CollisionHitInfo *info) {
    float reach = 0.001f + m_boundingRadius;
    if (!IsNearVerticalLine(&m_position, segment, reach * reach, NULL, NULL)) {
        return false;
    }
    Line local(m_inverseWorld.TransformPoint(segment->start),
               m_inverseWorld.TransformPoint(segment->end));
    bool hit = TestLocalLine(&local, info);
    if (hit && info) {
        info->SetPoint(m_world.TransformPoint(info->GetPoint()));
        info->SetNormal(m_world.TransformDirection(info->GetNormal()));
        info->SetFaceNormal(m_world.TransformDirection(info->GetFaceNormal()));
    }
    return hit;
}

bool RangeBox::TestLocalLine(const Line *segment, CollisionHitInfo *info) {
    int startRegion;
    int endRegion;
    Side startX;
    Side endX;
    Side startY;
    Side endY;
    Side startZ;
    Side endZ;
    ClassifyPoint(&segment->start, &startX, &startY, &startZ, &startRegion);
    ClassifyPoint(&segment->end, &endX, &endY, &endZ, &endRegion);

    /* Both ends beyond the same face: no hit. */
    if ((startX != SIDE_INSIDE && startX == endX) || (startY != SIDE_INSIDE && startY == endY) ||
        (startZ != SIDE_INSIDE && startZ == endZ)) {
        return false;
    }
    if (endRegion == REGION_INSIDE && !info) {
        return true;
    }

    Vector3 direction = segment->end - segment->start;
    if (startRegion == REGION_INSIDE) {
        /* The segment starts inside the box. */
        if (info) {
            info->SetPoint(segment->start);
            info->SetDistance(0.0f);
            info->SetSeparation(info->GetDistance());
            info->SetNormal(-direction.Normalized());
            info->m_kind = COLLISION_HIT_INSIDE;
        }
        return true;
    }

    Vector3 halfSize = GetHalfSize();
    if ((startRegion == REGION_FACE_NEGATIVE_X && endRegion == REGION_FACE_POSITIVE_X) ||
        (startRegion == REGION_FACE_POSITIVE_X && endRegion == REGION_FACE_NEGATIVE_X) ||
        (startRegion == REGION_FACE_NEGATIVE_Y && endRegion == REGION_FACE_POSITIVE_Y) ||
        (startRegion == REGION_FACE_POSITIVE_Y && endRegion == REGION_FACE_NEGATIVE_Y) ||
        (startRegion == REGION_FACE_NEGATIVE_Z && endRegion == REGION_FACE_POSITIVE_Z) ||
        (startRegion == REGION_FACE_POSITIVE_Z && endRegion == REGION_FACE_NEGATIVE_Z)) {
        /* The segment crosses the box from one face to the opposite face. */
        if (info) {
            float t;
#ifndef SHADOW_MATCHING
            /* One of the three branches always sets t, which the compiler cannot see. */
            t = 0.0f;
#endif
            if (startRegion == REGION_FACE_NEGATIVE_X || startRegion == REGION_FACE_POSITIVE_X) {
                t = ((startX == SIDE_NEGATIVE ? -halfSize.x : halfSize.x) - segment->start.x) /
                    direction.x;
                if (startRegion == REGION_FACE_NEGATIVE_X) {
                    info->SetNormal(Vector3(-1.0f, 0.0f, 0.0f));
                }
                if (startRegion == REGION_FACE_POSITIVE_X) {
                    info->SetNormal(Vector3(1.0f, 0.0f, 0.0f));
                }
            } else if (startRegion == REGION_FACE_NEGATIVE_Y ||
                       startRegion == REGION_FACE_POSITIVE_Y) {
                t = ((startY == SIDE_NEGATIVE ? -halfSize.y : halfSize.y) - segment->start.y) /
                    direction.y;
                if (startRegion == REGION_FACE_NEGATIVE_Y) {
                    info->SetNormal(Vector3(0.0f, -1.0f, 0.0f));
                }
                if (startRegion == REGION_FACE_POSITIVE_Y) {
                    info->SetNormal(Vector3(0.0f, 1.0f, 0.0f));
                }
            } else if (startRegion == REGION_FACE_NEGATIVE_Z ||
                       startRegion == REGION_FACE_POSITIVE_Z) {
                t = ((startZ == SIDE_NEGATIVE ? -halfSize.z : halfSize.z) - segment->start.z) /
                    direction.z;
                if (startRegion == REGION_FACE_NEGATIVE_Z) {
                    info->SetNormal(Vector3(0.0f, 0.0f, -1.0f));
                }
                if (startRegion == REGION_FACE_POSITIVE_Z) {
                    info->SetNormal(Vector3(0.0f, 0.0f, 1.0f));
                }
            }
            info->SetPoint(segment->start + direction * t);
            info->SetDistance(t * direction.Length());
            info->SetSeparation(info->GetDistance());
            info->m_kind = COLLISION_HIT_FACE;
        }
        return true;
    }

    /* Otherwise the segment can enter through a face on the start's side: test each such face's
     * plane. These tests store into info without a null test. */
    if (startX == SIDE_NEGATIVE || startX == SIDE_POSITIVE) {
        float t =
            ((startX == SIDE_NEGATIVE ? -halfSize.x : halfSize.x) - segment->start.x) / direction.x;
        Vector3 hit = segment->start + direction * t;
        if (std::fabs(hit.y) < halfSize.y && std::fabs(hit.z) < halfSize.z) {
            info->SetPoint(hit);
            info->SetDistance(t * direction.Length());
            info->SetSeparation(info->GetDistance());
            info->m_kind = COLLISION_HIT_FACE;
            if (startX == SIDE_NEGATIVE) {
                info->SetNormal(Vector3(-1.0f, 0.0f, 0.0f));
            }
            if (startX == SIDE_POSITIVE) {
                info->SetNormal(Vector3(1.0f, 0.0f, 0.0f));
            }
            return true;
        }
    }
    if (startY == SIDE_NEGATIVE || startY == SIDE_POSITIVE) {
        float t =
            ((startY == SIDE_NEGATIVE ? -halfSize.y : halfSize.y) - segment->start.y) / direction.y;
        Vector3 hit = segment->start + direction * t;
        if (std::fabs(hit.x) < halfSize.x && std::fabs(hit.z) < halfSize.z) {
            info->SetPoint(hit);
            info->SetDistance(t * direction.Length());
            info->SetSeparation(info->GetDistance());
            info->m_kind = COLLISION_HIT_FACE;
            if (startY == SIDE_NEGATIVE) {
                info->SetNormal(Vector3(0.0f, -1.0f, 0.0f));
            }
            if (startY == SIDE_POSITIVE) {
                info->SetNormal(Vector3(0.0f, 1.0f, 0.0f));
            }
            return true;
        }
    }
    if (startZ == SIDE_NEGATIVE || startZ == SIDE_POSITIVE) {
        float t =
            ((startZ == SIDE_NEGATIVE ? -halfSize.z : halfSize.z) - segment->start.z) / direction.z;
        Vector3 hit = segment->start + direction * t;
        if (std::fabs(hit.x) < halfSize.x && std::fabs(hit.y) < halfSize.y) {
            info->SetPoint(hit);
            info->SetDistance(t * direction.Length());
            info->SetSeparation(info->GetDistance());
            info->m_kind = COLLISION_HIT_FACE;
            if (startZ == SIDE_NEGATIVE) {
                info->SetNormal(Vector3(0.0f, 0.0f, -1.0f));
            }
            if (startZ == SIDE_POSITIVE) {
                info->SetNormal(Vector3(0.0f, 0.0f, 1.0f));
            }
            return true;
        }
    }
    return false;
}

bool RangeBox::TestSphere(const Sphere &sphere, CollisionHitInfo *info) {
    float reach = 0.001f + (sphere.radius + m_boundingRadius);
    if (DistanceSquared(m_position, sphere.center) > reach * reach) {
        return false;
    }
    Vector3 center = m_inverseWorld * sphere.center;
    bool hit = TestLocalSphere(&center, sphere.radius, info);
    if (hit && info) {
        info->SetPoint(m_world.TransformPoint(info->GetPoint()));
        info->SetNormal(m_world.TransformDirection(info->GetNormal()));
        info->SetFaceNormal(m_world.TransformDirection(info->GetFaceNormal()));
    }
    return hit;
}

Vector3 RangeBox::FindFaceNormal(const Vector3 *point, const Vector3 *halfSize) {
    float x = std::fabs(point->x) - halfSize->x;
    float y = std::fabs(point->y) - halfSize->y;
    float z = std::fabs(point->z) - halfSize->z;
    if (x < y) {
        if (z < y) {
            return Vector3(0.0f, point->y < 0.0f ? -1.0f : 1.0f, 0.0f);
        }
        return Vector3(0.0f, 0.0f, point->z < 0.0f ? -1.0f : 1.0f);
    }
    if (z < x) {
        return Vector3(point->x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f);
    }
    return Vector3(0.0f, 0.0f, point->z < 0.0f ? -1.0f : 1.0f);
}

bool RangeBox::SweepSphere(const Sphere *sphere, Vector3 *motion, CollisionHitInfo *info) {
    float reach = 0.001f + (sphere->radius + m_boundingRadius);
    Line path(sphere->center, sphere->center + *motion);
    if (DistanceSquaredToSegment(&m_position, &path, NULL) > reach * reach) {
        return false;
    }
    Vector3 center = m_inverseWorld.TransformPoint(sphere->center);
    if (TestLocalSphere(&center, sphere->radius, info)) {
        /* Already touching: no motion. */
        motion->Clear();
        if (info) {
            info->SetPoint(m_world.TransformPoint(info->GetPoint()));
            info->SetNormal(m_world.TransformDirection(info->GetNormal()));
            info->SetFaceNormal(m_world.TransformDirection(info->GetFaceNormal()));
        }
        return true;
    }

    const Vector3 halfSize = GetHalfSize();
    Side x;
    Side y;
    Side z;
    Vector3 closest(ClampAxis(center.x, halfSize.x + sphere->radius, &x),
                    ClampAxis(center.y, halfSize.y + sphere->radius, &y),
                    ClampAxis(center.z, halfSize.z + sphere->radius, &z));
    if (x == SIDE_INSIDE && y == SIDE_INSIDE && z == SIDE_INSIDE) {
        /* The centre is within radius of the faces' planes but off the box: the nearest feature
         * is an edge or a corner. */
        closest = Vector3(ClampAxis(center.x, halfSize.x, &x), ClampAxis(center.y, halfSize.y, &y),
                          ClampAxis(center.z, halfSize.z, &z));
        int region = y * 3 + z * 9 + x;
        int featureIndex;
        if (region == REGION_CORNER_0 || region == REGION_CORNER_1 || region == REGION_CORNER_2 ||
            region == REGION_CORNER_3 || region == REGION_CORNER_4 || region == REGION_CORNER_5 ||
            region == REGION_CORNER_6 || region == REGION_CORNER_7) {
            featureIndex = (z == SIDE_POSITIVE ? 4 : 0) + (y == SIDE_POSITIVE ? 2 : 0) +
                           (x == SIDE_POSITIVE ? 1 : 0);
            Vector3 point = GetCorner(featureIndex);
            if (SweepSphereSphere(point, 0.0f, sphere, motion, info)) {
                if (info) {
                    info->m_kind = COLLISION_HIT_CORNER;
                    info->m_index = featureIndex;
                }
                return true;
            }
            return false;
        }
        float length;
        if (z == SIDE_INSIDE) {
            featureIndex = (y == SIDE_POSITIVE ? 2 : 0) + (x == SIDE_POSITIVE ? 1 : 0);
            length = GetHalfSize().z;
        } else if (y == SIDE_INSIDE) {
            featureIndex = 4 + (z == SIDE_POSITIVE ? 2 : 0) + (x == SIDE_POSITIVE ? 1 : 0);
            length = GetHalfSize().y;
        } else {
            featureIndex = 8 + (z == SIDE_POSITIVE ? 2 : 0) + (y == SIDE_POSITIVE ? 1 : 0);
            length = GetHalfSize().x;
        }
        Line edge = GetEdge(featureIndex);
        if (SweepSphereCapsule(&edge, 0.0f, length, sphere, motion, info)) {
            if (info) {
                info->m_kind = COLLISION_HIT_EDGE;
                info->m_index = featureIndex;
                info->SetFaceNormal(m_world.TransformDirection(FindFaceNormal(&center, &halfSize)));
            }
            return true;
        }
        return false;
    }

    Vector3 hitPoint;
    bool towardX = false;
    Vector3 localMotion = m_inverseWorld.TransformDirection(*motion);

    /* Moving towards the x face: where the sphere reaches its plane. */
    if (x == SIDE_NEGATIVE) {
        towardX = localMotion.x > 0.0f;
    } else if (x == SIDE_POSITIVE) {
        towardX = localMotion.x < 0.0f;
    }
    if (towardX) {
        if (std::fabs(closest.x - center.x) <= std::fabs(localMotion.x)) {
            float t = (closest.x - center.x) / localMotion.x;
            hitPoint = center + localMotion * t;
            hitPoint.x += (x == SIDE_NEGATIVE) ? sphere->radius : -sphere->radius;
            if (std::fabs(hitPoint.y) <= halfSize.y && std::fabs(hitPoint.z) <= halfSize.z) {
                *motion *= t;
                if (info) {
                    info->SetPoint(m_world.TransformPoint(hitPoint));
                    if (x == SIDE_NEGATIVE) {
                        info->SetNormal(Vector3(-m_world.values[0][0], -m_world.values[1][0],
                                                -m_world.values[2][0]));
                    } else {
                        info->SetNormal(Vector3(m_world.values[0][0], m_world.values[1][0],
                                                m_world.values[2][0]));
                    }
                    info->SetDistance(sphere->radius);
                    info->SetSeparation(0.0f);
                    info->m_kind = COLLISION_HIT_FACE;
                    info->m_index = (x == SIDE_NEGATIVE) ? FACE_NEGATIVE_X : FACE_POSITIVE_X;
                    info->m_contact = COLLISION_CONTACT_TOUCHING;
                }
                return true;
            }
            Line edge;
            if (std::fabs(hitPoint.y) <= halfSize.y + sphere->radius &&
                std::fabs(hitPoint.z) <= halfSize.z) {
                int index = (hitPoint.y > 0.0f ? 2 : 0) + (hitPoint.x > 0.0f ? 1 : 0);
                edge = GetEdge(index);
                if (SweepSphereCapsule(&edge, 0.0f, halfSize.z, sphere, motion, info)) {
                    if (info) {
                        info->m_kind = COLLISION_HIT_EDGE;
                        info->m_index = index;
                        info->SetFaceNormal(
                            m_world.TransformDirection(FindFaceNormal(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            if (std::fabs(hitPoint.y) <= halfSize.y &&
                std::fabs(hitPoint.z) <= halfSize.z + sphere->radius) {
                int index = 4 + (hitPoint.z > 0.0f ? 2 : 0) + (hitPoint.x > 0.0f ? 1 : 0);
                edge = GetEdge(index);
                if (SweepSphereCapsule(&edge, 0.0f, halfSize.y, sphere, motion, info)) {
                    if (info) {
                        info->m_kind = COLLISION_HIT_EDGE;
                        info->m_index = index;
                        info->SetFaceNormal(
                            m_world.TransformDirection(FindFaceNormal(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            float yExcess = std::fabs(hitPoint.y) - halfSize.y;
            float zExcess = std::fabs(hitPoint.z) - halfSize.z;
            if (yExcess * yExcess + zExcess * zExcess <= sphere->radius * sphere->radius) {
                //! @bug GetCorner takes the side along x from bit 0 and that along z from bit 2.
                //! The sum has them the other way round, so where the two signs differ, the sphere
                //! is tested against the wrong corner.
                int corner = (hitPoint.x >= 0.0f ? 4 : 0) + (hitPoint.y >= 0.0f ? 2 : 0) +
                             (hitPoint.z >= 0.0f ? 1 : 0);
                Vector3 point = GetCorner(corner);
                if (SweepSphereSphere(point, 0.0f, sphere, motion, info)) {
                    if (info) {
                        info->m_kind = COLLISION_HIT_CORNER;
                        info->m_index = corner;
                    }
                    return true;
                }
                return false;
            }
        }
    }

    /* Moving towards the y face: where the sphere reaches its plane. */
    bool towardY = false;
    if (y == SIDE_NEGATIVE) {
        towardY = localMotion.y > 0.0f;
    } else if (y == SIDE_POSITIVE) {
        towardY = localMotion.y < 0.0f;
    }
    if (towardY) {
        if (std::fabs(closest.y - center.y) <= std::fabs(localMotion.y)) {
            float t = (closest.y - center.y) / localMotion.y;
            hitPoint = center + localMotion * t;
            hitPoint.y += (y == SIDE_NEGATIVE) ? sphere->radius : -sphere->radius;
            if (std::fabs(hitPoint.x) <= halfSize.x && std::fabs(hitPoint.z) <= halfSize.z) {
                *motion *= t;
                if (info) {
                    info->SetPoint(m_world.TransformPoint(hitPoint));
                    if (y == SIDE_NEGATIVE) {
                        info->SetNormal(Vector3(-m_world.values[0][1], -m_world.values[1][1],
                                                -m_world.values[2][1]));
                    } else {
                        info->SetNormal(Vector3(m_world.values[0][1], m_world.values[1][1],
                                                m_world.values[2][1]));
                    }
                    info->SetDistance(sphere->radius);
                    info->SetSeparation(0.0f);
                    info->m_kind = COLLISION_HIT_FACE;
                    info->m_index = (y == SIDE_NEGATIVE) ? FACE_NEGATIVE_Y : FACE_POSITIVE_Y;
                    info->m_contact = COLLISION_CONTACT_TOUCHING;
                }
                return true;
            }
            Line edge;
            if (std::fabs(hitPoint.x) <= halfSize.x + sphere->radius &&
                std::fabs(hitPoint.z) <= halfSize.z) {
                int index = (hitPoint.y > 0.0f ? 2 : 0) + (hitPoint.x > 0.0f ? 1 : 0);
                edge = GetEdge(index);
                if (SweepSphereCapsule(&edge, 0.0f, halfSize.z, sphere, motion, info)) {
                    if (info) {
                        info->m_kind = COLLISION_HIT_EDGE;
                        info->m_index = index;
                        info->SetFaceNormal(
                            m_world.TransformDirection(FindFaceNormal(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            if (std::fabs(hitPoint.x) <= halfSize.x &&
                std::fabs(hitPoint.z) <= halfSize.z + sphere->radius) {
                int index = 8 + (hitPoint.z > 0.0f ? 2 : 0) + (hitPoint.y > 0.0f ? 1 : 0);
                edge = GetEdge(index);
                if (SweepSphereCapsule(&edge, 0.0f, halfSize.x, sphere, motion, info)) {
                    if (info) {
                        info->m_kind = COLLISION_HIT_EDGE;
                        info->m_index = index;
                        info->SetFaceNormal(
                            m_world.TransformDirection(FindFaceNormal(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            float xExcess = std::fabs(hitPoint.x) - halfSize.x;
            float zExcess = std::fabs(hitPoint.z) - halfSize.z;
            if (xExcess * xExcess + zExcess * zExcess <= sphere->radius * sphere->radius) {
                //! @bug As for the x face, the sides along x and z are exchanged.
                int corner = (hitPoint.x >= 0.0f ? 4 : 0) + (hitPoint.y >= 0.0f ? 2 : 0) +
                             (hitPoint.z >= 0.0f ? 1 : 0);
                Vector3 point = GetCorner(corner);
                if (SweepSphereSphere(point, 0.0f, sphere, motion, info)) {
                    if (info) {
                        info->m_kind = COLLISION_HIT_CORNER;
                        info->m_index = corner;
                    }
                    return true;
                }
                return false;
            }
        }
    }

    /* Moving towards the z face: where the sphere reaches its plane. */
    bool towardZ = false;
    if (z == SIDE_NEGATIVE) {
        towardZ = localMotion.z > 0.0f;
    } else if (z == SIDE_POSITIVE) {
        towardZ = localMotion.z < 0.0f;
    }
    if (towardZ) {
        if (std::fabs(closest.z - center.z) <= std::fabs(localMotion.z)) {
            float t = (closest.z - center.z) / localMotion.z;
            hitPoint = center + localMotion * t;
            hitPoint.z += (z == SIDE_NEGATIVE) ? sphere->radius : -sphere->radius;
            if (std::fabs(hitPoint.x) <= halfSize.x && std::fabs(hitPoint.y) <= halfSize.y) {
                *motion *= t;
                if (info) {
                    info->SetPoint(m_world.TransformPoint(hitPoint));
                    if (z == SIDE_NEGATIVE) {
                        info->SetNormal(Vector3(-m_world.values[0][2], -m_world.values[1][2],
                                                -m_world.values[2][2]));
                    } else {
                        info->SetNormal(Vector3(m_world.values[0][2], m_world.values[1][2],
                                                m_world.values[2][2]));
                    }
                    info->SetDistance(sphere->radius);
                    info->SetSeparation(0.0f);
                    info->m_kind = COLLISION_HIT_FACE;
                    info->m_index = (z == SIDE_NEGATIVE) ? FACE_NEGATIVE_Z : FACE_POSITIVE_Z;
                    info->m_contact = COLLISION_CONTACT_TOUCHING;
                }
                return true;
            }
            Line edge;
            if (std::fabs(hitPoint.x) <= halfSize.x + sphere->radius &&
                std::fabs(hitPoint.y) <= halfSize.y) {
                int index = 4 + (hitPoint.z > 0.0f ? 2 : 0) + (hitPoint.x > 0.0f ? 1 : 0);
                edge = GetEdge(index);
                if (SweepSphereCapsule(&edge, 0.0f, halfSize.y, sphere, motion, info)) {
                    if (info) {
                        info->m_kind = COLLISION_HIT_EDGE;
                        info->m_index = index;
                        info->SetFaceNormal(
                            m_world.TransformDirection(FindFaceNormal(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            if (std::fabs(hitPoint.x) <= halfSize.x &&
                std::fabs(hitPoint.y) <= halfSize.y + sphere->radius) {
                int index = 8 + (hitPoint.z > 0.0f ? 2 : 0) + (hitPoint.y > 0.0f ? 1 : 0);
                edge = GetEdge(index);
                if (SweepSphereCapsule(&edge, 0.0f, halfSize.x, sphere, motion, info)) {
                    if (info) {
                        info->m_kind = COLLISION_HIT_EDGE;
                        info->m_index = index;
                        info->SetFaceNormal(
                            m_world.TransformDirection(FindFaceNormal(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            float xExcess = std::fabs(hitPoint.x) - halfSize.x;
            float yExcess = std::fabs(hitPoint.y) - halfSize.y;
            if (xExcess * xExcess + yExcess * yExcess <= sphere->radius * sphere->radius) {
                //! @bug As for the x face, the sides along x and z are exchanged.
                int corner = (hitPoint.x >= 0.0f ? 4 : 0) + (hitPoint.y >= 0.0f ? 2 : 0) +
                             (hitPoint.z >= 0.0f ? 1 : 0);
                Vector3 point = GetCorner(corner);
                if (SweepSphereSphere(point, 0.0f, sphere, motion, info)) {
                    if (info) {
                        info->m_kind = COLLISION_HIT_CORNER;
                        info->m_index = corner;
                    }
                    return true;
                }
                return false;
            }
        }
    }
    return false;
}

void RangeBox::SetTransform(const Vector3 *position, const Angle3 *rotation, RotateOrder order) {
    m_world = Matrix34::Translation(*position);
    RotateMatrix(&m_world, rotation, order);
    m_world *= Matrix34::Translation(GetCenter());
    RotateMatrix(&m_world, GetRotation(), GetRotateOrder());
    m_position.x = m_world.At(0, 3);
    m_position.y = m_world.At(1, 3);
    m_position.z = m_world.At(2, 3);
    m_inverseWorld = m_world.Inverse();
}

void RangeBox::SetTransform(const Matrix34 *matrix) {
    m_world = *matrix * Matrix34::Translation(GetCenter());
    RotateMatrix(&m_world, GetRotation(), GetRotateOrder());
    m_position.x = m_world.At(0, 3);
    m_position.y = m_world.At(1, 3);
    m_position.z = m_world.At(2, 3);
    m_inverseWorld = m_world.Inverse();
}

void RangeBox::UpdateBoundingRadius() {
    Vector3 halfSize = GetHalfSize();
    m_boundingRadius =
        std::sqrt(halfSize.x * halfSize.x + halfSize.y * halfSize.y + halfSize.z * halfSize.z);
}

void RangeBox::Scale(const Vector3 *scale) {
    Vector3 center = GetCenter();
    center.x *= scale->x;
    center.y *= scale->y;
    center.z *= scale->z;
    SetCenter(&center);
    if (m_owner.lock()) {
        CharaColli::CharaColliBase *owner = m_owner.lock().get();
        SetTransform(owner->GetPosition(), owner->GetRotation(), owner->GetRotateOrder());
    }
    Vector3 halfSize = GetHalfSize();
    SetSize(halfSize.x * scale->x, halfSize.y * scale->y, halfSize.z * scale->z);
}

void RangeBox::GetSize(float *x, float *y, float *z) {
    Vector3 halfSize = GetHalfSize();
    if (x) {
        *x = halfSize.x;
    }
    if (y) {
        *y = halfSize.y;
    }
    if (z) {
        *z = halfSize.z;
    }
}

void RangeBox::SetSize(float x, float y, float z) {
    Vector3 halfSize;
    halfSize.Set(x, y, z);
    SetHalfSize(&halfSize);
    UpdateBoundingRadius();
}

bool RangeBox::TestLocalSphere(const Vector3 *center, float radius, CollisionHitInfo *info) {
    const Vector3 halfSize = GetHalfSize();
    Side x;
    Side y;
    Side z;
    Vector3 closest(ClampAxis(center->x, halfSize.x, &x), ClampAxis(center->y, halfSize.y, &y),
                    ClampAxis(center->z, halfSize.z, &z));
    const float reach = 0.001f + radius;
    if (DistanceSquared(closest, *center) <= reach * reach) {
        if (!info) {
            return true;
        }
    } else {
        return false;
    }

    int region = y * 3 + z * 9 + x;
    if (region == REGION_INSIDE) {
        if (info) {
            info->SetPoint(*center);
            info->SetDistance(0.0f);
            //! @bug center is in the box's own space, but m_position is in the world.
            if (m_position == *center) {
                info->m_kind = COLLISION_HIT_COINCIDENT;
                switch (SmallestAxis(halfSize.x, halfSize.y, halfSize.z)) {
                case AXIS_X:
                    info->SetNormal(Vector3(1.0f, 0.0f, 0.0f));
                    info->SetSeparation(-halfSize.x - radius);
                    break;
                case AXIS_Y:
                    info->SetNormal(Vector3(0.0f, 1.0f, 0.0f));
                    info->SetSeparation(-halfSize.y - radius);
                    break;
                case AXIS_Z:
                    info->SetNormal(Vector3(0.0f, 0.0f, 1.0f));
                    info->SetSeparation(-halfSize.z - radius);
                    break;
                }
            } else {
                info->m_kind = COLLISION_HIT_INSIDE;
                float dx = halfSize.x - std::fabs(center->x);
                float dy = halfSize.y - std::fabs(center->y);
                float dz = halfSize.z - std::fabs(center->z);
                switch (SmallestAxis(dx, dy, dz)) {
                case AXIS_X:
                    info->SetNormal(Vector3(center->x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f));
                    info->SetSeparation(-dx - radius);
                    break;
                case AXIS_Y:
                    info->SetNormal(Vector3(0.0f, center->y < 0.0f ? -1.0f : 1.0f, 0.0f));
                    info->SetSeparation(-dy - radius);
                    break;
                case AXIS_Z:
                    info->SetNormal(Vector3(0.0f, 0.0f, center->z < 0.0f ? -1.0f : 1.0f));
                    info->SetSeparation(-dz - radius);
                    break;
                }
            }
        }
        return true;
    } else if (region == REGION_FACE_NEGATIVE_Z || region == REGION_FACE_POSITIVE_Z) {
        float distance = center->z - (region == REGION_FACE_NEGATIVE_Z ? -halfSize.z : halfSize.z);
        if (std::fabs(distance) < 0.001f + radius) {
            Vector3 offset(0.0f, 0.0f, distance);
            if (info) {
                info->SetPoint(*center - offset);
                info->SetDistance(std::fabs(distance));
                info->SetSeparation(info->GetDistance() - radius);
                info->m_kind = COLLISION_HIT_FACE;
                info->SetNormal(Vector3(0.0f, 0.0f, distance < 0.0f ? -1.0f : 1.0f));
            }
            return true;
        }
        return false;
    } else if (region == REGION_FACE_NEGATIVE_Y || region == REGION_FACE_POSITIVE_Y) {
        float distance = center->y - (region == REGION_FACE_NEGATIVE_Y ? -halfSize.y : halfSize.y);
        if (std::fabs(distance) < 0.001f + radius) {
            Vector3 offset(0.0f, distance, 0.0f);
            if (info) {
                info->SetPoint(*center - offset);
                info->SetDistance(std::fabs(distance));
                info->SetSeparation(info->GetDistance() - radius);
                info->m_kind = COLLISION_HIT_FACE;
                info->SetNormal(Vector3(0.0f, distance < 0.0f ? -1.0f : 1.0f, 0.0f));
            }
            return true;
        }
        return false;
    } else if (region == REGION_FACE_NEGATIVE_X || region == REGION_FACE_POSITIVE_X) {
        float distance = center->x - (region == REGION_FACE_NEGATIVE_X ? -halfSize.x : halfSize.x);
        if (std::fabs(distance) < 0.001f + radius) {
            Vector3 offset(distance, 0.0f, 0.0f);
            if (info) {
                info->SetPoint(*center - offset);
                info->SetDistance(std::fabs(distance));
                info->SetSeparation(info->GetDistance() - radius);
                info->m_kind = COLLISION_HIT_FACE;
                info->SetNormal(Vector3(distance < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f));
            }
            return true;
        }
        return false;
    } else if (region == REGION_CORNER_0 || region == REGION_CORNER_1 ||
               region == REGION_CORNER_2 || region == REGION_CORNER_3 ||
               region == REGION_CORNER_4 || region == REGION_CORNER_5 ||
               region == REGION_CORNER_6 || region == REGION_CORNER_7) {
        Vector3 corner(x == SIDE_NEGATIVE ? -halfSize.x : halfSize.x,
                       y == SIDE_NEGATIVE ? -halfSize.y : halfSize.y,
                       z == SIDE_NEGATIVE ? -halfSize.z : halfSize.z);
        float distanceSq = DistanceSquared(corner, *center);
        float reach = 0.001f + radius;
        if (distanceSq < reach * reach) {
            if (info) {
                info->SetPoint(corner);
                info->SetDistance(std::sqrt(distanceSq));
                info->SetSeparation(info->GetDistance() - radius);
                info->m_kind = COLLISION_HIT_CORNER;
                info->SetNormal((*center - corner).Normalized());
                info->SetFaceNormal(FindFaceNormal(center, &halfSize));
            }
            return true;
        }
        return false;
    } else {
        Line edge;
        switch (x) {
        case SIDE_NEGATIVE:
            edge.start.x = -halfSize.x;
            edge.end.x = -halfSize.x;
            break;
        case SIDE_INSIDE:
            edge.start.x = -halfSize.x;
            edge.end.x = halfSize.x;
            break;
        case SIDE_POSITIVE:
            edge.start.x = halfSize.x;
            edge.end.x = halfSize.x;
            break;
        }
        switch (y) {
        case SIDE_NEGATIVE:
            edge.start.y = -halfSize.y;
            edge.end.y = -halfSize.y;
            break;
        case SIDE_INSIDE:
            edge.start.y = -halfSize.y;
            edge.end.y = halfSize.y;
            break;
        case SIDE_POSITIVE:
            edge.start.y = halfSize.y;
            edge.end.y = halfSize.y;
            break;
        }
        switch (z) {
        case SIDE_NEGATIVE:
            edge.start.z = -halfSize.z;
            edge.end.z = -halfSize.z;
            break;
        case SIDE_INSIDE:
            edge.start.z = -halfSize.z;
            edge.end.z = halfSize.z;
            break;
        case SIDE_POSITIVE:
            edge.start.z = halfSize.z;
            edge.end.z = halfSize.z;
            break;
        }
        Vector3 nearest;
        float distanceSq = DistanceSquaredToSegment(center, &edge, &nearest);
        float reach = 0.001f + radius;
        if (distanceSq < reach * reach) {
            if (info) {
                info->SetPoint(nearest);
                info->SetDistance(std::sqrt(distanceSq));
                info->SetSeparation(info->GetDistance() - radius);
                info->m_kind = COLLISION_HIT_EDGE;
                info->SetNormal((*center - nearest).Normalized());
                float dx = std::fabs(center->x) - halfSize.x;
                float dy = std::fabs(center->y) - halfSize.y;
                float dz = std::fabs(center->z) - halfSize.z;
                if (x == SIDE_INSIDE) {
                    if (dz < dy) {
                        info->SetFaceNormal(Vector3(0.0f, center->y < 0.0f ? -1.0f : 1.0f, 0.0f));
                    } else {
                        info->SetFaceNormal(Vector3(0.0f, 0.0f, center->z < 0.0f ? -1.0f : 1.0f));
                    }
                } else if (y == SIDE_INSIDE) {
                    if (dz < dx) {
                        info->SetFaceNormal(Vector3(center->x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f));
                    } else {
                        info->SetFaceNormal(Vector3(0.0f, 0.0f, center->z < 0.0f ? -1.0f : 1.0f));
                    }
                } else if (dy < dx) {
                    info->SetFaceNormal(Vector3(center->x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f));
                } else {
                    info->SetFaceNormal(Vector3(0.0f, center->y < 0.0f ? -1.0f : 1.0f, 0.0f));
                }
            }
            return true;
        }
        return false;
    }
}

bool RangeBox::TestRangeSphere(RangeBase *range, RangeBase *other) {
    RangeBox *box = static_cast<RangeBox *>(range);
    RangeSphere *sphere = static_cast<RangeSphere *>(other);
    if (box->TestBoundingSpheres(sphere)) {
        Vector3 center = box->m_inverseWorld * sphere->m_position;
        return box->TestLocalSphere(&center, sphere->GetRadius(), NULL);
    }
    return false;
}

bool RangeBox::TestRangeBox(RangeBase *range, RangeBase *other) {
    RangeBox *box = static_cast<RangeBox *>(range);
    RangeBox *otherBox = static_cast<RangeBox *>(other);
    if (box->TestBoundingSpheres(otherBox)) {
        /* The other box's axes and centre in this box's space, then the separating axis test:
         * this box's three axes, the other box's three axes and the nine cross products of
         * one axis of each. */
        Matrix34 rotation = box->m_inverseWorld * *otherBox->GetWorldMatrix();
        Vector3 axisX(rotation.values[0][0], rotation.values[1][0], rotation.values[2][0]);
        Vector3 axisY(rotation.values[0][1], rotation.values[1][1], rotation.values[2][1]);
        Vector3 axisZ(rotation.values[0][2], rotation.values[1][2], rotation.values[2][2]);
        Vector3 offset =
            box->m_inverseWorld.TransformDirection(otherBox->m_position - box->m_position);
        /* Matching workaround: each half-size vector is copied once more through an explicit
         * temporary. The original reserves 16 more bytes of stack here (frame 0x120 against 0x110)
         * than plain or direct initialisation from GetHalfSize's result gives, and the PS2 release
         * (SLUS-21261) makes both extra copies (0x2928B8 and 0x2928D0). Revisit if GetHalfSize
         * turns out to return a reference or a different type. */
        Vector3 a = Vector3(box->GetHalfSize());
        Vector3 b = Vector3(otherBox->GetHalfSize());

        if (std::fabs(offset.x) > 0.001f + (a.x + b.x * std::fabs(axisX.x) +
                                            b.y * std::fabs(axisY.x) + b.z * std::fabs(axisZ.x))) {
            return false;
        }

        if (std::fabs(offset.y) > 0.001f + (a.y + b.x * std::fabs(axisX.y) +
                                            b.y * std::fabs(axisY.y) + b.z * std::fabs(axisZ.y))) {
            return false;
        }

        if (std::fabs(offset.z) > 0.001f + (a.z + b.x * std::fabs(axisX.z) +
                                            b.y * std::fabs(axisY.z) + b.z * std::fabs(axisZ.z))) {
            return false;
        }

        if (std::fabs(Dot(offset, axisX)) >
            0.001f + (b.x + a.x * std::fabs(axisX.x) + a.y * std::fabs(axisX.y) +
                      a.z * std::fabs(axisX.z))) {
            return false;
        }

        if (std::fabs(Dot(offset, axisY)) >
            0.001f + (b.y + a.x * std::fabs(axisY.x) + a.y * std::fabs(axisY.y) +
                      a.z * std::fabs(axisY.z))) {
            return false;
        }

        if (std::fabs(Dot(offset, axisZ)) >
            0.001f + (b.z + a.x * std::fabs(axisZ.x) + a.y * std::fabs(axisZ.y) +
                      a.z * std::fabs(axisZ.z))) {
            return false;
        }

        if (std::fabs(-offset.y * axisX.z + offset.z * axisX.y) >
            0.001f + (a.y * std::fabs(axisX.z) + a.z * std::fabs(axisX.y) +
                      b.y * std::fabs(axisZ.x) + b.z * std::fabs(axisY.x))) {
            return false;
        }

        if (std::fabs(-offset.y * axisY.z + offset.z * axisY.y) >
            0.001f + (a.y * std::fabs(axisY.z) + a.z * std::fabs(axisY.y) +
                      b.z * std::fabs(axisX.x) + b.x * std::fabs(axisZ.x))) {
            return false;
        }

        if (std::fabs(-offset.y * axisZ.z + offset.z * axisZ.y) >
            0.001f + (a.y * std::fabs(axisZ.z) + a.z * std::fabs(axisZ.y) +
                      b.x * std::fabs(axisY.x) + b.y * std::fabs(axisX.x))) {
            return false;
        }

        if (std::fabs(-offset.z * axisX.x + offset.x * axisX.z) >
            0.001f + (a.z * std::fabs(axisX.x) + a.x * std::fabs(axisX.z) +
                      b.y * std::fabs(axisZ.y) + b.z * std::fabs(axisY.y))) {
            return false;
        }

        if (std::fabs(-offset.z * axisY.x + offset.x * axisY.z) >
            0.001f + (a.z * std::fabs(axisY.x) + a.x * std::fabs(axisY.z) +
                      b.z * std::fabs(axisX.y) + b.x * std::fabs(axisZ.y))) {
            return false;
        }

        if (std::fabs(-offset.z * axisZ.x + offset.x * axisZ.z) >
            0.001f + (a.z * std::fabs(axisZ.x) + a.x * std::fabs(axisZ.z) +
                      b.x * std::fabs(axisY.y) + b.y * std::fabs(axisX.y))) {
            return false;
        }

        if (std::fabs(-offset.x * axisX.y + offset.y * axisX.x) >
            0.001f + (a.x * std::fabs(axisX.y) + a.y * std::fabs(axisX.x) +
                      b.y * std::fabs(axisZ.z) + b.z * std::fabs(axisY.z))) {
            return false;
        }

        if (std::fabs(-offset.x * axisY.y + offset.y * axisY.x) >
            0.001f + (a.x * std::fabs(axisY.y) + a.y * std::fabs(axisY.x) +
                      b.z * std::fabs(axisX.z) + b.x * std::fabs(axisZ.z))) {
            return false;
        }

        if (std::fabs(-offset.x * axisZ.y + offset.y * axisZ.x) >
            0.001f + (a.x * std::fabs(axisZ.y) + a.y * std::fabs(axisZ.x) +
                      b.x * std::fabs(axisY.z) + b.y * std::fabs(axisX.z))) {
            return false;
        }
        return true;
    }
    return false;
}

void RangeBox::ClassifyPoint(const Vector3 *point, Side *x, Side *y, Side *z, int *region) {
    ClassifyPoint(point, GetHalfSize(), x, y, z, region);
}

void RangeBox::ClassifyPoint(const Vector3 *point, const Vector3 &halfSize, Side *x, Side *y,
                             Side *z, int *region) {
    if (point->x < -halfSize.x) {
        *x = SIDE_NEGATIVE;
    } else if (halfSize.x < point->x) {
        *x = SIDE_POSITIVE;
    } else {
        *x = SIDE_INSIDE;
    }
    *region = *x;
    if (point->y < -halfSize.y) {
        *y = SIDE_NEGATIVE;
    } else if (halfSize.y < point->y) {
        *y = SIDE_POSITIVE;
    } else {
        *y = SIDE_INSIDE;
    }
    *region += *y * 3;
    if (point->z < -halfSize.z) {
        *z = SIDE_NEGATIVE;
    } else if (halfSize.z < point->z) {
        *z = SIDE_POSITIVE;
    } else {
        *z = SIDE_INSIDE;
    }
    *region += *z * 9;
}

Line RangeBox::GetEdge(int index) {
    Line edge;
    Vector3 center(m_world.values[0][3], m_world.values[1][3], m_world.values[2][3]);
    if (0 <= index && index <= 3) {
        float x = (index & 1) ? GetHalfSize().x : -GetHalfSize().x;
        center += Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) * x;
        float y = (index & 2) ? GetHalfSize().y : -GetHalfSize().y;
        center += Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) * y;
        edge.start =
            center + Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) *
                         -GetHalfSize().z;
        edge.end =
            center + Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) *
                         GetHalfSize().z;
        return edge;
    }
    if (index >= 4 && index <= 7) {
        float x = ((index - 4) & 1) ? GetHalfSize().x : -GetHalfSize().x;
        center += Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) * x;
        float z = ((index - 4) & 2) ? GetHalfSize().z : -GetHalfSize().z;
        center += Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) * z;
        edge.start =
            center + Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) *
                         -GetHalfSize().y;
        edge.end =
            center + Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) *
                         GetHalfSize().y;
        return edge;
    }
    float y = ((index - 8) & 1) ? GetHalfSize().y : -GetHalfSize().y;
    center += Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) * y;
    float z = ((index - 8) & 2) ? GetHalfSize().z : -GetHalfSize().z;
    center += Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) * z;
    edge.start =
        center + Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) *
                     -GetHalfSize().x;
    edge.end = center + Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) *
                            GetHalfSize().x;
    return edge;
}

Vector3 RangeBox::GetCorner(int index) {
    float x = (index & 1) ? GetHalfSize().x : -GetHalfSize().x;
    Vector3 point = Vector3(m_world.values[0][3], m_world.values[1][3], m_world.values[2][3]) +
                    Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) * x;
    float y = (index & 2) ? GetHalfSize().y : -GetHalfSize().y;
    point += Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) * y;
    float z = (index & 4) ? GetHalfSize().z : -GetHalfSize().z;
    point += Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) * z;
    return point;
}

void RangeBox::DrawDebug() {}

void RangeBox::SetRotation(const Angle3 *rotation) {
    m_box.m_rotation = *rotation;
    UpdateTransformFlags();
    if (!m_owner.expired()) {
        CharaColli::CharaColliBase *owner = m_owner.lock().get();
        SetTransform(owner->GetPosition(), owner->GetRotation(), owner->GetRotateOrder());
    }
}

void RangeBox::SetCenter(const Vector3 *center) {
    m_box.m_center = ToRwV3d(*center);
    UpdateTransformFlags();
    if (!m_owner.expired()) {
        CharaColli::CharaColliBase *owner = m_owner.lock().get();
        SetTransform(owner->GetPosition(), owner->GetRotation(), owner->GetRotateOrder());
    }
}

RotateOrder RangeBox::GetRotateOrder() {
    return m_box.m_order;
}

const Angle3 *RangeBox::GetRotation() {
    return &m_box.m_rotation;
}

Vector3 RangeBox::GetCenter() {
    return ToVector3(&m_box.m_center);
}

Angle3 RangeBox::GetWorldRotation() {
    if (!m_owner.expired()) {
        boost::shared_ptr<CharaColli::CharaColliBase> owner(m_owner);
        owner->UpdateTransform();
        return MatrixToRotation(&m_world, owner->GetRotateOrder());
    }
    return MatrixToRotation(&m_world, m_box.m_order);
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
