/* SonicteamUSA::System::Range::RangeCapsule (USA (GUPE8P) 0x8002DC88 to 0x80030ADC), followed in
 * the link by RangeCylinder's file. Besides the class's own functions it defines
 * RangeCapsuleShape's constructor and the tests of a sphere against a capsule that is given as a
 * segment and a radius (TestSphereCapsule and SweepSphereCapsule, which RangeBox's file calls,
 * too).
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/RangeCapsule.h"

#include "Game/CharaColliBase.h"
#include "Game/RangeBox.h"
#include "Game/RangeDesc.h"
#include "Game/RangeSphere.h"
#include "Game/SphereTriangle.h"
#include "Game/ToRwV3d.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Collision::CollisionHitInfo;

namespace SonicteamUSA {
namespace System {
namespace Range {

RangeCapsuleShape::RangeCapsuleShape(const Vector3 &center, const Angle3 &rotation,
                                     RotateOrder order, float halfLength, float radius)
    : m_center(ToRwV3d(center)), m_halfLength(halfLength), m_radius(radius), m_rotation(rotation),
      m_order(order) {}

RangeCapsule::RangeCapsule(const RangeDesc &desc, const Vector3 *position, const Angle3 *rotation,
                           RotateOrder order, boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : RangeBase(RANGE_CAPSULE, *position, desc.flags, desc.id, owner),
      m_capsule(*static_cast<const RangeCapsuleShape *>(desc.shape.data)) {
    UpdateTransformFlags();
    SetTransform(position, rotation, order);
    UpdateBoundingRadius();
}

RangeCapsule::~RangeCapsule() {}

namespace {

/* Where an end of a segment lies along the axis: before its start, beside it or beyond its end
 * (names inferred). */
enum Region { REGION_START_CAP, REGION_SIDE, REGION_END_CAP };

bool TestRangeSphere(RangeBase *range, RangeBase *other);
bool TestRangeCapsule(RangeBase *range, RangeBase *other);

/* The tests of the first DetectIntersectionByMyMethods, by the type of the other range (names
 * inferred). */
bool (*s_tests[])(RangeBase *range, RangeBase *other) = {
    TestRangeSphere, RangeCapsule::TestRangeBox, TestRangeCapsule};

} // namespace

bool RangeCapsule::DetectIntersectionByMyMethods(RangeBase *other) {
    return s_tests[other->m_type](this, other);
}

bool RangeCapsule::DetectIntersectionByMyMethods(RangeBase *other, CollisionHitInfo *info,
                                                 CollisionHitInfo *otherInfo) {
    switch (other->m_type) {
    case RANGE_SPHERE: {
        bool hit = false;
        if (otherInfo != NULL) {
            float radius;
            other->GetSize(&radius, NULL, NULL);
            hit = TestSphere(Sphere(&other->m_position, radius), otherInfo);
        }
        return hit;
    }
    }
    return false;
}

