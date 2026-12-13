/* SonicteamUSA::System::Range::RangeCapsule (USA (GUPE8P) 0x8002DC88 to 0x80030ADC), followed in
 * the link by the next range's file. Besides the class's own functions it defines
 * UnkCapsule_80030A5C's constructor and the capsule tests that other range files call too (the
 * sphere test and the sphere sweep along a segment).
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first.
 *
 * NonMatching (all three regions): every function matches except fn_8002FF34 (USA 0x8002FF34),
 * 9 of 190 words, with no change of length: the original gives f31 to both half-length loads and
 * f30 to the root t, where this build gives f30 to the second half-length and f31 to t. */

#include "Game/RangeCapsule.h"

#include "Game/CharaColliBase.h"
#include "Game/RangeBox.h"
#include "Game/RangeSphere.h"
#include "Game/ToRwV3d.h"
#include "Game/UnkRangeDesc_80037668.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

UnkCapsule_80030A5C::UnkCapsule_80030A5C(const Fn8040Vector3 *center, const UnkRotation3 *rotation,
                                         int arg2, float halfLength, float radius)
    : m_center(ToRwV3d(*center)), m_halfLength(halfLength), m_radius(radius), m_rotation(*rotation),
      field_0x20(arg2) {}

namespace SonicteamUSA {
namespace System {
namespace Range {

RangeCapsule::RangeCapsule(const UnkRangeDesc_80037668 &desc, const Fn8040Vector3 *position,
                           const UnkRotation3 *rotation, int order,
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
bool TestBox(RangeBase *range, RangeBase *other);
bool TestCapsule(RangeBase *range, RangeBase *other);

/* The tests of a capsule against another range, by the other range's kind: sphere (0), box (1)
 * and capsule (2). TestSphere, TestBox and TestCapsule are placeholder names, inferred from the
 * kinds they test against. */
bool (*s_tests[])(RangeBase *range, RangeBase *other) = {TestSphere, TestBox, TestCapsule};

} // namespace

bool RangeCapsule::UnkSlot16(RangeBase *other) {
    return s_tests[other->field_0x14](this, other);
}

bool RangeCapsule::UnkSlot17(RangeBase *other, UnkProbeHitPart_8001E9E8 *info,
                             UnkProbeHitPart_8001E9E8 *otherInfo) {
    switch (other->field_0x14) {
    case 0: {
        bool hit = false;
        if (otherInfo != NULL) {
            float radius;
            other->UnkSlot4(&radius, NULL, NULL);
            /* Matching workaround: the sphere is a temporary whose address is passed directly
             * (MWCC extension), as in RangeBox's UnkSlot17 (call of the out-of-line constructor at
             * USA (GUPE8P) 0x80030870). */
            hit = UnkSlot12(&UnkSphere_80021C04(&other->field_0x4, radius), otherInfo);
        }
        return hit;
    }
    }
    return false;
}

bool RangeCapsule::UnkSlot10(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    if (fn_8002F2C0() < 0.0001f) {
        return fn_800356A4(field_0x4, segment, info, m_capsule.m_radius);
    }
    /* radius holds the reach of the bounding sphere first and the capsule's radius after: one
     * variable, which gives the original's register for both (f30 at USA (GUPE8P) 0x800303FC
     * and 0x80030480). */
    float radius = 0.001f + field_0x10;
    if (fn_8003C660(&field_0x4, segment, NULL) > radius * radius) {
        return false;
    }
    Fn8040Vector3 delta = segment->end - segment->start;
    Fn8040Vector3 axis = m_axis.end - m_axis.start;
    Fn8040Vector3 toStart = segment->start - m_axis.start;
    float startAlong = Dot(axis, toStart);
    radius = m_capsule.m_radius;
    /* Where the segment's start lies along the axis: before its start (0), beside it (1) or
     * beyond its end (2). A start inside either cap is a hit. */
    int startRegion;
    if (startAlong < 0.0f) {
        if (fn_8040D180(m_axis.start, segment->start) < radius * radius) {
            if (info != NULL) {
                info->fn_8002B29C(segment->start);
                info->field_0xC = 0.0f;
                info->field_0x10 = 0.0f;
                info->fn_8002B278(fn_8040CEE8(segment->start - m_axis.start));
            }
            return true;
        }
        startRegion = 0;
    } else if (startAlong > Dot(axis, axis)) {
        if (fn_8040D180(m_axis.end, segment->start) < radius * radius) {
            if (info != NULL) {
                info->fn_8002B29C(segment->start);
                info->field_0xC = 0.0f;
                info->field_0x10 = 0.0f;
                /* The original takes this normal from the axis's start to the segment's end,
                 * where the other cap uses the segment's start minus that cap's centre. */
                info->fn_8002B278(fn_8040CEE8(segment->end - m_axis.start));
                info->field_0x2C = 3;
            }
            return true;
        }
        startRegion = 2;
    } else {
        startRegion = 1;
    }
    Fn8040Vector3 toEnd = segment->end - m_axis.start;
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
        if (fn_8003022C(m_axis.start, fn_80016284(m_direction), segment, info)) {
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
        return fn_8003022C(m_axis.start, fn_80016284(m_direction), segment, info);
    }
    if (fn_8002FF34(segment, &inside, info)) {
        return true;
    }
    if (inside) {
        return false;
    }
    if (endRegion == 0) {
        return fn_8003022C(m_axis.start, fn_80016284(m_direction), segment, info);
    }
    if (endRegion == 2) {
        return fn_8003022C(m_axis.end, m_direction, segment, info);
    }
    return false;
}

bool RangeCapsule::fn_8003022C(const Fn8040Vector3 &center, const Fn8040Vector3 &direction,
                               const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    float radiusSq = m_capsule.m_radius * m_capsule.m_radius;
    Fn8040Vector3 closest;
    bool hit = fn_8003C660(&center, segment, &closest) < radiusSq;
    if (hit) {
        float distanceSq = fn_8040D180(center, closest);
        float back = std::sqrt((radiusSq - distanceSq) / fn_8040D180(segment->start, segment->end));
        SubtractVector(&closest, (segment->end - segment->start) * back);
        if (Dot(closest - center, direction) < -0.0001f) {
            return false;
        }
        if (info != NULL) {
            info->fn_8002B29C(closest);
            info->field_0xC = fn_8040D1B4(&closest, &segment->start);
            info->field_0x10 = info->fn_8002B270();
            info->fn_8002B278(fn_8040CEE8(closest - center));
            info->field_0x2C = 0;
        }
    }
    return hit;
}

bool RangeCapsule::fn_8002FF34(const UnkSegment_80020A20 *segment, bool *inside,
                               UnkProbeHitPart_8001E9E8 *info) {
    *inside = false;
    Fn8040Vector3 worldDelta = segment->end - segment->start;
    Fn8040Vector3 start = m_inverseWorld * segment->start;
    Fn8040Vector3 delta = fn_8040B618(m_inverseWorld, worldDelta);
    float radius = m_capsule.m_radius;
    if (start.x * start.x + start.y * start.y <= 1.0001f * (radius * radius)) {
        float halfLength = m_capsule.m_halfLength;
        if (fn_8000A980(start.z) <= halfLength) {
            if (info != NULL) {
                info->fn_8002B29C(segment->start);
                info->field_0xC = 0.0f;
                info->field_0x10 = 0.0f;
                Fn8040Vector2 radial(start.x, start.y);
                fn_8040CC6C(&radial);
                Fn8040Vector3 normal(radial.x, radial.y, 0.0f);
                info->fn_8002B278(fn_8040CEE8(fn_8040B618(m_world, normal)));
                info->field_0x2C = 3;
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
    if (fn_8003B7AC(&root0, &root1, delta.x * delta.x + delta.y * delta.y, 2.0f * b,
                    start.x * start.x + start.y * start.y - radius * radius)) {
        float t = root0;
        if (t > 0.0f) {
            t = (t < root1) ? t : root1;
            if (t > 1.0f) {
                return false;
            }
            Fn8040Vector3 point = start + delta * t;
            float halfLength = m_capsule.m_halfLength;
            if (fn_8000A980(point.z) <= halfLength) {
                if (info != NULL) {
                    info->fn_8002B29C(m_world * point);
                    info->field_0xC = t * fn_8040CF50(delta);
                    Fn8040Vector2 radial(point.x, point.y);
                    fn_8040CC6C(&radial);
                    point.Set(radial.x, radial.y, 0.0f);
                    info->fn_8002B278(fn_8040B618(m_world, point));
                    info->field_0x2C = 0;
                }
                return true;
            }
        } else {
            return false;
        }
    }
    return false;
}

bool RangeCapsule::UnkSlot11(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    if (fn_8002F2C0() < 0.0001f) {
        return fn_80035840(field_0x4, segment, info, m_capsule.m_radius);
    }
    /* As in UnkSlot10, radius holds the reach of the bounding sphere first. */
    float radius = 0.001f + field_0x10;
    if (!fn_80028F64(&field_0x4, segment, radius * radius, NULL, NULL)) {
        return false;
    }
    Fn8040Vector3 delta = segment->end - segment->start;
    Fn8040Vector3 axis = m_axis.end - m_axis.start;
    Fn8040Vector3 toStart = segment->start - m_axis.start;
    float startAlong = Dot(axis, toStart);
    radius = m_capsule.m_radius;
    /* Where the segment's start lies along the axis: before its start (0), beside it (1) or
     * beyond its end (2). A start inside either cap is a hit. */
    int startRegion;
    if (startAlong < 0.0f) {
        if (fn_8040D180(m_axis.start, segment->start) < radius * radius) {
            if (info != NULL) {
                info->fn_8002B29C(segment->start);
                info->field_0xC = 0.0f;
                info->field_0x10 = 0.0f;
                info->fn_8002B278(fn_8040CEE8(segment->start - m_axis.start));
            }
            return true;
        }
        startRegion = 0;
    } else if (startAlong > Dot(axis, axis)) {
        if (fn_8040D180(m_axis.end, segment->start) < radius * radius) {
            if (info != NULL) {
                info->fn_8002B29C(segment->start);
                info->field_0xC = 0.0f;
                info->field_0x10 = 0.0f;
                /* The original takes this normal from the axis's start to the segment's end,
                 * where the other cap uses the segment's start minus that cap's centre. */
                info->fn_8002B278(fn_8040CEE8(segment->end - m_axis.start));
                info->field_0x2C = 3;
            }
            return true;
        }
        startRegion = 2;
    } else {
        startRegion = 1;
    }
    Fn8040Vector3 toEnd = segment->end - m_axis.start;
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
        if (fn_8002F97C(m_axis.start, fn_80016284(m_direction), segment, info)) {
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
        return fn_8002F97C(m_axis.start, fn_80016284(m_direction), segment, info);
    }
    if (fn_8002FF34(segment, &inside, info)) {
        return true;
    }
    if (inside) {
        return false;
    }
    if (endRegion == 0) {
        return fn_8002F97C(m_axis.start, fn_80016284(m_direction), segment, info);
    }
    if (endRegion == 2) {
        return fn_8002F97C(m_axis.end, m_direction, segment, info);
    }
    return false;
}

bool RangeCapsule::fn_8002F97C(const Fn8040Vector3 &center, const Fn8040Vector3 &direction,
                               const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    float radiusSq = m_capsule.m_radius * m_capsule.m_radius;
    Fn8040Vector3 closest;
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
            info->fn_8002B29C(closest);
            info->field_0xC = fn_8000A980(closest.y - segment->start.y);
            info->field_0x10 = info->fn_8002B270();
            info->fn_8002B278(fn_8040CEE8(closest - center));
            info->field_0x2C = 0;
        }
    }
    return hit;
}

bool RangeCapsule::UnkSlot12(const UnkSphere_80021C04 *sphere, UnkProbeHitPart_8001E9E8 *info) {
    return fn_8002E4F4(&m_axis, sphere, info, m_capsule.m_radius, m_capsule.m_halfLength);
}

bool RangeCapsule::UnkSlot13(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                             UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + (sphere->m_radius + field_0x10);
    UnkSegment_80020A20 sweep(sphere->m_center, sphere->m_center + *motion);
    if (fn_8003C660(&field_0x4, &sweep, NULL) > reach * reach) {
        return false;
    }
    return fn_8002DFB4(&m_axis, sphere, motion, info, m_capsule.m_radius, m_capsule.m_halfLength);
}

void RangeCapsule::UnkSlot18(const Fn8040Vector3 *position, const UnkRotation3 *rotation,
                             int arg2) {
    m_world = fn_8040B034(*position);
    fn_8001E070(&m_world, rotation, arg2);
    m_world *= fn_8040B034(UnkSlot1());
    fn_8001E070(&m_world, UnkSlot2(), UnkSlot3());
    field_0x4.x = *fn_8040C17C(&m_world, 0, 3);
    field_0x4.y = *fn_8040C17C(&m_world, 1, 3);
    field_0x4.z = *fn_8040C17C(&m_world, 2, 3);
    m_inverseWorld = fn_8040BEF8(&m_world);
    fn_8002F5BC();
}

void RangeCapsule::UnkSlot19(const Fn8040Matrix34 *matrix) {
    m_world = fn_8001E044(*matrix, fn_8040B034(UnkSlot1()));
    fn_8001E070(&m_world, UnkSlot2(), UnkSlot3());
    field_0x4.x = *fn_8040C17C(&m_world, 0, 3);
    field_0x4.y = *fn_8040C17C(&m_world, 1, 3);
    field_0x4.z = *fn_8040C17C(&m_world, 2, 3);
    m_inverseWorld = fn_8040BEF8(&m_world);
    fn_8002F5BC();
}

void RangeCapsule::fn_8002F5BC() {
    Fn8040Vector3 axis(0.0f, 0.0f, fn_8002F2C0());
    axis = fn_8040B618(m_world, axis);
    m_axis.start = field_0x4 - axis;
    m_axis.end = field_0x4 + axis;
    m_direction = fn_8040CEE8(axis);
}

void RangeCapsule::UnkSlot20() {
    field_0x10 = m_capsule.m_halfLength + m_capsule.m_radius;
}

void RangeCapsule::UnkSlot7(const Fn8040Vector3 *vector) {
    Fn8040Vector3 center = UnkSlot1();
    center.x *= vector->x;
    center.y *= vector->y;
    center.z *= vector->z;
    UnkSlot5(&center);
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->UnkSlot7());
    } else {
        fn_8002F5BC();
    }
    UnkSlot8(vector->x * m_capsule.m_radius, 0.0f, vector->z * m_capsule.m_halfLength);
}

void RangeCapsule::UnkSlot4(float *out0, float *out1, float *out2) {
    if (out0 != NULL) {
        *out0 = m_capsule.m_radius;
    }
    if (out2 != NULL) {
        *out2 = m_capsule.m_halfLength;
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
     * !(... < 0.0001f) gives a single branch instead. Revisit if an inline accessor returning
     * float turns up.
     * The condition holds for a capsule with length (the branch at 0x8002F31C falls through to
     * the call of fn_80035010 when the converted result equals 0.0f), so a capsule with length
     * gets the sphere test around its centre and a capsule of almost no length the test against
     * its axis. TestBox, UnkSlot10 and UnkSlot11 do the reverse, so this looks like a slip in the
     * original; it is kept as the original behaves. */
    if ((capsule->m_capsule.m_halfLength < 0.0001f) == 0.0f) {
        float radius = capsule->m_capsule.m_radius;
        float otherRadius = sphere->UnkSlot22();
        return fn_80035010(capsule->field_0x4, UnkSphere_80021C04(&sphere->field_0x4, otherRadius),
                           NULL, radius);
    }
    if (capsule->fn_80029118(sphere)) {
        float radius = capsule->m_capsule.m_radius;
        float reach = 0.001f + (radius + sphere->UnkSlot22());
        return fn_8003C660(&sphere->field_0x4, &capsule->m_axis, NULL) < reach * reach;
    }
    return false;
}

} // namespace

float RangeCapsule::fn_8002F2C0() {
    return m_capsule.m_halfLength;
}

namespace {

bool TestBox(RangeBase *range, RangeBase *other) {
    RangeCapsule *capsule = static_cast<RangeCapsule *>(range);
    if (capsule->fn_8002F2C0() < 0.0001f) {
        /* Matching workaround: as in UnkSlot17, the sphere is a temporary whose address is
         * passed directly (MWCC extension; USA (GUPE8P) 0x8002EC5C). */
        return other->UnkSlot12(
            &UnkSphere_80021C04(&capsule->field_0x4, capsule->m_capsule.m_radius), NULL);
    }
    RangeBox *box = static_cast<RangeBox *>(other);
    if (capsule->fn_80029118(box)) {
        /* The capsule is round about its axis (local z), so the test first turns about that axis
         * until the box's centre lies in the capsule's x-z plane; the capsule's y axis then needs
         * no test of its own. */
        Fn8040Vector3 offset =
            fn_8040B618(capsule->m_inverseWorld, box->field_0x4 - capsule->field_0x4);
        float angle;
        if (fn_8000A980(offset.x) > 0.0001f) {
            angle = fn_80016260(offset.y, offset.x);
        } else {
            angle = 0.0f;
        }
        Fn8040Matrix34 rotation = fn_8001E044(fn_8040B0C0(-angle), capsule->m_inverseWorld);
        offset = fn_8040B618(rotation, box->field_0x4 - capsule->field_0x4);
        /* The box's axes and centre in the turned space, then the separating axis test: the
         * capsule's x and z axes, the box's three axes and the cross products of each capsule
         * axis with each box axis. */
        rotation *= *box->fn_8002A674();
        Fn8040Vector3 axisX(rotation.values[0][0], rotation.values[1][0], rotation.values[2][0]);
        Fn8040Vector3 axisY(rotation.values[0][1], rotation.values[1][1], rotation.values[2][1]);
        Fn8040Vector3 axisZ(rotation.values[0][2], rotation.values[1][2], rotation.values[2][2]);
        Fn8040Vector3 b = box->fn_8002988C();
        float h = capsule->m_capsule.m_halfLength;
        float r = capsule->m_capsule.m_radius;
        if (fn_8000A980(offset.x) >
            0.001f + (r + b.x * fn_8000A980(axisX.x) + b.y * fn_8000A980(axisY.x) +
                      b.z * fn_8000A980(axisZ.x))) {
            return false;
        }

        if (fn_8000A980(offset.z) >
            0.001f + ((r + h) + b.x * fn_8000A980(axisX.z) + b.y * fn_8000A980(axisY.z) +
                      b.z * fn_8000A980(axisZ.z))) {
            return false;
        }

        float distance = Dot(offset, axisX);
        if (fn_8000A980(distance) > 0.001f + ((b.x + r) + h * fn_8000A980(axisX.z))) {
            return false;
        }

        distance = Dot(offset, axisY);
        if (fn_8000A980(distance) > 0.001f + ((b.y + r) + h * fn_8000A980(axisY.z))) {
            return false;
        }

        distance = Dot(offset, axisZ);
        if (fn_8000A980(distance) > 0.001f + ((b.z + r) + h * fn_8000A980(axisZ.z))) {
            return false;
        }

        if (fn_8000A980(-offset.x * axisX.y + offset.y * axisX.x) >
            0.001f + (r + b.y * fn_8000A980(axisZ.z) + b.z * fn_8000A980(axisY.z))) {
            return false;
        }

        if (fn_8000A980(-offset.x * axisY.y + offset.y * axisY.x) >
            0.001f + (r + b.z * fn_8000A980(axisX.z) + b.x * fn_8000A980(axisZ.z))) {
            return false;
        }

        if (fn_8000A980(-offset.x * axisZ.y + offset.y * axisZ.x) >
            0.001f + (r + b.x * fn_8000A980(axisY.z) + b.y * fn_8000A980(axisX.z))) {
            return false;
        }

        if (fn_8000A980(-offset.y * axisX.z + offset.z * axisX.y) >
            0.001f + (r + h * fn_8000A980(axisX.y) + b.y * fn_8000A980(axisZ.x) +
                      b.z * fn_8000A980(axisY.x))) {
            return false;
        }

        if (fn_8000A980(-offset.y * axisY.z + offset.z * axisY.y) >
            0.001f + (r + h * fn_8000A980(axisY.y) + b.z * fn_8000A980(axisX.x) +
                      b.x * fn_8000A980(axisZ.x))) {
            return false;
        }

        if (fn_8000A980(-offset.y * axisZ.z + offset.z * axisZ.y) >
            0.001f + (r + h * fn_8000A980(axisZ.y) + b.x * fn_8000A980(axisY.x) +
                      b.y * fn_8000A980(axisX.x))) {
            return false;
        }

        if (fn_8000A980(-offset.z * axisX.x + offset.x * axisX.z) >
            0.001f + (r + h * fn_8000A980(axisX.x) + b.y * fn_8000A980(axisZ.y) +
                      b.z * fn_8000A980(axisY.y))) {
            return false;
        }

        if (fn_8000A980(-offset.z * axisY.x + offset.x * axisY.z) >
            0.001f + (r + h * fn_8000A980(axisY.x) + b.z * fn_8000A980(axisX.y) +
                      b.x * fn_8000A980(axisZ.y))) {
            return false;
        }

        return !(fn_8000A980(-offset.z * axisZ.x + offset.x * axisZ.z) >
                 0.001f + (r + h * fn_8000A980(axisZ.x) + b.x * fn_8000A980(axisY.y) +
                           b.y * fn_8000A980(axisX.y)));
    }
    return false;
}

bool TestCapsule(RangeBase *range, RangeBase *other) {
    RangeCapsule *capsule = static_cast<RangeCapsule *>(range);
    RangeCapsule *otherCapsule = static_cast<RangeCapsule *>(other);
    if (capsule->fn_80029118(otherCapsule)) {
        float reach = 0.001f + (capsule->m_capsule.m_radius + otherCapsule->m_capsule.m_radius);
        bool point = capsule->m_capsule.m_halfLength < 0.0001f;
        bool otherPoint = otherCapsule->m_capsule.m_halfLength < 0.0001f;
        if (point || otherPoint) {
            if (point && otherPoint) {
                return fn_8040D180(capsule->field_0x4, otherCapsule->field_0x4) < reach * reach;
            }
            if (point) {
                return fn_8003C660(&capsule->field_0x4, &otherCapsule->m_axis, NULL) <
                       reach * reach;
            }
            if (otherPoint) {
                return fn_8003C660(&otherCapsule->field_0x4, &capsule->m_axis, NULL) <
                       reach * reach;
            }
        }
        return fn_8003BC14(&capsule->m_axis, &otherCapsule->m_axis, &capsule->m_direction,
                           &otherCapsule->m_direction, NULL, NULL) <= reach * reach;
    }
    return false;
}

} // namespace

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

extern "C" bool fn_8002E4F4(const UnkSegment_80020A20 *segment, const UnkSphere_80021C04 *sphere,
                            UnkProbeHitPart_8001E9E8 *info, float radius, float halfLength) {
    if (halfLength < 0.0001f) {
        return fn_80035010((segment->start + segment->end) * 0.5f, *sphere, info, radius);
    }
    float reach = 0.001f + (sphere->m_radius + (halfLength + radius));
    if (fn_8003C660(&sphere->m_center, segment, NULL) > reach * reach) {
        return false;
    }
    Fn8040Vector3 toCenter = sphere->m_center - segment->start;
    Fn8040Vector3 axis = segment->end - segment->start;
    float along = Dot(axis, toCenter);
    if (along < 0.0f) {
        float outer = radius + sphere->m_radius;
        float distanceSq = fn_8040D180(segment->start, sphere->m_center);
        if (distanceSq < radius * radius) {
            if (info != NULL) {
                info->fn_8002B29C(sphere->m_center);
                info->field_0xC = 0.0f;
                info->field_0x10 = -sphere->m_radius - (radius - std::sqrt(distanceSq));
                if (0.0f == distanceSq) {
                    info->field_0x2C = 4;
                    info->fn_8002B278(lbl_80570C00);
                } else {
                    info->field_0x2C = 3;
                    info->fn_8002B278(fn_8040CEE8(sphere->m_center - segment->start));
                }
            }
            return true;
        }
        if (distanceSq < outer * outer) {
            if (info != NULL) {
                Fn8040Vector3 normal = fn_8040CEE8(sphere->m_center - segment->start);
                info->fn_8002B29C(segment->start + normal * radius);
                info->fn_8002B278(normal);
                info->field_0xC = std::sqrt(distanceSq) - radius;
                info->field_0x10 = std::sqrt(distanceSq) - radius - sphere->m_radius;
                info->field_0x2C = 0;
            }
            return true;
        }
        return false;
    }
    if (along > Dot(axis, axis)) {
        float outer = radius + sphere->m_radius;
        float distanceSq = fn_8040D180(segment->end, sphere->m_center);
        if (distanceSq < radius * radius) {
            if (info != NULL) {
                info->fn_8002B29C(sphere->m_center);
                info->field_0xC = 0.0f;
                info->field_0x10 = -sphere->m_radius - (radius - std::sqrt(distanceSq));
                if (0.0f == distanceSq) {
                    info->field_0x2C = 4;
                    info->fn_8002B278(lbl_80570C00);
                } else {
                    info->field_0x2C = 3;
                    info->fn_8002B278(fn_8040CEE8(sphere->m_center - segment->end));
                }
            }
            return true;
        }
        if (distanceSq < outer * outer) {
            if (info != NULL) {
                Fn8040Vector3 normal = fn_8040CEE8(sphere->m_center - segment->end);
                info->fn_8002B29C(segment->end + normal * radius);
                info->fn_8002B278(normal);
                info->field_0xC = std::sqrt(distanceSq) - radius;
                info->field_0x10 = std::sqrt(distanceSq) - radius - sphere->m_radius;
                info->field_0x2C = 0;
            }
            return true;
        }
        return false;
    }
    Fn8040Vector3 nearest = segment->start + axis * (along / Dot(axis, axis));
    float distanceSq = fn_8040D180(sphere->m_center, nearest);
    float outer = radius + sphere->m_radius;
    if (distanceSq < radius * radius) {
        if (info != NULL) {
            info->fn_8002B29C(sphere->m_center);
            info->field_0xC = 0.0f;
            info->field_0x10 = -sphere->m_radius - (radius - std::sqrt(distanceSq));
            if (0.0f == distanceSq) {
                info->field_0x2C = 4;
                info->fn_8002B278(lbl_80570C00);
            } else {
                info->field_0x2C = 3;
                info->fn_8002B278(fn_8040CEE8(sphere->m_center - nearest));
            }
        }
        return true;
    }
    if (distanceSq < outer * outer) {
        if (info != NULL) {
            Fn8040Vector3 normal = fn_8040CEE8(sphere->m_center - nearest);
            info->fn_8002B29C(nearest + normal * radius);
            info->fn_8002B278(normal);
            info->field_0xC = std::sqrt(distanceSq) - radius;
            info->field_0x10 = std::sqrt(distanceSq) - radius - sphere->m_radius;
            info->field_0x2C = 0;
        }
        return true;
    }
    return false;
}

extern "C" bool fn_8002DFB4(const UnkSegment_80020A20 *edge, const UnkSphere_80021C04 *sphere,
                            Fn8040Vector3 *motion, UnkProbeHitPart_8001E9E8 *info, float radius,
                            float halfLength) {
    if (halfLength < 0.0001f) {
        return fn_80034C1C((edge->start + edge->end) * 0.5f, sphere, motion, info, radius);
    }
    if (fn_8002E4F4(edge, sphere, info, radius, halfLength)) {
        fn_8040CE60(motion);
        return true;
    }
    Fn8040Vector3 toCenter = sphere->m_center - edge->start;
    bool tangent = false;
    Fn8040Vector3 axis = edge->end - edge->start;
    Fn8040Vector3 normal = fn_8040CFB8(*motion, axis);
    float distance = Dot(normal, toCenter);
    float normalSq = fn_8040CF2C(normal);
    float reach = sphere->m_radius + radius;
    if (normalSq < 0.0001f) {
        /* The motion runs along the axis. */
        float along = Dot(axis, toCenter) / (4.0f * (halfLength * halfLength));
        Fn8040Vector3 foot = axis * along;
        Fn8040Vector3 offset = toCenter - foot;
        if (fn_8040CF2C(offset) > reach * reach) {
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
    Fn8040Vector3 nearest = toCenter - normal * (distance / normalSq);
    if (distanceSq == reach * reach) {
        Fn8040Vector3 hitPoint;
        if (fn_800259C0(&nearest, motion, &axis, &hitPoint)) {
            *motion = hitPoint - nearest;
            if (info != NULL) {
                info->fn_8002B278(fn_8040CEE8(normal));
                info->fn_8002B29C(hitPoint + info->field_0x14 * radius + edge->start);
                info->field_0xC = sphere->m_radius;
                info->field_0x10 = 0.0f;
                info->field_0x34 = 0;
                info->field_0x2C = 0;
            }
            return true;
        }
        return false;
    }
    float rest = reach * reach - distanceSq;
    Fn8040Vector3 foot = axis * (Dot(axis, nearest) / (4.0f * (halfLength * halfLength)));
    Fn8040Vector3 offset = foot - nearest;
    float offsetSq = fn_8040CF2C(offset);
    if (rest >= offsetSq) {
        tangent = true;
    }
    fn_8040CE38(&offset, std::sqrt(rest / offsetSq));
    Fn8040Vector3 entry = nearest + offset;
    Fn8040Vector3 hitPoint;
    if (!tangent && fn_800259C0(&entry, motion, &axis, &hitPoint)) {
        *motion = hitPoint - entry;
        if (info != NULL) {
            info->fn_8002B278(fn_8040CEE8(toCenter + *motion - hitPoint));
            info->fn_8002B29C(hitPoint + info->field_0x14 * radius + edge->start);
            info->field_0xC = sphere->m_radius;
            info->field_0x10 = 0.0f;
            info->field_0x34 = 0;
            info->field_0x2C = 0;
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

void RangeCapsule::UnkSlot14() {}

void RangeCapsule::UnkSlot6(const UnkRotation3 *rotation) {
    m_capsule.m_rotation = *rotation;
    UnkSlot21();
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->UnkSlot7());
    }
}

void RangeCapsule::UnkSlot5(const Fn8040Vector3 *center) {
    m_capsule.m_center = fn_8001DFE8(center);
    UnkSlot21();
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->UnkSlot7());
    }
}

int RangeCapsule::UnkSlot3() {
    return m_capsule.field_0x20;
}

const UnkRotation3 *RangeCapsule::UnkSlot2() {
    return &m_capsule.m_rotation;
}

Fn8040Vector3 RangeCapsule::UnkSlot1() {
    return fn_800169F8(&m_capsule.m_center);
}

UnkRotation3 RangeCapsule::UnkSlot0() {
    if (!field_0x24.expired()) {
        boost::shared_ptr<CharaColli::CharaColliBase> owner(field_0x24);
        owner->UnkSlot29();
        return fn_80029418(&m_world, owner->UnkSlot7());
    }
    return fn_80029418(&m_world, m_capsule.field_0x20);
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
