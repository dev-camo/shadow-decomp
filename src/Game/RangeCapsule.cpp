/* SonicteamUSA::System::Range::RangeCapsule (USA (GUPE8P) 0x8002DC88 to 0x80030ADC), followed in
 * the link by the next range's file. Besides the class's own functions it defines
 * UnkCapsule_80030A5C's constructor and the capsule tests that other range files call too (the
 * sphere test and the sphere sweep along a segment).
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/RangeCapsule.h"

#include "Game/CharaColliBase.h"
#include "Game/RangeBox.h"
#include "Game/RangeSphere.h"
#include "Game/ToRwV3d.h"
#include "Game/UnkRangeDesc_80037668.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionHitInfo;

UnkCapsule_80030A5C::UnkCapsule_80030A5C(const Vector3 &center, const Angle3 &rotation,
                                         RotateOrder order, float halfLength, float radius)
    : m_center(ToRwV3d(center)), m_halfLength(halfLength), m_radius(radius), m_rotation(rotation),
      m_order(order) {}

namespace SonicteamUSA {
namespace System {
namespace Range {

RangeCapsule::RangeCapsule(const UnkRangeDesc_80037668 &desc, const Vector3 *position,
                           const Angle3 *rotation, RotateOrder order,
                           boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : RangeBase(2, *position, desc.field_0x8, desc.field_0xC, owner),
      m_capsule(*static_cast<const UnkCapsule_80030A5C *>(desc.shape.data)) {
    UnkSlot21();
    UnkSlot18(position, rotation, order);
    UnkSlot20();
}

RangeCapsule::~RangeCapsule() {}

namespace {

bool TestSphere(RangeBase *range, RangeBase *other);
bool TestCapsule(RangeBase *range, RangeBase *other);

/* The tests of a capsule against another range, by the other range's kind: sphere (0), box (1)
 * and capsule (2). TestSphere, TestBox and TestCapsule are placeholder names, inferred from the
 * kinds they test against. */
bool (*s_tests[])(RangeBase *range, RangeBase *other) = {TestSphere, RangeCapsule::TestBox,
                                                         TestCapsule};

} // namespace

bool RangeCapsule::UnkSlot16(RangeBase *other) {
    return s_tests[other->field_0x14](this, other);
}

bool RangeCapsule::UnkSlot17(RangeBase *other, CollisionHitInfo *info,
                             CollisionHitInfo *otherInfo) {
    switch (other->field_0x14) {
    case 0: {
        bool hit = false;
        if (otherInfo != NULL) {
            float radius;
            other->UnkSlot4(&radius, NULL, NULL);
            hit = UnkSlot12(UnkSphere_80021C04(&other->field_0x4, radius), otherInfo);
        }
        return hit;
    }
    }
    return false;
}