bool RangeCapsule::TestLine(const Line *segment, CollisionHitInfo *info) {
    if (GetHalfLength() < 0.0001f) {
        return TestLineSphere(m_position, m_capsule.GetRadius(), segment, info);
    }
    float reach = 0.001f + m_boundingRadius;
    if (DistanceSquaredToSegment(&m_position, segment, NULL) > reach * reach) {
        return false;
    }
    Vector3 delta = segment->end - segment->start;
    Vector3 axis = m_axis.end - m_axis.start;
    Vector3 toStart = segment->start - m_axis.start;
    float startAlong = Dot(axis, toStart);
    float radius = m_capsule.GetRadius();
    /* A segment that starts inside either cap is a hit. */
    int startRegion;
    if (startAlong < 0.0f) {
        if (DistanceSquared(m_axis.start, segment->start) < radius * radius) {
            if (info != NULL) {
                info->SetPoint(segment->start);
                info->m_distance = 0.0f;
                info->SetSeparation(0.0f);
                info->SetNormal((segment->start - m_axis.start).Normalized());
                //! @bug Unlike the other cap, this one does not set m_kind to COLLISION_HIT_INSIDE.
            }
            return true;
        }
        startRegion = REGION_START_CAP;
    } else if (startAlong > Dot(axis, axis)) {
        if (DistanceSquared(m_axis.end, segment->start) < radius * radius) {
            if (info != NULL) {
                info->SetPoint(segment->start);
                info->m_distance = 0.0f;
                info->SetSeparation(0.0f);
                //! @bug This normal runs from the axis's start to the segment's end. That of the
                //! other cap runs from the cap's centre to the segment's start.
                info->SetNormal((segment->end - m_axis.start).Normalized());
                info->m_kind = COLLISION_HIT_INSIDE;
            }
            return true;
        }
        startRegion = REGION_END_CAP;
    } else {
        startRegion = REGION_SIDE;
    }
    Vector3 toEnd = segment->end - m_axis.start;
    float endAlong = Dot(axis, toEnd);
    int endRegion;
    if (endAlong < 0.0f) {
        endRegion = REGION_START_CAP;
    } else if (endAlong > Dot(axis, axis)) {
        endRegion = REGION_END_CAP;
    } else {
        endRegion = REGION_SIDE;
    }
    bool inside = false;
    if (startRegion == REGION_START_CAP) {
        if (TestLineCap(m_axis.start, -m_direction, segment, info)) {
            return true;
        }
        if (endRegion == REGION_START_CAP) {
            return false;
        }
        if (TestLineSide(segment, &inside, info)) {
            return true;
        }
        if (inside) {
            return false;
        }
        if (endRegion == REGION_SIDE) {
            return false;
        }
        return TestLineCap(m_axis.end, m_direction, segment, info);
    }
    if (startRegion == REGION_END_CAP) {
        if (TestLineCap(m_axis.end, m_direction, segment, info)) {
            return true;
        }
        if (endRegion == REGION_END_CAP) {
            return false;
        }
        if (TestLineSide(segment, &inside, info)) {
            return true;
        }
        if (inside) {
            return false;
        }
        if (endRegion == REGION_SIDE) {
            return false;
        }
        return TestLineCap(m_axis.start, -m_direction, segment, info);
    }
    if (TestLineSide(segment, &inside, info)) {
        return true;
    }
    if (inside) {
        return false;
    }
    if (endRegion == REGION_START_CAP) {
        return TestLineCap(m_axis.start, -m_direction, segment, info);
    }
    if (endRegion == REGION_END_CAP) {
        return TestLineCap(m_axis.end, m_direction, segment, info);
    }
    return false;
}

bool RangeCapsule::TestLineCap(const Vector3 &center, const Vector3 &direction, const Line *segment,
                               CollisionHitInfo *info) {
    float radiusSq = m_capsule.GetRadius() * m_capsule.GetRadius();
    Vector3 closest;
    bool hit = DistanceSquaredToSegment(&center, segment, &closest) < radiusSq;
    if (hit) {
        float distanceSq = DistanceSquared(center, closest);
        float back =
            std::sqrt((radiusSq - distanceSq) / DistanceSquared(segment->start, segment->end));
        closest -= (segment->end - segment->start) * back;
        if (Dot(closest - center, direction) < -0.0001f) {
            return false;
        }
        if (info != NULL) {
            info->SetPoint(closest);
            info->m_distance = Distance(closest, segment->start);
            info->SetSeparation(info->GetDistance());
            info->SetNormal((closest - center).Normalized());
            info->m_kind = COLLISION_HIT_FACE;
        }
    }
    return hit;
}

bool RangeCapsule::TestLineSide(const Line *segment, bool *inside, CollisionHitInfo *info) {
    *inside = false;
    Vector3 worldDelta = segment->end - segment->start;
    Vector3 start = m_inverseWorld * segment->start;
    Vector3 delta = m_inverseWorld.TransformDirection(worldDelta);
    float radius = m_capsule.GetRadius();
    if (start.x * start.x + start.y * start.y <= 1.0001f * (radius * radius)) {
        if (std::fabs(start.z) <= m_capsule.GetHalfLength()) {
            if (info != NULL) {
                info->SetPoint(segment->start);
                info->m_distance = 0.0f;
                info->SetSeparation(0.0f);
                Vector2 radial(start.x, start.y);
                radial.Normalize();
                Vector3 normal(radial.x, radial.y, 0.0f);
                info->SetNormal(m_world.TransformDirection(normal).Normalized());
                info->m_kind = COLLISION_HIT_INSIDE;
            }
            return true;
        }
        *inside = true;
        return false;
    }
    float b = start.x * delta.x + start.y * delta.y;
    if (b >= -0.0001f) {
        return false;
    }
    float root0;
    float root1;
    if (SolveQuadratic(delta.x * delta.x + delta.y * delta.y, 2.0f * b,
                       start.x * start.x + start.y * start.y - radius * radius, &root0, &root1)) {
        float t = root0;
        if (t > 0.0f) {
            t = (t < root1) ? t : root1;
            if (t > 1.0f) {
                return false;
            }
            Vector3 point = start + delta * t;
            if (std::fabs(point.z) <= m_capsule.GetHalfLength()) {
                if (info != NULL) {
                    info->SetPoint(m_world * point);
                    info->m_distance = t * delta.Length();
                    Vector2 radial(point.x, point.y);
                    radial.Normalize();
                    point.Set(radial.x, radial.y, 0.0f);
                    info->SetNormal(m_world.TransformDirection(point));
                    info->m_kind = COLLISION_HIT_FACE;
                }
                return true;
            }
        } else {
            return false;
        }
    }
    return false;
}

bool RangeCapsule::TestVerticalLine(const Line *segment, CollisionHitInfo *info) {
    if (GetHalfLength() < 0.0001f) {
        return TestVerticalLineSphere(m_position, m_capsule.GetRadius(), segment, info);
    }
    float reach = 0.001f + m_boundingRadius;
    if (!IsNearVerticalLine(&m_position, segment, reach * reach, NULL, NULL)) {
        return false;
    }
    Vector3 delta = segment->end - segment->start;
    Vector3 axis = m_axis.end - m_axis.start;
    Vector3 toStart = segment->start - m_axis.start;
    float startAlong = Dot(axis, toStart);
    float radius = m_capsule.GetRadius();
    /* A segment that starts inside either cap is a hit. */
    int startRegion;
    if (startAlong < 0.0f) {
        if (DistanceSquared(m_axis.start, segment->start) < radius * radius) {
            if (info != NULL) {
                info->SetPoint(segment->start);
                info->m_distance = 0.0f;
                info->SetSeparation(0.0f);
                info->SetNormal((segment->start - m_axis.start).Normalized());
                //! @bug Unlike the other cap, this one does not set m_kind to COLLISION_HIT_INSIDE.
            }
            return true;
        }
        startRegion = REGION_START_CAP;
    } else if (startAlong > Dot(axis, axis)) {
        if (DistanceSquared(m_axis.end, segment->start) < radius * radius) {
            if (info != NULL) {
                info->SetPoint(segment->start);
                info->m_distance = 0.0f;
                info->SetSeparation(0.0f);
                //! @bug This normal runs from the axis's start to the segment's end. That of the
                //! other cap runs from the cap's centre to the segment's start.
                info->SetNormal((segment->end - m_axis.start).Normalized());
                info->m_kind = COLLISION_HIT_INSIDE;
            }
            return true;
        }
        startRegion = REGION_END_CAP;
    } else {
        startRegion = REGION_SIDE;
    }
    Vector3 toEnd = segment->end - m_axis.start;
    float endAlong = Dot(axis, toEnd);
    int endRegion;
    if (endAlong < 0.0f) {
        endRegion = REGION_START_CAP;
    } else if (endAlong > Dot(axis, axis)) {
        endRegion = REGION_END_CAP;
    } else {
        endRegion = REGION_SIDE;
    }
    bool inside = false;
    if (startRegion == REGION_START_CAP) {
        if (TestVerticalLineCap(m_axis.start, -m_direction, segment, info)) {
            return true;
        }
        if (endRegion == REGION_START_CAP) {
            return false;
        }
        if (TestLineSide(segment, &inside, info)) {
            return true;
        }
        if (inside) {
            return false;
        }
        if (endRegion == REGION_SIDE) {
            return false;
        }
        return TestVerticalLineCap(m_axis.end, m_direction, segment, info);
    }
    if (startRegion == REGION_END_CAP) {
        if (TestVerticalLineCap(m_axis.end, m_direction, segment, info)) {
            return true;
        }
        if (endRegion == REGION_END_CAP) {
            return false;
        }
        if (TestLineSide(segment, &inside, info)) {
            return true;
        }
        if (inside) {
            return false;
        }
        if (endRegion == REGION_SIDE) {
            return false;
        }
        return TestVerticalLineCap(m_axis.start, -m_direction, segment, info);
    }
    if (TestLineSide(segment, &inside, info)) {
        return true;
    }
    if (inside) {
        return false;
    }
    if (endRegion == REGION_START_CAP) {
        return TestVerticalLineCap(m_axis.start, -m_direction, segment, info);
    }
    if (endRegion == REGION_END_CAP) {
        return TestVerticalLineCap(m_axis.end, m_direction, segment, info);
    }
    return false;
}