bool RangeCapsule::UnkSlot10(const Line *segment, CollisionHitInfo *info) {
    if (fn_8002F2C0() < 0.0001f) {
        return fn_800356A4(field_0x4, segment, info, m_capsule.GetRadius());
    }
    float reach = 0.001f + field_0x10;
    if (DistanceSquaredToSegment(&field_0x4, segment, NULL) > reach * reach) {
        return false;
    }
    Vector3 delta = segment->end - segment->start;
    Vector3 axis = m_axis.end - m_axis.start;
    Vector3 toStart = segment->start - m_axis.start;
    float startAlong = Dot(axis, toStart);
    float radius = m_capsule.GetRadius();
    /* Where the segment's start lies along the axis: before its start (0), beside it (1) or
     * beyond its end (2). A start inside either cap is a hit. */
    int startRegion;
    if (startAlong < 0.0f) {
        if (DistanceSquared(m_axis.start, segment->start) < radius * radius) {
            if (info != NULL) {
                info->SetPoint(segment->start);
                info->m_distance = 0.0f;
                info->SetSeparation(0.0f);
                info->SetNormal((segment->start - m_axis.start).Normalized());
            }
            return true;
        }
        startRegion = 0;
    } else if (startAlong > Dot(axis, axis)) {
        if (DistanceSquared(m_axis.end, segment->start) < radius * radius) {
            if (info != NULL) {
                info->SetPoint(segment->start);
                info->m_distance = 0.0f;
                info->SetSeparation(0.0f);
                /* The original takes this normal from the axis's start to the segment's end,
                 * where the other cap uses the segment's start minus that cap's centre. */
                info->SetNormal((segment->end - m_axis.start).Normalized());
                info->m_kind = COLLISION_HIT_INSIDE;
            }
            return true;
        }
        startRegion = 2;
    } else {
        startRegion = 1;
    }
    Vector3 toEnd = segment->end - m_axis.start;
    float endAlong = Dot(axis, toEnd);
    int endRegion;
    if (endAlong < 0.0f) {
        endRegion = 0;
    } else if (endAlong > Dot(axis, axis)) {
        endRegion = 2;
    } else {
        endRegion = 1;
    }
    bool inside = false;
    if (startRegion == 0) {
        if (fn_8003022C(m_axis.start, -m_direction, segment, info)) {
            return true;
        }
        if (endRegion == 0) {
            return false;
        }
        if (fn_8002FF34(segment, &inside, info)) {
            return true;
        }
        if (inside) {
            return false;
        }
        if (endRegion == 1) {
            return false;
        }
        return fn_8003022C(m_axis.end, m_direction, segment, info);
    }
    if (startRegion == 2) {
        if (fn_8003022C(m_axis.end, m_direction, segment, info)) {
            return true;
        }
        if (endRegion == 2) {
            return false;
        }
        if (fn_8002FF34(segment, &inside, info)) {
            return true;
        }
        if (inside) {
            return false;
        }
        if (endRegion == 1) {
            return false;
        }
        return fn_8003022C(m_axis.start, -m_direction, segment, info);
    }
    if (fn_8002FF34(segment, &inside, info)) {
        return true;
    }
    if (inside) {
        return false;
    }
    if (endRegion == 0) {
        return fn_8003022C(m_axis.start, -m_direction, segment, info);
    }
    if (endRegion == 2) {
        return fn_8003022C(m_axis.end, m_direction, segment, info);
    }
    return false;
}