bool RangeCapsule::TestVerticalLineCap(const Vector3 &center, const Vector3 &direction,
                                       const Line *segment, CollisionHitInfo *info) {
    float radiusSq = m_capsule.GetRadius() * m_capsule.GetRadius();
    Vector3 closest;
    float distanceSq;
    bool hit = IsNearVerticalLine(&center, segment, radiusSq, &closest, &distanceSq);
    if (hit) {
        float back = std::sqrt((radiusSq - distanceSq) / ((segment->start.y - segment->end.y) *
                                                          (segment->start.y - segment->end.y)));
        closest.y -= back * (segment->end.y - segment->start.y);
        if (Dot(closest - center, direction) < -0.0001f) {
            return false;
        }
        if (info != NULL) {
            info->SetPoint(closest);
            info->m_distance = std::fabs(closest.y - segment->start.y);
            info->SetSeparation(info->GetDistance());
            info->SetNormal((closest - center).Normalized());
            info->m_kind = COLLISION_HIT_FACE;
        }
    }
    return hit;
}

bool RangeCapsule::TestSphere(const Sphere &sphere, CollisionHitInfo *info) {
    return TestSphereCapsule(&m_axis, m_capsule.GetRadius(), m_capsule.GetHalfLength(), &sphere,
                             info);
}

bool RangeCapsule::SweepSphere(const Sphere *sphere, Vector3 *motion, CollisionHitInfo *info) {
    float reach = 0.001f + (sphere->radius + m_boundingRadius);
    Line sweep(sphere->center, sphere->center + *motion);
    if (DistanceSquaredToSegment(&m_position, &sweep, NULL) > reach * reach) {
        return false;
    }
    return SweepSphereCapsule(&m_axis, m_capsule.GetRadius(), m_capsule.GetHalfLength(), sphere,
                              motion, info);
}

void RangeCapsule::SetTransform(const Vector3 *position, const Angle3 *rotation,
                                RotateOrder order) {
    m_world = Matrix34::Translation(*position);
    RotateMatrix(&m_world, rotation, order);
    m_world *= Matrix34::Translation(GetCenter());
    RotateMatrix(&m_world, GetRotation(), GetRotateOrder());
    m_position.x = m_world.At(0, 3);
    m_position.y = m_world.At(1, 3);
    m_position.z = m_world.At(2, 3);
    m_inverseWorld = m_world.Inverse();
    UpdateAxis();
}

void RangeCapsule::SetTransform(const Matrix34 *matrix) {
    m_world = *matrix * Matrix34::Translation(GetCenter());
    RotateMatrix(&m_world, GetRotation(), GetRotateOrder());
    m_position.x = m_world.At(0, 3);
    m_position.y = m_world.At(1, 3);
    m_position.z = m_world.At(2, 3);
    m_inverseWorld = m_world.Inverse();
    UpdateAxis();
}

void RangeCapsule::UpdateAxis() {
    Vector3 axis(0.0f, 0.0f, GetHalfLength());
    axis = m_world.TransformDirection(axis);
    m_axis.start = m_position - axis;
    m_axis.end = m_position + axis;
    m_direction = axis.Normalized();
}

void RangeCapsule::UpdateBoundingRadius() {
    m_boundingRadius = m_capsule.GetHalfLength() + m_capsule.GetRadius();
}

void RangeCapsule::Scale(const Vector3 *scale) {
    Vector3 center = GetCenter();
    center.x *= scale->x;
    center.y *= scale->y;
    center.z *= scale->z;
    SetCenter(&center);
    if (m_owner.lock()) {
        CharaColli::CharaColliBase *owner = m_owner.lock().get();
        SetTransform(owner->GetPosition(), owner->GetRotation(), owner->GetRotateOrder());
    } else {
        UpdateAxis();
    }
    SetSize(scale->x * m_capsule.GetRadius(), 0.0f, scale->z * m_capsule.GetHalfLength());
}

void RangeCapsule::GetSize(float *x, float *y, float *z) {
    if (x != NULL) {
        *x = m_capsule.GetRadius();
    }
    if (z != NULL) {
        *z = m_capsule.GetHalfLength();
    }
}

void RangeCapsule::SetSize(float x, float y, float z) {
    m_capsule.m_radius = x;
    m_capsule.m_halfLength = z;
    UpdateBoundingRadius();
}

namespace {

bool TestRangeSphere(RangeBase *range, RangeBase *other) {
    RangeCapsule *capsule = static_cast<RangeCapsule *>(range);
    RangeSphere *sphere = static_cast<RangeSphere *>(other);
    /* Matching workaround: the comparison's result is compared with 0.0f, as in the original, which
     * converts the bool to float and compares (USA (GUPE8P) 0x8002F2F8 to 0x8002F318). The negated
     * comparison, >= and a bool local give a single branch instead, with the half-length accessor
     * as without it.
     *
     * The condition holds for a capsule with length (the branch at 0x8002F31C falls through to the
     * call of TestSphereSphere when the converted result equals 0.0f), so a capsule with length
     * gets the sphere test around its centre and a capsule of almost no length the test against its
     * axis. TestRangeBox, TestLine and TestVerticalLine do the reverse, so this looks like a slip
     * in the original; it is kept as the original behaves. */
    if ((capsule->m_capsule.GetHalfLength() < 0.0001f) == 0.0f) {
        float radius = capsule->m_capsule.GetRadius();
        float otherRadius = sphere->GetRadius();
        return TestSphereSphere(capsule->m_position, radius,
                                Sphere(&sphere->m_position, otherRadius), NULL);
    }
    if (capsule->TestBoundingSpheres(sphere)) {
        float radius = capsule->m_capsule.GetRadius();
        float reach = 0.001f + (radius + sphere->GetRadius());
        return DistanceSquaredToSegment(&sphere->m_position, &capsule->m_axis, NULL) <
               reach * reach;
    }
    return false;
}

} // namespace

float RangeCapsule::GetHalfLength() {
    return m_capsule.GetHalfLength();
}

bool RangeCapsule::TestRangeBox(RangeBase *range, RangeBase *other) {
    RangeCapsule *capsule = static_cast<RangeCapsule *>(range);
    if (capsule->GetHalfLength() < 0.0001f) {
        return other->TestSphere(Sphere(&capsule->m_position, capsule->m_capsule.GetRadius()),
                                 NULL);
    }
    RangeBox *box = static_cast<RangeBox *>(other);
    if (capsule->TestBoundingSpheres(box)) {
        /* The capsule is round about its axis (local z), so the test first turns about that axis
         * until the box's centre lies in the capsule's x-z plane; the capsule's y axis then needs
         * no test of its own. */
        Vector3 offset =
            capsule->m_inverseWorld.TransformDirection(box->m_position - capsule->m_position);
        float angle;
        if (std::fabs(offset.x) > 0.0001f) {
            angle = std::atan2(offset.y, offset.x);
        } else {
            angle = 0.0f;
        }
        Matrix34 rotation = Matrix34::RotationZ(-angle) * capsule->m_inverseWorld;
        offset = rotation.TransformDirection(box->m_position - capsule->m_position);
        /* The box's axes and centre in the turned space, then the separating axis test: the
         * capsule's x and z axes, the box's three axes and the cross products of each capsule
         * axis with each box axis. */
        rotation *= *box->GetWorldMatrix();
        Vector3 axisX(rotation.values[0][0], rotation.values[1][0], rotation.values[2][0]);
        Vector3 axisY(rotation.values[0][1], rotation.values[1][1], rotation.values[2][1]);
        Vector3 axisZ(rotation.values[0][2], rotation.values[1][2], rotation.values[2][2]);
        Vector3 b = box->GetHalfSize();
        float h = capsule->m_capsule.GetHalfLength();
        float r = capsule->m_capsule.GetRadius();
        if (std::fabs(offset.x) > 0.001f + (r + b.x * std::fabs(axisX.x) +
                                            b.y * std::fabs(axisY.x) + b.z * std::fabs(axisZ.x))) {
            return false;
        }

        if (std::fabs(offset.z) > 0.001f + ((r + h) + b.x * std::fabs(axisX.z) +
                                            b.y * std::fabs(axisY.z) + b.z * std::fabs(axisZ.z))) {
            return false;
        }

        float distance = Dot(offset, axisX);
        if (std::fabs(distance) > 0.001f + ((b.x + r) + h * std::fabs(axisX.z))) {
            return false;
        }

        distance = Dot(offset, axisY);
        if (std::fabs(distance) > 0.001f + ((b.y + r) + h * std::fabs(axisY.z))) {
            return false;
        }

        distance = Dot(offset, axisZ);
        if (std::fabs(distance) > 0.001f + ((b.z + r) + h * std::fabs(axisZ.z))) {
            return false;
        }

        if (std::fabs(-offset.x * axisX.y + offset.y * axisX.x) >
            0.001f + (r + b.y * std::fabs(axisZ.z) + b.z * std::fabs(axisY.z))) {
            return false;
        }

        if (std::fabs(-offset.x * axisY.y + offset.y * axisY.x) >
            0.001f + (r + b.z * std::fabs(axisX.z) + b.x * std::fabs(axisZ.z))) {
            return false;
        }

        if (std::fabs(-offset.x * axisZ.y + offset.y * axisZ.x) >
            0.001f + (r + b.x * std::fabs(axisY.z) + b.y * std::fabs(axisX.z))) {
            return false;
        }

        if (std::fabs(-offset.y * axisX.z + offset.z * axisX.y) >
            0.001f + (r + h * std::fabs(axisX.y) + b.y * std::fabs(axisZ.x) +
                      b.z * std::fabs(axisY.x))) {
            return false;
        }

        if (std::fabs(-offset.y * axisY.z + offset.z * axisY.y) >
            0.001f + (r + h * std::fabs(axisY.y) + b.z * std::fabs(axisX.x) +
                      b.x * std::fabs(axisZ.x))) {
            return false;
        }

        if (std::fabs(-offset.y * axisZ.z + offset.z * axisZ.y) >
            0.001f + (r + h * std::fabs(axisZ.y) + b.x * std::fabs(axisY.x) +
                      b.y * std::fabs(axisX.x))) {
            return false;
        }

        if (std::fabs(-offset.z * axisX.x + offset.x * axisX.z) >
            0.001f + (r + h * std::fabs(axisX.x) + b.y * std::fabs(axisZ.y) +
                      b.z * std::fabs(axisY.y))) {
            return false;
        }

        if (std::fabs(-offset.z * axisY.x + offset.x * axisY.z) >
            0.001f + (r + h * std::fabs(axisY.x) + b.z * std::fabs(axisX.y) +
                      b.x * std::fabs(axisZ.y))) {
            return false;
        }

        return !(std::fabs(-offset.z * axisZ.x + offset.x * axisZ.z) >
                 0.001f + (r + h * std::fabs(axisZ.x) + b.x * std::fabs(axisY.y) +
                           b.y * std::fabs(axisX.y)));
    }
    return false;
}