bool RangeCapsule::fn_8003022C(const Vector3 &center, const Vector3 &direction, const Line *segment,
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

bool RangeCapsule::fn_8002FF34(const Line *segment, bool *inside, CollisionHitInfo *info) {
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
    if (SolveQuadratic(&root0, &root1, delta.x * delta.x + delta.y * delta.y, 2.0f * b,
                       start.x * start.x + start.y * start.y - radius * radius)) {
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

bool RangeCapsule::UnkSlot11(const Line *segment, CollisionHitInfo *info) {
    if (fn_8002F2C0() < 0.0001f) {
        return fn_80035840(field_0x4, segment, info, m_capsule.GetRadius());
    }
    float reach = 0.001f + field_0x10;
    if (!fn_80028F64(&field_0x4, segment, reach * reach, NULL, NULL)) {
        return false;
    }
    Vector3 delta = segment->end - segment->start;
    Vector3 axis = m_axis.end - m_axis.start;
    Vector3 toStart = segment->start - m_axis.start;
    float startAlong = Dot(axis, toStart);
    float radius = m_capsule.GetRadius();
    /* Where the segment's start lies along the axis: before its start (0), beside it (1) or
     * beyond its end (2). A start inside either cap is a hit. */
    int startRegion;
    if (startAlong < 0.0f) {
        if (DistanceSquared(m_axis.start, segment->start) < radius * radius) {
            if (info != NULL) {
                info->SetPoint(segment->start);
                info->m_distance = 0.0f;
                info->SetSeparation(0.0f);
                info->SetNormal((segment->start - m_axis.start).Normalized());
            }
            return true;
        }
        startRegion = 0;
    } else if (startAlong > Dot(axis, axis)) {
        if (DistanceSquared(m_axis.end, segment->start) < radius * radius) {
            if (info != NULL) {
                info->SetPoint(segment->start);
                info->m_distance = 0.0f;
                info->SetSeparation(0.0f);
                /* The original takes this normal from the axis's start to the segment's end,
                 * where the other cap uses the segment's start minus that cap's centre. */
                info->SetNormal((segment->end - m_axis.start).Normalized());
                info->m_kind = COLLISION_HIT_INSIDE;
            }
            return true;
        }
        startRegion = 2;
    } else {
        startRegion = 1;
    }
    Vector3 toEnd = segment->end - m_axis.start;
    float endAlong = Dot(axis, toEnd);
    int endRegion;
    if (endAlong < 0.0f) {
        endRegion = 0;
    } else if (endAlong > Dot(axis, axis)) {
        endRegion = 2;
    } else {
        endRegion = 1;
    }
    bool inside = false;
    if (startRegion == 0) {
        if (fn_8002F97C(m_axis.start, -m_direction, segment, info)) {
            return true;
        }
        if (endRegion == 0) {
            return false;
        }
        if (fn_8002FF34(segment, &inside, info)) {
            return true;
        }
        if (inside) {
            return false;
        }
        if (endRegion == 1) {
            return false;
        }
        return fn_8002F97C(m_axis.end, m_direction, segment, info);
    }
    if (startRegion == 2) {
        if (fn_8002F97C(m_axis.end, m_direction, segment, info)) {
            return true;
        }
        if (endRegion == 2) {
            return false;
        }
        if (fn_8002FF34(segment, &inside, info)) {
            return true;
        }
        if (inside) {
            return false;
        }
        if (endRegion == 1) {
            return false;
        }
        return fn_8002F97C(m_axis.start, -m_direction, segment, info);
    }
    if (fn_8002FF34(segment, &inside, info)) {
        return true;
    }
    if (inside) {
        return false;
    }
    if (endRegion == 0) {
        return fn_8002F97C(m_axis.start, -m_direction, segment, info);
    }
    if (endRegion == 2) {
        return fn_8002F97C(m_axis.end, m_direction, segment, info);
    }
    return false;
}

bool RangeCapsule::fn_8002F97C(const Vector3 &center, const Vector3 &direction, const Line *segment,
                               CollisionHitInfo *info) {
    float radiusSq = m_capsule.GetRadius() * m_capsule.GetRadius();
    Vector3 closest;
    float distanceSq;
    bool hit = fn_80028F64(&center, segment, radiusSq, &closest, &distanceSq);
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

bool RangeCapsule::UnkSlot12(const UnkSphere_80021C04 &sphere, CollisionHitInfo *info) {
    return fn_8002E4F4(&m_axis, &sphere, info, m_capsule.GetRadius(), m_capsule.GetHalfLength());
}

bool RangeCapsule::UnkSlot13(const UnkSphere_80021C04 *sphere, Vector3 *motion,
                             CollisionHitInfo *info) {
    float reach = 0.001f + (sphere->m_radius + field_0x10);
    Line sweep(sphere->m_center, sphere->m_center + *motion);
    if (DistanceSquaredToSegment(&field_0x4, &sweep, NULL) > reach * reach) {
        return false;
    }
    return fn_8002DFB4(&m_axis, sphere, motion, info, m_capsule.GetRadius(),
                       m_capsule.GetHalfLength());
}

void RangeCapsule::UnkSlot18(const Vector3 *position, const Angle3 *rotation, RotateOrder order) {
    m_world = Matrix34::Translation(*position);
    RotateMatrix(&m_world, rotation, order);
    m_world *= Matrix34::Translation(UnkSlot1());
    RotateMatrix(&m_world, UnkSlot2(), GetRotateOrder());
    field_0x4.x = m_world.At(0, 3);
    field_0x4.y = m_world.At(1, 3);
    field_0x4.z = m_world.At(2, 3);
    m_inverseWorld = m_world.Inverse();
    fn_8002F5BC();
}

void RangeCapsule::UnkSlot19(const Matrix34 *matrix) {
    m_world = *matrix * Matrix34::Translation(UnkSlot1());
    RotateMatrix(&m_world, UnkSlot2(), GetRotateOrder());
    field_0x4.x = m_world.At(0, 3);
    field_0x4.y = m_world.At(1, 3);
    field_0x4.z = m_world.At(2, 3);
    m_inverseWorld = m_world.Inverse();
    fn_8002F5BC();
}

void RangeCapsule::fn_8002F5BC() {
    Vector3 axis(0.0f, 0.0f, fn_8002F2C0());
    axis = m_world.TransformDirection(axis);
    m_axis.start = field_0x4 - axis;
    m_axis.end = field_0x4 + axis;
    m_direction = axis.Normalized();
}

void RangeCapsule::UnkSlot20() {
    field_0x10 = m_capsule.GetHalfLength() + m_capsule.GetRadius();
}

void RangeCapsule::UnkSlot7(const Vector3 *vector) {
    Vector3 center = UnkSlot1();
    center.x *= vector->x;
    center.y *= vector->y;
    center.z *= vector->z;
    UnkSlot5(&center);
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->GetRotateOrder());
    } else {
        fn_8002F5BC();
    }
    UnkSlot8(vector->x * m_capsule.GetRadius(), 0.0f, vector->z * m_capsule.GetHalfLength());
}

void RangeCapsule::UnkSlot4(float *out0, float *out1, float *out2) {
    if (out0 != NULL) {
        *out0 = m_capsule.GetRadius();
    }
    if (out2 != NULL) {
        *out2 = m_capsule.GetHalfLength();
    }
}

void RangeCapsule::UnkSlot8(float x, float y, float z) {
    m_capsule.m_radius = x;
    m_capsule.m_halfLength = z;
    UnkSlot20();
}

namespace {

bool TestSphere(RangeBase *range, RangeBase *other) {
    RangeCapsule *capsule = static_cast<RangeCapsule *>(range);
    RangeSphere *sphere = static_cast<RangeSphere *>(other);
    /* Matching workaround: the comparison's result is compared with 0.0f, as the original does
     * (it converts the bool to float and compares, USA (GUPE8P) 0x8002F2F8 to 0x8002F318);
     * !(... < 0.0001f), >= and a bool local give a single branch instead, with the half-length
     * accessor as without it.
     * The condition holds for a capsule with length (the branch at 0x8002F31C falls through to
     * the call of fn_80035010 when the converted result equals 0.0f), so a capsule with length
     * gets the sphere test around its centre and a capsule of almost no length the test against
     * its axis. TestBox, UnkSlot10 and UnkSlot11 do the reverse, so this looks like a slip in the
     * original; it is kept as the original behaves. */
    if ((capsule->m_capsule.GetHalfLength() < 0.0001f) == 0.0f) {
        float radius = capsule->m_capsule.GetRadius();
        float otherRadius = sphere->UnkSlot22();
        return fn_80035010(capsule->field_0x4, UnkSphere_80021C04(&sphere->field_0x4, otherRadius),
                           NULL, radius);
    }
    if (capsule->fn_80029118(sphere)) {
        float radius = capsule->m_capsule.GetRadius();
        float reach = 0.001f + (radius + sphere->UnkSlot22());
        return DistanceSquaredToSegment(&sphere->field_0x4, &capsule->m_axis, NULL) < reach * reach;
    }
    return false;
}

} // namespace

float RangeCapsule::fn_8002F2C0() {
    return m_capsule.GetHalfLength();
}

bool RangeCapsule::TestBox(RangeBase *range, RangeBase *other) {
    RangeCapsule *capsule = static_cast<RangeCapsule *>(range);
    if (capsule->fn_8002F2C0() < 0.0001f) {
        return other->UnkSlot12(
            UnkSphere_80021C04(&capsule->field_0x4, capsule->m_capsule.GetRadius()), NULL);
    }
    RangeBox *box = static_cast<RangeBox *>(other);
    if (capsule->fn_80029118(box)) {
        /* The capsule is round about its axis (local z), so the test first turns about that axis
         * until the box's centre lies in the capsule's x-z plane; the capsule's y axis then needs
         * no test of its own. */
        Vector3 offset =
            capsule->m_inverseWorld.TransformDirection(box->field_0x4 - capsule->field_0x4);
        float angle;
        if (std::fabs(offset.x) > 0.0001f) {
            angle = std::atan2(offset.y, offset.x);
        } else {
            angle = 0.0f;
        }
        Matrix34 rotation = Matrix34::RotationZ(-angle) * capsule->m_inverseWorld;
        offset = rotation.TransformDirection(box->field_0x4 - capsule->field_0x4);
        /* The box's axes and centre in the turned space, then the separating axis test: the
         * capsule's x and z axes, the box's three axes and the cross products of each capsule
         * axis with each box axis. */
        rotation *= *box->fn_8002A674();
        Vector3 axisX(rotation.values[0][0], rotation.values[1][0], rotation.values[2][0]);
        Vector3 axisY(rotation.values[0][1], rotation.values[1][1], rotation.values[2][1]);
        Vector3 axisZ(rotation.values[0][2], rotation.values[1][2], rotation.values[2][2]);
        Vector3 b = box->fn_8002988C();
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

bool TestCapsule(RangeBase *range, RangeBase *other) {
    RangeCapsule *capsule = static_cast<RangeCapsule *>(range);
    RangeCapsule *otherCapsule = static_cast<RangeCapsule *>(other);
    if (capsule->fn_80029118(otherCapsule)) {
        float reach =
            0.001f + (capsule->m_capsule.GetRadius() + otherCapsule->m_capsule.GetRadius());
        bool point = capsule->m_capsule.GetHalfLength() < 0.0001f;
        bool otherPoint = otherCapsule->m_capsule.GetHalfLength() < 0.0001f;
        if (point || otherPoint) {
            if (point && otherPoint) {
                return DistanceSquared(capsule->field_0x4, otherCapsule->field_0x4) < reach * reach;
            }
            if (point) {
                return DistanceSquaredToSegment(&capsule->field_0x4, &otherCapsule->m_axis, NULL) <
                       reach * reach;
            }
            if (otherPoint) {
                return DistanceSquaredToSegment(&otherCapsule->field_0x4, &capsule->m_axis, NULL) <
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

extern "C" bool fn_8002E4F4(const Line *segment, const UnkSphere_80021C04 *sphere,
                            CollisionHitInfo *info, float radius, float halfLength) {
    if (halfLength < 0.0001f) {
        return fn_80035010((segment->start + segment->end) * 0.5f, *sphere, info, radius);
    }
    float reach = 0.001f + (sphere->m_radius + (halfLength + radius));
    if (DistanceSquaredToSegment(&sphere->m_center, segment, NULL) > reach * reach) {
        return false;
    }
    Vector3 toCenter = sphere->m_center - segment->start;
    Vector3 axis = segment->end - segment->start;
    float along = Dot(axis, toCenter);
    if (along < 0.0f) {
        float outer = radius + sphere->m_radius;
        float distanceSq = DistanceSquared(segment->start, sphere->m_center);
        if (distanceSq < radius * radius) {
            if (info != NULL) {
                info->SetPoint(sphere->m_center);
                info->m_distance = 0.0f;
                info->SetSeparation(-sphere->m_radius - (radius - std::sqrt(distanceSq)));
                if (0.0f == distanceSq) {
                    info->m_kind = COLLISION_HIT_COINCIDENT;
                    info->SetNormal(g_defaultHitNormal);
                } else {
                    info->m_kind = COLLISION_HIT_INSIDE;
                    info->SetNormal((sphere->m_center - segment->start).Normalized());
                }
            }
            return true;
        }
        if (distanceSq < outer * outer) {
            if (info != NULL) {
                Vector3 normal = (sphere->m_center - segment->start).Normalized();
                info->SetPoint(segment->start + normal * radius);
                info->SetNormal(normal);
                info->m_distance = std::sqrt(distanceSq) - radius;
                info->SetSeparation(std::sqrt(distanceSq) - radius - sphere->m_radius);
                info->m_kind = COLLISION_HIT_FACE;
            }
            return true;
        }
        return false;
    }
    if (along > Dot(axis, axis)) {
        float outer = radius + sphere->m_radius;
        float distanceSq = DistanceSquared(segment->end, sphere->m_center);
        if (distanceSq < radius * radius) {
            if (info != NULL) {
                info->SetPoint(sphere->m_center);
                info->m_distance = 0.0f;
                info->SetSeparation(-sphere->m_radius - (radius - std::sqrt(distanceSq)));
                if (0.0f == distanceSq) {
                    info->m_kind = COLLISION_HIT_COINCIDENT;
                    info->SetNormal(g_defaultHitNormal);
                } else {
                    info->m_kind = COLLISION_HIT_INSIDE;
                    info->SetNormal((sphere->m_center - segment->end).Normalized());
                }
            }
            return true;
        }
        if (distanceSq < outer * outer) {
            if (info != NULL) {
                Vector3 normal = (sphere->m_center - segment->end).Normalized();
                info->SetPoint(segment->end + normal * radius);
                info->SetNormal(normal);
                info->m_distance = std::sqrt(distanceSq) - radius;
                info->SetSeparation(std::sqrt(distanceSq) - radius - sphere->m_radius);
                info->m_kind = COLLISION_HIT_FACE;
            }
            return true;
        }
        return false;
    }
    Vector3 nearest = segment->start + axis * (along / Dot(axis, axis));
    float distanceSq = DistanceSquared(sphere->m_center, nearest);
    float outer = radius + sphere->m_radius;
    if (distanceSq < radius * radius) {
        if (info != NULL) {
            info->SetPoint(sphere->m_center);
            info->m_distance = 0.0f;
            info->SetSeparation(-sphere->m_radius - (radius - std::sqrt(distanceSq)));
            if (0.0f == distanceSq) {
                info->m_kind = COLLISION_HIT_COINCIDENT;
                info->SetNormal(g_defaultHitNormal);
            } else {
                info->m_kind = COLLISION_HIT_INSIDE;
                info->SetNormal((sphere->m_center - nearest).Normalized());
            }
        }
        return true;
    }
    if (distanceSq < outer * outer) {
        if (info != NULL) {
            Vector3 normal = (sphere->m_center - nearest).Normalized();
            info->SetPoint(nearest + normal * radius);
            info->SetNormal(normal);
            info->m_distance = std::sqrt(distanceSq) - radius;
            info->SetSeparation(std::sqrt(distanceSq) - radius - sphere->m_radius);
            info->m_kind = COLLISION_HIT_FACE;
        }
        return true;
    }
    return false;
}

extern "C" bool fn_8002DFB4(const Line *edge, const UnkSphere_80021C04 *sphere, Vector3 *motion,
                            CollisionHitInfo *info, float radius, float halfLength) {
    if (halfLength < 0.0001f) {
        return fn_80034C1C((edge->start + edge->end) * 0.5f, sphere, motion, info, radius);
    }
    if (fn_8002E4F4(edge, sphere, info, radius, halfLength)) {
        motion->Clear();
        return true;
    }
    Vector3 toCenter = sphere->m_center - edge->start;
    bool tangent = false;
    Vector3 axis = edge->end - edge->start;
    Vector3 normal = Cross(*motion, axis);
    float distance = Dot(normal, toCenter);
    float normalSq = normal.LengthSquared();
    float reach = sphere->m_radius + radius;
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
            return fn_80034C1C(edge->start, sphere, motion, info, radius);
        }
        if (along > 0.0f) {
            return fn_80034C1C(edge->end, sphere, motion, info, radius);
        }
    }
    float distanceSq = distance * (distance / normalSq);
    if (distanceSq > reach * reach) {
        return false;
    }
    Vector3 nearest = toCenter - normal * (distance / normalSq);
    if (distanceSq == reach * reach) {
        Vector3 hitPoint;
        if (fn_800259C0(&nearest, motion, &axis, &hitPoint)) {
            *motion = hitPoint - nearest;
            if (info != NULL) {
                info->SetNormal(normal.Normalized());
                info->SetPoint(hitPoint + info->m_normal * radius + edge->start);
                info->m_distance = sphere->m_radius;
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
    if (!tangent && fn_800259C0(&entry, motion, &axis, &hitPoint)) {
        *motion = hitPoint - entry;
        if (info != NULL) {
            info->SetNormal((toCenter + *motion - hitPoint).Normalized());
            info->SetPoint(hitPoint + info->m_normal * radius + edge->start);
            info->m_distance = sphere->m_radius;
            info->SetSeparation(0.0f);
            info->m_contact = COLLISION_CONTACT_TOUCHING;
            info->m_kind = COLLISION_HIT_FACE;
        }
        return true;
    }
    bool hitStart = fn_80034C1C(edge->start, sphere, motion, info, radius);
    bool hitEnd = fn_80034C1C(edge->end, sphere, motion, info, radius);
    return hitStart || hitEnd;
}

namespace SonicteamUSA {
namespace System {
namespace Range {

void RangeCapsule::DrawDebug() {}

void RangeCapsule::UnkSlot6(const Angle3 *rotation) {
    m_capsule.m_rotation = *rotation;
    UnkSlot21();
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->GetRotateOrder());
    }
}

void RangeCapsule::UnkSlot5(const Vector3 *center) {
    m_capsule.m_center = ToRwV3d(*center);
    UnkSlot21();
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->GetRotateOrder());
    }
}

RotateOrder RangeCapsule::GetRotateOrder() {
    return m_capsule.m_order;
}

const Angle3 *RangeCapsule::UnkSlot2() {
    return &m_capsule.m_rotation;
}

Vector3 RangeCapsule::UnkSlot1() {
    return ToVector3(&m_capsule.m_center);
}

Angle3 RangeCapsule::UnkSlot0() {
    if (!field_0x24.expired()) {
        boost::shared_ptr<CharaColli::CharaColliBase> owner(field_0x24);
        owner->UnkSlot29();
        return MatrixToRotation(&m_world, owner->GetRotateOrder());
    }
    return MatrixToRotation(&m_world, m_capsule.m_order);
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