namespace {

bool TestRangeCapsule(RangeBase *range, RangeBase *other) {
    RangeCapsule *capsule = static_cast<RangeCapsule *>(range);
    RangeCapsule *otherCapsule = static_cast<RangeCapsule *>(other);
    if (capsule->TestBoundingSpheres(otherCapsule)) {
        float reach =
            0.001f + (capsule->m_capsule.GetRadius() + otherCapsule->m_capsule.GetRadius());
        bool point = capsule->m_capsule.GetHalfLength() < 0.0001f;
        bool otherPoint = otherCapsule->m_capsule.GetHalfLength() < 0.0001f;
        if (point || otherPoint) {
            if (point && otherPoint) {
                return DistanceSquared(capsule->m_position, otherCapsule->m_position) <
                       reach * reach;
            }
            if (point) {
                return DistanceSquaredToSegment(&capsule->m_position, &otherCapsule->m_axis, NULL) <
                       reach * reach;
            }
            if (otherPoint) {
                return DistanceSquaredToSegment(&otherCapsule->m_position, &capsule->m_axis, NULL) <
                       reach * reach;
            }
        }
        return DistanceSquaredBetweenSegments(&capsule->m_axis, &otherCapsule->m_axis,
                                              &capsule->m_direction, &otherCapsule->m_direction,
                                              NULL, NULL) <= reach * reach;
    }
    return false;
}

} // namespace

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

bool TestSphereCapsule(const Line *segment, float radius, float halfLength, const Sphere *sphere,
                       CollisionHitInfo *info) {
    if (halfLength < 0.0001f) {
        return TestSphereSphere((segment->start + segment->end) * 0.5f, radius, *sphere, info);
    }
    float reach = 0.001f + (sphere->radius + (halfLength + radius));
    if (DistanceSquaredToSegment(&sphere->center, segment, NULL) > reach * reach) {
        return false;
    }
    Vector3 toCenter = sphere->center - segment->start;
    Vector3 axis = segment->end - segment->start;
    float along = Dot(axis, toCenter);
    if (along < 0.0f) {
        float outer = radius + sphere->radius;
        float distanceSq = DistanceSquared(segment->start, sphere->center);
        if (distanceSq < radius * radius) {
            if (info != NULL) {
                info->SetPoint(sphere->center);
                info->m_distance = 0.0f;
                info->SetSeparation(-sphere->radius - (radius - std::sqrt(distanceSq)));
                if (0.0f == distanceSq) {
                    info->m_kind = COLLISION_HIT_COINCIDENT;
                    info->SetNormal(g_defaultHitNormal);
                } else {
                    info->m_kind = COLLISION_HIT_INSIDE;
                    info->SetNormal((sphere->center - segment->start).Normalized());
                }
            }
            return true;
        }
        if (distanceSq < outer * outer) {
            if (info != NULL) {
                Vector3 normal = (sphere->center - segment->start).Normalized();
                info->SetPoint(segment->start + normal * radius);
                info->SetNormal(normal);
                info->m_distance = std::sqrt(distanceSq) - radius;
                info->SetSeparation(std::sqrt(distanceSq) - radius - sphere->radius);
                info->m_kind = COLLISION_HIT_FACE;
            }
            return true;
        }
        return false;
    }
    if (along > Dot(axis, axis)) {
        float outer = radius + sphere->radius;
        float distanceSq = DistanceSquared(segment->end, sphere->center);
        if (distanceSq < radius * radius) {
            if (info != NULL) {
                info->SetPoint(sphere->center);
                info->m_distance = 0.0f;
                info->SetSeparation(-sphere->radius - (radius - std::sqrt(distanceSq)));
                if (0.0f == distanceSq) {
                    info->m_kind = COLLISION_HIT_COINCIDENT;
                    info->SetNormal(g_defaultHitNormal);
                } else {
                    info->m_kind = COLLISION_HIT_INSIDE;
                    info->SetNormal((sphere->center - segment->end).Normalized());
                }
            }
            return true;
        }
        if (distanceSq < outer * outer) {
            if (info != NULL) {
                Vector3 normal = (sphere->center - segment->end).Normalized();
                info->SetPoint(segment->end + normal * radius);
                info->SetNormal(normal);
                info->m_distance = std::sqrt(distanceSq) - radius;
                info->SetSeparation(std::sqrt(distanceSq) - radius - sphere->radius);
                info->m_kind = COLLISION_HIT_FACE;
            }
            return true;
        }
        return false;
    }
    Vector3 nearest = segment->start + axis * (along / Dot(axis, axis));
    float distanceSq = DistanceSquared(sphere->center, nearest);
    float outer = radius + sphere->radius;
    if (distanceSq < radius * radius) {
        if (info != NULL) {
            info->SetPoint(sphere->center);
            info->m_distance = 0.0f;
            info->SetSeparation(-sphere->radius - (radius - std::sqrt(distanceSq)));
            if (0.0f == distanceSq) {
                info->m_kind = COLLISION_HIT_COINCIDENT;
                info->SetNormal(g_defaultHitNormal);
            } else {
                info->m_kind = COLLISION_HIT_INSIDE;
                info->SetNormal((sphere->center - nearest).Normalized());
            }
        }
        return true;
    }
    if (distanceSq < outer * outer) {
        if (info != NULL) {
            Vector3 normal = (sphere->center - nearest).Normalized();
            info->SetPoint(nearest + normal * radius);
            info->SetNormal(normal);
            info->m_distance = std::sqrt(distanceSq) - radius;
            info->SetSeparation(std::sqrt(distanceSq) - radius - sphere->radius);
            info->m_kind = COLLISION_HIT_FACE;
        }
        return true;
    }
    return false;
}

bool SweepSphereCapsule(const Line *segment, float radius, float halfLength, const Sphere *sphere,
                        Vector3 *motion, CollisionHitInfo *info) {
    if (halfLength < 0.0001f) {
        return SweepSphereSphere((segment->start + segment->end) * 0.5f, radius, sphere, motion,
                                 info);
    }
    if (TestSphereCapsule(segment, radius, halfLength, sphere, info)) {
        motion->Clear();
        return true;
    }
    Vector3 toCenter = sphere->center - segment->start;
    bool tangent = false;
    Vector3 axis = segment->end - segment->start;
    Vector3 normal = Cross(*motion, axis);
    float distance = Dot(normal, toCenter);
    float normalSq = normal.LengthSquared();
    float reach = sphere->radius + radius;
    if (normalSq < 0.0001f) {
        /* The motion runs along the axis. */
        float along = Dot(axis, toCenter) / (4.0f * (halfLength * halfLength));
        Vector3 foot = axis * along;
        Vector3 offset = toCenter - foot;
        if (offset.LengthSquared() > reach * reach) {
            return false;
        }
        if (0.0f <= along && along <= 1.0f) {
            return false;
        }
        if (along < 0.0f) {
            return SweepSphereSphere(segment->start, radius, sphere, motion, info);
        }
        if (along > 0.0f) {
            return SweepSphereSphere(segment->end, radius, sphere, motion, info);
        }
    }
    float distanceSq = distance * (distance / normalSq);
    if (distanceSq > reach * reach) {
        return false;
    }
    Vector3 nearest = toCenter - normal * (distance / normalSq);
    if (distanceSq == reach * reach) {
        Vector3 hitPoint;
        if (IntersectSegments(&nearest, motion, &axis, &hitPoint)) {
            *motion = hitPoint - nearest;
            if (info != NULL) {
                info->SetNormal(normal.Normalized());
                info->SetPoint(hitPoint + info->m_normal * radius + segment->start);
                info->m_distance = sphere->radius;
                info->SetSeparation(0.0f);
                info->m_contact = COLLISION_CONTACT_TOUCHING;
                info->m_kind = COLLISION_HIT_FACE;
            }
            return true;
        }
        return false;
    }
    float rest = reach * reach - distanceSq;
    Vector3 foot = axis * (Dot(axis, nearest) / (4.0f * (halfLength * halfLength)));
    Vector3 offset = foot - nearest;
    float offsetSq = offset.LengthSquared();
    if (rest >= offsetSq) {
        tangent = true;
    }
    offset *= std::sqrt(rest / offsetSq);
    Vector3 entry = nearest + offset;
    Vector3 hitPoint;
    if (!tangent && IntersectSegments(&entry, motion, &axis, &hitPoint)) {
        *motion = hitPoint - entry;
        if (info != NULL) {
            info->SetNormal((toCenter + *motion - hitPoint).Normalized());
            info->SetPoint(hitPoint + info->m_normal * radius + segment->start);
            info->m_distance = sphere->radius;
            info->SetSeparation(0.0f);
            info->m_contact = COLLISION_CONTACT_TOUCHING;
            info->m_kind = COLLISION_HIT_FACE;
        }
        return true;
    }
    bool hitStart = SweepSphereSphere(segment->start, radius, sphere, motion, info);
    bool hitEnd = SweepSphereSphere(segment->end, radius, sphere, motion, info);
    return hitStart || hitEnd;
}

namespace SonicteamUSA {
namespace System {
namespace Range {

void RangeCapsule::DrawDebug() {}

void RangeCapsule::SetRotation(const Angle3 *rotation) {
    m_capsule.m_rotation = *rotation;
    UpdateTransformFlags();
    if (m_owner.lock()) {
        CharaColli::CharaColliBase *owner = m_owner.lock().get();
        SetTransform(owner->GetPosition(), owner->GetRotation(), owner->GetRotateOrder());
    }
}

void RangeCapsule::SetCenter(const Vector3 *center) {
    m_capsule.m_center = ToRwV3d(*center);
    UpdateTransformFlags();
    if (m_owner.lock()) {
        CharaColli::CharaColliBase *owner = m_owner.lock().get();
        SetTransform(owner->GetPosition(), owner->GetRotation(), owner->GetRotateOrder());
    }
}

RotateOrder RangeCapsule::GetRotateOrder() {
    return m_capsule.m_order;
}

const Angle3 *RangeCapsule::GetRotation() {
    return &m_capsule.m_rotation;
}

Vector3 RangeCapsule::GetCenter() {
    return ToVector3(&m_capsule.m_center);
}

Angle3 RangeCapsule::GetWorldRotation() {
    if (!m_owner.expired()) {
        boost::shared_ptr<CharaColli::CharaColliBase> owner(m_owner);
        owner->UpdateTransform();
        return MatrixToRotation(&m_world, owner->GetRotateOrder());
    }
    return MatrixToRotation(&m_world, m_capsule.m_order);
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
