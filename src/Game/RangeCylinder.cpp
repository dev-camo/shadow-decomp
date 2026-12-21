/* SonicteamUSA::System::Range::RangeCylinder (USA (GUPE8P) 0x80030ADC to 0x800348D4), followed in
 * the link by the next range's file. Besides the class's own functions it defines
 * UnkCylinder_80034854's constructor and the sine, cosine and two-component vector helpers that
 * other files call too.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/RangeCylinder.h"

#include "Game/CharaColliBase.h"
#include "Game/RangeBox.h"
#include "Game/RangeCapsule.h"
#include "Game/RangeSphere.h"
#include "Game/ToRwV3d.h"
#include "Game/UnkRangeDesc_80037668.h"
#include "Game/fn_8003B8F4.h"
#include "Game/fn_8040C340.h"
#include "Game/fn_8040CBF8.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

UnkCylinder_80034854::UnkCylinder_80034854(const Fn8040Vector3 *center,
                                           const UnkRotation3 *rotation, int arg2, float halfLength,
                                           float radius)
    : m_center(ToRwV3d(*center)), m_halfLength(halfLength), m_radius(radius), m_rotation(*rotation),
      field_0x20(arg2) {}

namespace SonicteamUSA {
namespace System {
namespace Range {

RangeCylinder::RangeCylinder(const UnkRangeDesc_80037668 &desc, const Fn8040Vector3 *position,
                             const UnkRotation3 *rotation, int order,
                             boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : RangeBase(3, *position, desc.field_0x8, desc.field_0xC, owner),
      m_cylinder(*static_cast<const UnkCylinder_80034854 *>(desc.shape.data)) {
    UnkSlot21();
    UnkSlot18(position, rotation, order);
    UnkSlot20();
}

RangeCylinder::~RangeCylinder() {}

namespace {

bool TestSphere(const RangeBase *range, const RangeBase *other);
bool TestCapsule(const RangeBase *range, const RangeBase *other);
bool TestCylinder(const RangeBase *range, const RangeBase *other);

/* The tests of a cylinder against another range, by the other range's kind: sphere (0), box (1),
 * capsule (2) and cylinder (3). The names are placeholders, inferred from the kinds they test
 * against. The const inputs are inferred from the loads of the cylinder dimensions
 * in TestCapsule and TestCylinder. */
bool (*s_tests[])(const RangeBase *range, const RangeBase *other) = {
    TestSphere,
    RangeCylinder::TestBox,
    TestCapsule,
    TestCylinder,
};

} // namespace

bool RangeCylinder::UnkSlot16(RangeBase *other) {
    return s_tests[other->field_0x14](this, other);
}

bool RangeCylinder::UnkSlot17(RangeBase *other, UnkProbeHitPart_8001E9E8 *info,
                              UnkProbeHitPart_8001E9E8 *otherInfo) {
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

bool RangeCylinder::UnkSlot10(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + field_0x10;
    if (fn_8003C660(&field_0x4, segment, NULL) > reach * reach) {
        return false;
    }
    return fn_800342C4(segment, info);
}

bool RangeCylinder::UnkSlot11(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + field_0x10;
    if (fn_80028F64(&field_0x4, segment, reach * reach, NULL, NULL)) {
        return fn_800342C4(segment, info);
    }
    return false;
}

bool RangeCylinder::fn_800342C4(const UnkSegment_80020A20 *segment,
                                UnkProbeHitPart_8001E9E8 *info) {
    /* The original computes the segment's direction too but does not use it. */
    Fn8040Vector3 motion(segment->end - segment->start);
    Fn8040Vector3 offset(segment->start - m_axis.start);
    Fn8040Vector3 axis(m_axis.end - m_axis.start);
    float along = fn_8040CF90(axis, offset);
    float radius = m_cylinder.GetRadius();
    if (along < 0.0f) {
        UnkBss_80570B50 cap(m_axis.start, fn_80016284(m_direction));
        Fn8040Vector3 hit;
        if (fn_8003BADC(segment, &cap, &hit)) {
            if (fn_8040D180(m_axis.start, hit) < radius * radius) {
                if (info != NULL) {
                    info->fn_8002B29C(hit);
                    info->field_0xC = fn_8040D1B4(&segment->start, &hit);
                    info->field_0x10 = info->fn_8002B270();
                    info->fn_8002B278(fn_80016284(m_direction));
                    info->field_0x2C = 0;
                }
                return true;
            }
            return fn_80033960(segment, info);
        }
        return false;
    }
    if (along > fn_8040CF90(axis, axis)) {
        UnkBss_80570B50 cap(m_axis.end, m_direction);
        Fn8040Vector3 hit;
        if (fn_8003BADC(segment, &cap, &hit)) {
            if (fn_8040D180(m_axis.end, hit) < radius * radius) {
                if (info != NULL) {
                    info->fn_8002B29C(hit);
                    info->field_0xC = fn_8040D1B4(&segment->start, &hit);
                    info->field_0x10 = info->fn_8002B270();
                    info->fn_8002B278(m_direction);
                    info->field_0x2C = 0;
                }
                return true;
            }
            return fn_80033960(segment, info);
        }
        return false;
    }
    return fn_80033960(segment, info);
}

bool RangeCylinder::UnkSlot12(const UnkSphere_80021C04 &sphere, UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + (sphere.m_radius + field_0x10);
    if (fn_8040D180(field_0x4, sphere.m_center) > reach * reach) {
        return false;
    }
    Fn8040Vector3 offset(sphere.m_center - m_axis.start);
    Fn8040Vector3 axis(m_axis.end - m_axis.start);
    float along = fn_8040CF90(axis, offset);
    float radius = m_cylinder.GetRadius();
    if (along < 0.0f) {
        /* Beyond the start: test the start cap's plane, then its rim. */
        UnkBss_80570B50 cap(m_axis.start, fn_80016284(m_direction));
        Fn8040Vector3 closest;
        float distance = fn_8040C340(&cap, &sphere.m_center, &closest);
        if (distance < sphere.m_radius) {
            float fromAxis = fn_8040D1B4(&m_axis.start, &closest);
            if (fromAxis < radius) {
                if (info != NULL) {
                    info->fn_8002B29C(closest);
                    info->field_0xC = distance;
                    info->field_0x10 = distance - sphere.m_radius;
                    info->field_0x2C = 0;
                    info->fn_8002B278(fn_80016284(m_direction));
                }
                return true;
            }
            if (fromAxis < radius + sphere.m_radius) {
                Fn8040Vector3 rim(m_axis.start + (closest - m_axis.start) * (radius / fromAxis));
                float rimSquared = fn_8040D180(sphere.m_center, rim);
                if (rimSquared < sphere.m_radius * sphere.m_radius) {
                    if (info != NULL) {
                        info->fn_8002B29C(rim);
                        info->field_0xC = std::sqrt(rimSquared);
                        info->field_0x10 = info->fn_8002B270() - sphere.m_radius;
                        info->field_0x2C = 1;
                        info->fn_8002B278(fn_8040CEE8(sphere.m_center - rim));
                        if (distance < fromAxis) {
                            info->fn_8002B24C(fn_8040CEE8(closest - m_axis.start));
                        } else {
                            info->fn_8002B24C(fn_80016284(m_direction));
                        }
                    }
                    return true;
                }
                return false;
            }
            return false;
        }
        return false;
    }
    if (along > fn_8040CF90(axis, axis)) {
        /* Beyond the end: the same for the end cap. */
        UnkBss_80570B50 cap(m_axis.end, m_direction);
        Fn8040Vector3 closest;
        float distance = fn_8040C340(&cap, &sphere.m_center, &closest);
        if (distance < sphere.m_radius) {
            float fromAxis = fn_8040D1B4(&m_axis.end, &closest);
            if (fromAxis < radius) {
                if (info != NULL) {
                    info->fn_8002B29C(closest);
                    info->field_0xC = distance;
                    info->field_0x10 = distance - sphere.m_radius;
                    info->field_0x2C = 0;
                    info->fn_8002B278(m_direction);
                }
                return true;
            }
            if (fromAxis < radius + sphere.m_radius) {
                Fn8040Vector3 rim(m_axis.end + (closest - m_axis.end) * (radius / fromAxis));
                float rimSquared = fn_8040D180(sphere.m_center, rim);
                if (rimSquared < sphere.m_radius * sphere.m_radius) {
                    if (info != NULL) {
                        info->fn_8002B29C(rim);
                        info->field_0xC = std::sqrt(rimSquared);
                        info->field_0x10 = info->fn_8002B270() - sphere.m_radius;
                        info->field_0x2C = 1;
                        info->fn_8002B278(fn_8040CEE8(sphere.m_center - rim));
                        if (distance < fromAxis) {
                            info->fn_8002B24C(fn_8040CEE8(closest - m_axis.end));
                        } else {
                            info->fn_8002B24C(m_direction);
                        }
                    }
                    return true;
                }
                return false;
            }
            return false;
        }
        return false;
    }
    /* Alongside the axis: test against the side. */
    Fn8040Vector3 foot(m_axis.start + axis * (along / fn_8040CF90(axis, axis)));
    float footSquared = fn_8040D180(sphere.m_center, foot);
    float outer = radius + sphere.m_radius;
    if (footSquared < radius * radius) {
        /* The centre is inside the cylinder. */
        if (info != NULL) {
            info->fn_8002B29C(sphere.m_center);
            info->field_0xC = 0.0f;
            info->field_0x10 = -sphere.m_radius - (radius - std::sqrt(footSquared));
            if (0.0f == footSquared) {
                info->field_0x2C = 4;
                info->fn_8002B278(lbl_80570C00);
            } else {
                info->field_0x2C = 3;
                info->fn_8002B278(fn_8040CEE8(sphere.m_center - foot));
            }
        }
        return true;
    }
    if (footSquared < outer * outer) {
        if (info != NULL) {
            Fn8040Vector3 normal(fn_8040CEE8(sphere.m_center - foot));
            info->fn_8002B29C(foot + normal * radius);
            info->fn_8002B278(normal);
            info->field_0xC = std::sqrt(footSquared) - radius;
            info->field_0x10 = std::sqrt(footSquared) - radius - sphere.m_radius;
            info->field_0x2C = 0;
        }
        return true;
    }
    return false;
}

bool RangeCylinder::fn_80033960(const UnkSegment_80020A20 *segment,
                                UnkProbeHitPart_8001E9E8 *info) {
    Fn8040Vector3 worldDelta(segment->end - segment->start);
    Fn8040Vector3 start(m_inverseWorld * segment->start);
    Fn8040Vector3 delta(fn_8040B618(m_inverseWorld, worldDelta));
    float radius = m_cylinder.GetRadius();
    if (start.x * start.x + start.y * start.y <= 1.0001f * (radius * radius)) {
        if (fn_8000A980(start.z) <= m_cylinder.GetHalfLength()) {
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
        if (root0 > 0.0f || root1 > 0.0f) {
            float t;
            if (root0 > 0.0f && root1 > 0.0f) {
                t = (root0 < root1) ? root0 : root1;
            } else if (root0 > 0.0f) {
                t = root0;
            } else {
                t = root1;
            }
            if (t > 1.0f) {
                return false;
            }
            Fn8040Vector3 point(start + delta * t);
            if (fn_8000A980(point.z) <= m_cylinder.GetHalfLength()) {
                if (info != NULL) {
                    info->fn_8002B29C(m_world * point);
                    info->field_0xC = t * fn_8040CF50(delta);
                    info->field_0x10 = info->fn_8002B270();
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

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

extern "C" Fn8040Vector2 fn_80033934(const Fn8040Vector2 &v, float scale) {
    return fn_8040CC1C(&v, scale);
}

extern "C" Fn8040Vector2 fn_80033908(const Fn8040Vector2 &left, const Fn8040Vector2 &right) {
    return fn_8040CC38(&left, &right);
}

extern "C" float fn_80033840(const Fn8040Vector2 *point, const Fn8040Vector2 *direction) {
    float along = -fn_8040CD20(point, direction);
    if (along > 0.0f) {
        float lengthSquared = fn_8040CD20(direction, direction);
        if (along >= lengthSquared) {
            const Fn8040Vector2 &end = fn_8040CC38(point, direction);
            return fn_8040CCD4(&end);
        }
        Fn8040Vector2 nearest(fn_80033908(*point, fn_80033934(*direction, along / lengthSquared)));
        return fn_8040CCD4(&nearest);
    }
    return fn_8040CCD4(point);
}

namespace SonicteamUSA {
namespace System {
namespace Range {

bool RangeCylinder::fn_80033548(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                                const Fn8040Vector3 *start, const Fn8040Vector3 *delta,
                                UnkProbeHitPart_8001E9E8 *info, float capZ) {
    /* Turn about the axis until the move has no x component; the centre then moves in the y-z
     * plane, along y = slope * z + offset, and meets the torus of the rim where a quartic in z
     * has a root. */
    float pitch;
    float roll;
    fn_8003B8F4(delta, &pitch, &roll);
    Fn8040Vector3 direction(fn_8040D044(*delta, -roll));
    Fn8040Vector3 position(fn_8040D044(*start, -roll));
    position.z -= capZ;

    float slope = direction.y / direction.z;
    float offset = position.y - slope * position.z;

    /* Let d be the distance from the cylinder axis. Contact with the rim satisfies
     * (d^2 + z^2 + R^2 - r^2)^2 = 4 R^2 d^2 for rim radius R and sphere radius r.
     * Substituting the line for y gives d^2 = slope^2 * z^2 + b * z + q, so the
     * left side is (a * z^2 + b * z + c)^2. */
    float a = slope * slope + 1.0f;
    float radiusSquared = m_cylinder.GetRadius() * m_cylinder.GetRadius();
    float q = offset * offset + position.x * position.x;
    float c = radiusSquared + q - sphere->m_radius * sphere->m_radius;
    float fourRadiusSquared = 4.0f * radiusSquared;
    float b = 2.0f * slope * offset;

    /* Divide the four lower coefficients by the leading coefficient a^2. */
    float scale = a * a;
    float cubic = 2.0f * a * b;
    float quadratic = b * b + (2.0f * c) * a - fourRadiusSquared * slope * slope;
    float linear = b * ((2.0f * c) - fourRadiusSquared);
    float constant = c * c - fourRadiusSquared * q;

    scale = 1.0f / scale;
    cubic *= scale;
    quadratic *= scale;
    linear *= scale;
    constant *= scale;

    float roots[4];
    if (fn_8003B03C(&roots[0], &roots[1], &roots[2], &roots[3], cubic, quadratic, linear,
                    constant)) {
        float t = 100.0f;
        for (int i = 0; i < 4; i++) {
            float candidate = (roots[i] - position.z) / direction.z;
            if (0.0f <= candidate && candidate <= 1.0f && candidate < t) {
                t = candidate;
            }
        }
        if (0.0f <= t && t <= 1.0f) {
            fn_8040CE38(motion, t);
            if (info != NULL) {
                Fn8040Vector3 point(*delta * t + *start);
                Fn8040Vector3 rim(point.x, point.y, 0.0f);
                rim = fn_8040CEE8(rim) * m_cylinder.GetRadius();
                rim.z = capZ;
                info->fn_8002B29C(m_world * rim);
                info->fn_8002B278(fn_8040B618(m_world, fn_8040CEE8(point - rim)));
                info->field_0xC = sphere->m_radius;
                info->field_0x10 = 0.0f;
                info->field_0x34 = 0;
                info->field_0x2C = 0;
            }
            return true;
        }
        return false;
    }
    return false;
}

bool RangeCylinder::fn_800333D8(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                                const Fn8040Vector3 *start, const Fn8040Vector3 *end,
                                const Fn8040Vector3 *delta, UnkProbeHitPart_8001E9E8 *info) {
    float gap = m_cylinder.GetHalfLength() - (start->z - sphere->m_radius - 0.001f);
    if (gap < 0.0f && end->z - sphere->m_radius - 0.001f < m_cylinder.GetHalfLength()) {
        float t;
        if (0.0f != delta->z) {
            t = gap / delta->z;
        } else {
            t = 0.0f;
        }
        Fn8040Vector3 point(*start + *delta * t);
        float reachSquared = 0.001f + m_cylinder.GetRadius();
        reachSquared *= reachSquared;
        if (point.x * point.x + point.y * point.y > reachSquared) {
            return false;
        }
        fn_8040CE38(motion, t);
        if (info != NULL) {
            info->fn_8002B278(m_direction);
            point.z -= sphere->m_radius;
            info->fn_8002B29C(m_world * point);
            info->field_0xC = sphere->m_radius;
            info->field_0x10 = 0.0f;
            info->field_0x34 = 0;
            info->field_0x2C = 0;
        }
        return true;
    }
    return false;
}

bool RangeCylinder::fn_80033258(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                                const Fn8040Vector3 *start, const Fn8040Vector3 *end,
                                const Fn8040Vector3 *delta, UnkProbeHitPart_8001E9E8 *info) {
    float gap = -m_cylinder.GetHalfLength() - (0.001f + (start->z + sphere->m_radius));
    if (gap > 0.0f && -m_cylinder.GetHalfLength() < 0.001f + (end->z + sphere->m_radius)) {
        float t;
        if (0.0f != delta->z) {
            t = gap / delta->z;
        } else {
            t = 0.0f;
        }
        Fn8040Vector3 point(*start + *delta * t);
        float reachSquared = 0.001f + m_cylinder.GetRadius();
        reachSquared *= reachSquared;
        if (point.x * point.x + point.y * point.y > reachSquared) {
            return false;
        }
        fn_8040CE38(motion, t);
        if (info != NULL) {
            info->fn_8002B278(fn_80016284(m_direction));
            point.z += sphere->m_radius;
            info->fn_8002B29C(m_world * point);
            info->field_0xC = sphere->m_radius;
            info->field_0x10 = 0.0f;
            info->field_0x34 = 0;
            info->field_0x2C = 0;
        }
        return true;
    }
    return false;
}

bool RangeCylinder::UnkSlot13(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                              UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + (sphere->m_radius + field_0x10);
    UnkSegment_80020A20 sweep(sphere->m_center, sphere->m_center + *motion);
    if (fn_8003C660(&field_0x4, &sweep, NULL) > reach * reach) {
        return false;
    }
    Fn8040Vector3 start(m_inverseWorld * sphere->m_center);
    Fn8040Vector3 delta(fn_8040B618(m_inverseWorld, *motion));
    Fn8040Vector3 end(start + delta);
    if ((0.001f + (start.z + sphere->m_radius) < -m_cylinder.GetHalfLength() &&
         0.001f + (end.z + sphere->m_radius) < -m_cylinder.GetHalfLength()) ||
        (m_cylinder.GetHalfLength() < start.z - sphere->m_radius - 0.001f &&
         m_cylinder.GetHalfLength() < end.z - sphere->m_radius - 0.001f)) {
        return false;
    }
    Fn8040Vector2 startAcross(start.x, start.y);
    float sideReach = 0.001f + (sphere->m_radius + m_cylinder.GetRadius());
    Fn8040Vector2 deltaAcross(delta.x, delta.y);
    if (fn_80033840(&startAcross, &deltaAcross) > sideReach * sideReach) {
        return false;
    }
    /* The original computes this squared distance but does not use it. */
    float startSquared = fn_8040CCD4(&startAcross);
    if (UnkSlot12(*sphere, info)) {
        fn_8040CE60(motion);
        return true;
    }
    float radiusSquared = m_cylinder.GetRadius() * m_cylinder.GetRadius();
    Fn8040Vector2 startInside(start.x, start.y);
    if (fn_8040CCD4(&startInside) <= radiusSquared) {
        Fn8040Vector2 endInside(end.x, end.y);
        if (fn_8040CCD4(&endInside) <= radiusSquared) {
            /* Inside the side all the way: only a cap can be hit. */
            if (delta.z < 0.0f) {
                return fn_800333D8(sphere, motion, &start, &end, &delta, info);
            }
            return fn_80033258(sphere, motion, &start, &end, &delta, info);
        }
    }
    if (fn_8000A980(delta.x) < 0.0001f && fn_8000A980(delta.y) < 0.0001f) {
        /* Moving along the axis: only a rim can be hit. */
        if (start.z > 0.0f && delta.z < 0.0f) {
            return fn_80033548(sphere, motion, &start, &delta, info, m_cylinder.GetHalfLength());
        }
        if (start.z < 0.0f && delta.z > 0.0f) {
            return fn_80033548(sphere, motion, &start, &delta, info, -m_cylinder.GetHalfLength());
        }
    } else {
        float outerSquared = 0.001f + (sphere->m_radius + m_cylinder.GetRadius());
        outerSquared *= outerSquared;
        Fn8040Vector2 startOutside(start.x, start.y);
        if (fn_8040CCD4(&startOutside) >= outerSquared) {
            float root0;
            float root1;
            if (fn_8003B7AC(&root0, &root1, delta.x * delta.x + delta.y * delta.y,
                            2.0f * (start.x * delta.x + start.y * delta.y),
                            start.x * start.x + start.y * start.y - outerSquared)) {
                if (root0 > 0.0f || root1 > 0.0f) {
                    float t;
                    if (root0 > 0.0f && root1 > 0.0f) {
                        t = (root0 < root1) ? root0 : root1;
                    } else if (root0 > 0.0f) {
                        t = root0;
                    } else {
                        t = root1;
                    }
                    if (t > 1.0f) {
                        return false;
                    }
                    Fn8040Vector3 point(start + delta * t);
                    if (fn_8000A980(point.z) <= m_cylinder.GetHalfLength()) {
                        fn_8040CE38(motion, t);
                        if (info != NULL) {
                            Fn8040Vector3 normal(
                                fn_8040CEE8(Fn8040Vector3(point.x, point.y, 0.0f)));
                            Fn8040Vector3 contact(normal * m_cylinder.GetRadius());
                            contact.z = point.z;
                            info->fn_8002B29C(m_world * contact);
                            info->field_0xC = sphere->m_radius;
                            info->field_0x10 = 0.0f;
                            info->fn_8002B278(fn_8040B618(m_world, normal));
                            info->field_0x34 = 0;
                            info->field_0x2C = 0;
                        }
                        return true;
                    }
                    return fn_80032B54(sphere, motion, &start, &end, &delta, info);
                }
                return false;
            }
            return false;
        }
        return fn_80032B54(sphere, motion, &start, &end, &delta, info);
    }
    return false;
}

bool RangeCylinder::fn_80032B54(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                                const Fn8040Vector3 *start, const Fn8040Vector3 *end,
                                const Fn8040Vector3 *delta, UnkProbeHitPart_8001E9E8 *info) {
    if (m_cylinder.GetHalfLength() < 0.001f + (start->z + sphere->m_radius) &&
        end->z - sphere->m_radius - 0.001f < m_cylinder.GetHalfLength()) {
        if (m_cylinder.GetHalfLength() < start->z - sphere->m_radius - 0.001f && delta->z < 0.0f &&
            fn_800333D8(sphere, motion, start, end, delta, info)) {
            return true;
        }
        return fn_80033548(sphere, motion, start, delta, info, m_cylinder.GetHalfLength());
    }
    if (-m_cylinder.GetHalfLength() > start->z - sphere->m_radius - 0.001f &&
        -m_cylinder.GetHalfLength() < 0.001f + (end->z + sphere->m_radius)) {
        if (-m_cylinder.GetHalfLength() > 0.001f + (start->z + sphere->m_radius) &&
            delta->z > 0.0f && fn_80033258(sphere, motion, start, end, delta, info)) {
            return true;
        }
        return fn_80033548(sphere, motion, start, delta, info, -m_cylinder.GetHalfLength());
    }
    return false;
}

void RangeCylinder::UnkSlot18(const Fn8040Vector3 *position, const UnkRotation3 *rotation,
                              int arg2) {
    m_world = fn_8040B034(*position);
    fn_8001E070(&m_world, rotation, arg2);
    m_world *= fn_8040B034(UnkSlot1());
    fn_8001E070(&m_world, UnkSlot2(), UnkSlot3());
    field_0x4.x = *fn_8040C17C(&m_world, 0, 3);
    field_0x4.y = *fn_8040C17C(&m_world, 1, 3);
    field_0x4.z = *fn_8040C17C(&m_world, 2, 3);
    m_inverseWorld = fn_8040BEF8(&m_world);
    fn_8003286C();
}

void RangeCylinder::UnkSlot19(const Fn8040Matrix34 *matrix) {
    m_world = fn_8001E044(*matrix, fn_8040B034(UnkSlot1()));
    fn_8001E070(&m_world, UnkSlot2(), UnkSlot3());
    field_0x4.x = *fn_8040C17C(&m_world, 0, 3);
    field_0x4.y = *fn_8040C17C(&m_world, 1, 3);
    field_0x4.z = *fn_8040C17C(&m_world, 2, 3);
    m_inverseWorld = fn_8040BEF8(&m_world);
    fn_8003286C();
}

float RangeCylinder::fn_80032914() {
    return m_cylinder.GetHalfLength();
}

void RangeCylinder::fn_8003286C() {
    Fn8040Vector3 axis(0.0f, 0.0f, fn_80032914());
    axis = fn_8040B618(m_world, axis);
    m_axis.start = field_0x4 - axis;
    m_axis.end = field_0x4 + axis;
    m_direction = fn_8040CEE8(axis);
}

void RangeCylinder::UnkSlot20() {
    float halfLength = m_cylinder.GetHalfLength();
    float radius = m_cylinder.GetRadius();
    field_0x10 = std::sqrt(halfLength * halfLength + radius * radius);
}

void RangeCylinder::UnkSlot7(const Fn8040Vector3 *vector) {
    Fn8040Vector3 center = UnkSlot1();
    center.x *= vector->x;
    center.y *= vector->y;
    center.z *= vector->z;
    UnkSlot5(&center);
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->UnkSlot7());
    } else {
        fn_8003286C();
    }
    UnkSlot8(vector->x * m_cylinder.GetRadius(), 0.0f, vector->z * m_cylinder.GetHalfLength());
}

void RangeCylinder::UnkSlot4(float *out0, float *out1, float *out2) {
    if (out0 != NULL) {
        *out0 = m_cylinder.GetRadius();
    }
    if (out2 != NULL) {
        *out2 = m_cylinder.GetHalfLength();
    }
}

void RangeCylinder::UnkSlot8(float x, float y, float z) {
    m_cylinder.m_radius = x;
    m_cylinder.m_halfLength = z;
    UnkSlot20();
}

namespace {

bool TestSphere(const RangeBase *range, const RangeBase *other) {
    const RangeCylinder *cylinder = static_cast<const RangeCylinder *>(range);
    const RangeSphere *sphere = static_cast<const RangeSphere *>(other);
    if (cylinder->fn_80029118(sphere)) {
        UnkSphere_80021C04 bounds(&sphere->field_0x4, sphere->UnkSlot22());
        /* Matching workaround: the table receives UnkSlot16's mutable this. This virtual
         * test only reads the cylinder. Making UnkSlot12 const changes two instructions in
         * RangeCapsule::UnkSlot12 and four in RangeBox::fn_8002A704. Revisit when a const
         * slot keeps both matches. */
        return const_cast<RangeCylinder *>(cylinder)->UnkSlot12(bounds, NULL);
    }
    return false;
}

} // namespace

bool RangeCylinder::TestBox(const RangeBase *range, const RangeBase *other) {
    const RangeCylinder *cylinder = static_cast<const RangeCylinder *>(range);
    const RangeBox *box = static_cast<const RangeBox *>(other);
    if (cylinder->fn_80029118(box)) {
        /* As in TestCylinder, the cylinder is first turned about its axis until the box's centre
         * lies in its x-z plane. */
        Fn8040Vector3 offset =
            fn_8040B618(cylinder->m_inverseWorld, box->field_0x4 - cylinder->field_0x4);
        float angle;
        if (fn_8000A980(offset.x) > 0.0001f) {
            angle = fn_80016260(offset.y, offset.x);
        } else {
            angle = 0.0f;
        }
        Fn8040Matrix34 rotation = fn_8001E044(fn_8040B0C0(-angle), cylinder->m_inverseWorld);
        offset = fn_8040B618(rotation, box->field_0x4 - cylinder->field_0x4);
        /* The box's axes in the turned space, then the separating axis test. */
        rotation *= *box->fn_8002A674();
        Fn8040Vector3 axisX(rotation.values[0][0], rotation.values[1][0], rotation.values[2][0]);
        Fn8040Vector3 axisY(rotation.values[0][1], rotation.values[1][1], rotation.values[2][1]);
        Fn8040Vector3 axisZ(rotation.values[0][2], rotation.values[1][2], rotation.values[2][2]);
        Fn8040Vector3 halfSize(box->fn_8002988C());
        float h = cylinder->m_cylinder.GetHalfLength();
        float r = cylinder->m_cylinder.GetRadius();
        float sine;
        float cosine;
        float distance;

        if (fn_8000A980(offset.x) >
            0.001f + (r + halfSize.x * fn_8000A980(axisX.x) + halfSize.y * fn_8000A980(axisY.x) +
                      halfSize.z * fn_8000A980(axisZ.x))) {
            return false;
        }

        if (fn_8000A980(offset.z) >
            0.001f + (h + halfSize.x * fn_8000A980(axisX.z) + halfSize.y * fn_8000A980(axisY.z) +
                      halfSize.z * fn_8000A980(axisZ.z))) {
            return false;
        }

        fn_80031504(&sine, &cosine, axisX.y, axisX.x);
        distance = Dot(offset, axisX);
        if (fn_8000A980(distance) >
            0.001f +
                (halfSize.x + r * (fn_8000A980(cosine * axisX.x) + fn_8000A980(sine * axisX.y)) +
                 h * fn_8000A980(axisX.z))) {
            return false;
        }

        fn_80031504(&sine, &cosine, axisY.y, axisY.x);
        distance = Dot(offset, axisY);
        if (fn_8000A980(distance) >
            0.001f +
                (halfSize.y + r * (fn_8000A980(cosine * axisY.x) + fn_8000A980(sine * axisY.y)) +
                 h * fn_8000A980(axisY.z))) {
            return false;
        }

        fn_80031504(&sine, &cosine, axisZ.y, axisZ.x);
        distance = Dot(offset, axisZ);
        if (fn_8000A980(distance) >
            0.001f +
                (halfSize.z + r * (fn_8000A980(cosine * axisZ.x) + fn_8000A980(sine * axisZ.y)) +
                 h * fn_8000A980(axisZ.z))) {
            return false;
        }

        if (fn_8000A980(-offset.z * axisX.x + offset.x * axisX.z) >
            0.001f + (r * fn_8000A980(axisX.z) + h * fn_8000A980(axisX.x) +
                      halfSize.y * fn_8000A980(axisZ.y) + halfSize.z * fn_8000A980(axisY.y))) {
            return false;
        }

        if (fn_8000A980(-offset.z * axisY.x + offset.x * axisY.z) >
            0.001f + (r * fn_8000A980(axisY.z) + h * fn_8000A980(axisY.x) +
                      halfSize.z * fn_8000A980(axisX.y) + halfSize.x * fn_8000A980(axisZ.y))) {
            return false;
        }

        if (fn_8000A980(-offset.z * axisZ.x + offset.x * axisZ.z) >
            0.001f + (r * fn_8000A980(axisZ.z) + h * fn_8000A980(axisZ.x) +
                      halfSize.x * fn_8000A980(axisY.y) + halfSize.y * fn_8000A980(axisX.y))) {
            return false;
        }

        fn_80031504(&sine, &cosine, axisX.x, -axisX.y);
        if (fn_8000A980(-offset.x * axisX.y + offset.y * axisX.x) >
            0.001f + (r * (fn_8000A980(cosine * axisX.y) + fn_8000A980(sine * axisX.x)) +
                      halfSize.y * fn_8000A980(axisZ.z) + halfSize.z * fn_8000A980(axisY.z))) {
            return false;
        }

        fn_80031504(&sine, &cosine, axisY.x, -axisY.y);
        if (fn_8000A980(-offset.x * axisY.y + offset.y * axisY.x) >
            0.001f + (r * (fn_8000A980(cosine * axisY.y) + fn_8000A980(sine * axisY.x)) +
                      halfSize.z * fn_8000A980(axisX.z) + halfSize.x * fn_8000A980(axisZ.z))) {
            return false;
        }

        fn_80031504(&sine, &cosine, axisZ.x, -axisZ.y);
        return !(fn_8000A980(-offset.x * axisZ.y + offset.y * axisZ.x) >
                 0.001f + (r * (fn_8000A980(cosine * axisZ.y) + fn_8000A980(sine * axisZ.x)) +
                           halfSize.x * fn_8000A980(axisY.z) + halfSize.y * fn_8000A980(axisX.z)));
    }
    return false;
}

const Fn8040Matrix34 *RangeCapsule::fn_80031EE4() const {
    return &m_world;
}

namespace {

bool TestCapsule(const RangeBase *range, const RangeBase *other) {
    /* Declaring capsuleEnd at its first use swaps r30 and r31 in 15 instructions. */
    const Fn8040Vector3 *capsuleEnd;

    const RangeCylinder *cylinder = static_cast<const RangeCylinder *>(range);
    const RangeCapsule *capsule = static_cast<const RangeCapsule *>(other);
    if (cylinder->fn_80029118(capsule)) {
        /* As in TestCylinder: the cylinder is turned about its axis until the capsule's centre
         * lies in its x-z plane, and the capsule about its own axis likewise. */
        Fn8040Vector3 offset =
            fn_8040B618(cylinder->m_inverseWorld, capsule->field_0x4 - cylinder->field_0x4);
        float angle;
        if (fn_8000A980(offset.x) > 0.0001f) {
            angle = fn_80016260(offset.y, offset.x);
        } else {
            angle = 0.0f;
        }
        Fn8040Vector3 otherOffset =
            fn_8040B618(capsule->m_inverseWorld, cylinder->field_0x4 - capsule->field_0x4);
        float otherAngle;
        if (fn_8000A980(otherOffset.x) > 0.0001f) {
            otherAngle = fn_80016260(otherOffset.y, otherOffset.x);
        } else {
            otherAngle = 0.0f;
        }
        Fn8040Matrix34 rotation = fn_8001E044(fn_8040B0C0(-angle), cylinder->m_inverseWorld);
        offset = fn_8040B618(rotation, capsule->field_0x4 - cylinder->field_0x4);
        /* The capsule's axes in the turned space, then the separating axis test of the
         * cylinder against the capsule's cylinder part (its segment widened by its radius). */
        rotation *= fn_8001E044(*capsule->fn_80031EE4(), fn_8040B0C0(otherAngle));
        Fn8040Vector3 axisX(rotation.values[0][0], rotation.values[1][0], rotation.values[2][0]);
        Fn8040Vector3 axisY(rotation.values[0][1], rotation.values[1][1], rotation.values[2][1]);
        Fn8040Vector3 axisZ(rotation.values[0][2], rotation.values[1][2], rotation.values[2][2]);
        float h = cylinder->m_cylinder.GetHalfLength();
        float r = cylinder->m_cylinder.GetRadius();
        float otherH = capsule->m_capsule.GetHalfLength();
        float otherR = capsule->m_capsule.GetRadius();
        float sine;
        float cosine;
        float length;

        if (fn_8000A980(offset.x) > 0.001f + (r + otherR + otherH * fn_8000A980(axisZ.x))) {
            return false;
        }

        if (fn_8000A980(offset.z) > 0.001f + (h + otherR + otherH * fn_8000A980(axisZ.z))) {
            return false;
        }

        fn_80031504(&sine, &cosine, axisX.y, axisX.x);
        float distance = Dot(offset, axisX);
        if (fn_8000A980(distance) >
            0.001f + (otherR + r * (fn_8000A980(cosine * axisX.x) + fn_8000A980(sine * axisX.y)) +
                      h * fn_8000A980(axisX.z))) {
            return false;
        }

        fn_80031504(&sine, &cosine, axisZ.y, axisZ.x);
        distance = Dot(offset, axisZ);
        if (fn_8000A980(distance) >
            0.001f + (otherH + otherR +
                      r * (fn_8000A980(cosine * axisZ.x) + fn_8000A980(sine * axisZ.y)) +
                      h * fn_8000A980(axisZ.z))) {
            return false;
        }

        length = std::sqrt(axisY.x * axisY.x + axisY.z * axisY.z);
        if (fn_8000A980(-offset.z * axisY.x + offset.x * axisY.z) >
            0.001f + (r * fn_8000A980(axisY.z) + h * fn_8000A980(axisY.x) +
                      otherH * fn_8000A980(axisX.y) + otherR * length)) {
            return false;
        }

        length = std::sqrt(axisZ.z * axisZ.z + axisZ.x * axisZ.x);
        if (fn_8000A980(-offset.z * axisZ.x + offset.x * axisZ.z) >
            0.001f + (r * fn_8000A980(axisZ.z) + h * fn_8000A980(axisZ.x) + otherR * length)) {
            return false;
        }

        length = std::sqrt(axisY.x * axisY.x + axisY.y * axisY.y);
        fn_80031504(&sine, &cosine, axisY.x, -axisY.y);
        if (fn_8000A980(-offset.x * axisY.y + offset.y * axisY.x) >
            0.001f + (r * (fn_8000A980(cosine * axisY.y) + fn_8000A980(sine * axisY.x)) +
                      otherH * fn_8000A980(axisX.z) + otherR * length)) {
            return false;
        }

        length = std::sqrt(axisZ.y * axisZ.y + axisZ.x * axisZ.x);
        fn_80031504(&sine, &cosine, axisZ.x, -axisZ.y);
        if (fn_8000A980(-offset.x * axisZ.y + offset.y * axisZ.x) >
            0.001f + (r * (fn_8000A980(cosine * axisZ.y) + fn_8000A980(sine * axisZ.x)) +
                      otherR * length)) {
            return false;
        }

        /* The capsule's end spheres against the cylinder's nearer cap: the point of the cap's
         * rim nearest each end, and the end's offset from that point measured along the cap's
         * axis, the rim direction and the centre offset. */
        offset = capsule->m_axis.start - cylinder->field_0x4;
        float along = Dot(offset, cylinder->m_direction);
        /* As with the radius below, the first end uses the getters and the second uses
         * the saved dimensions. The negative arm copies the half length before negation. */
        Fn8040Vector3 capCenter =
            cylinder->m_direction * (along > 0.0f ? cylinder->m_cylinder.GetHalfLength()
                                                  : -cylinder->m_cylinder.GetHalfLength());
        Fn8040Vector3 rim = fn_8040CFB8(capCenter, offset);
        /* The original tests whether the end lies on the cylinder's axis here but does nothing
         * with the result. */
        if (fn_8000A980(rim.x) < 0.001f && fn_8000A980(rim.y) < 0.001f &&
            fn_8000A980(rim.z) < 0.001f) {
        }
        rim = fn_8040CEE8(fn_8040CFB8(rim, capCenter)) * cylinder->m_cylinder.GetRadius();
        Fn8040Vector3 rimPoint = cylinder->field_0x4 + capCenter + rim;
        Fn8040Vector3 toEnd = capsule->m_axis.start - rimPoint;
        if (Dot(toEnd, capsule->m_direction) > -0.001f) {
            fn_8040CE74(&toEnd);
            float alongAxis = Dot(toEnd, capCenter);
            float alongRim = Dot(toEnd, rim);
            float alongOffset = Dot(toEnd, offset);
            if (fn_8000A980(alongOffset) >
                0.001f + (otherR + (fn_8000A980(alongRim) + fn_8000A980(alongAxis)))) {
                return false;
            }
        }

        capsuleEnd = &capsule->m_axis.end;
        offset = *capsuleEnd - cylinder->field_0x4;
        along = Dot(offset, cylinder->m_direction);
        capCenter = cylinder->m_direction * (along > 0.0f ? h : -h);
        rim = fn_8040CFB8(capCenter, offset);
        if (fn_8000A980(rim.x) < 0.001f && fn_8000A980(rim.y) < 0.001f &&
            fn_8000A980(rim.z) < 0.001f) {
        }
        rim = fn_8040CEE8(fn_8040CFB8(rim, capCenter)) * r;
        rimPoint = cylinder->field_0x4 + capCenter + rim;
        toEnd = *capsuleEnd - rimPoint;
        if (Dot(toEnd, capsule->m_direction) < 0.001f) {
            fn_8040CE74(&toEnd);
            float alongAxis = Dot(toEnd, capCenter);
            float alongRim = Dot(toEnd, rim);
            float alongOffset = Dot(toEnd, offset);
            if (fn_8000A980(alongOffset) >
                0.001f + (otherR + (fn_8000A980(alongRim) + fn_8000A980(alongAxis)))) {
                return false;
            }
        }
        return true;
    }
    return false;
}

} // namespace

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

extern "C" void fn_80031568(float *sine, float *cosine, float angle) {
    *sine = sin(angle);
    *cosine = cos(angle);
}

/* Stores the sine and cosine of the angle of the vector (x, y) (fn_80016260) through sine and
 * cosine; along the x axis (y equal to 0) the cosine is 0 and the sine 1, or 0 when x is 0 too
 * (0x80031504; placeholder name, behaviour from its body). */
extern "C" void fn_80031504(float *sine, float *cosine, float x, float y) {
    if (y == 0.0f) {
        *cosine = 0.0f;
        *sine = (x == 0.0f) ? 0.0f : 1.0f;
        return;
    }
    fn_80031568(sine, cosine, fn_80016260(x, y));
}

namespace SonicteamUSA {
namespace System {
namespace Range {

const Fn8040Matrix34 *RangeCylinder::fn_800314FC() const {
    return &m_world;
}

namespace {

bool TestCylinder(const RangeBase *range, const RangeBase *other) {
    const RangeCylinder *cylinder = static_cast<const RangeCylinder *>(range);
    const RangeCylinder *otherCylinder = static_cast<const RangeCylinder *>(other);
    if (cylinder->fn_80029118(otherCylinder)) {
        /* Both cylinders are round about their axes (local z), so each is first turned about its
         * axis until the other's centre lies in its x-z plane. */
        Fn8040Vector3 offset =
            fn_8040B618(cylinder->m_inverseWorld, otherCylinder->field_0x4 - cylinder->field_0x4);
        float angle;
        if (fn_8000A980(offset.x) > 0.0001f) {
            angle = fn_80016260(offset.y, offset.x);
        } else {
            angle = 0.0f;
        }
        Fn8040Vector3 otherOffset = fn_8040B618(otherCylinder->m_inverseWorld,
                                                cylinder->field_0x4 - otherCylinder->field_0x4);
        float otherAngle;
        if (fn_8000A980(otherOffset.x) > 0.0001f) {
            otherAngle = fn_80016260(otherOffset.y, otherOffset.x);
        } else {
            otherAngle = 0.0f;
        }
        Fn8040Matrix34 rotation = fn_8001E044(fn_8040B0C0(-angle), cylinder->m_inverseWorld);
        offset = fn_8040B618(rotation, otherCylinder->field_0x4 - cylinder->field_0x4);
        /* The other cylinder's axes in the turned space, then the separating axis test. A disc
         * of radius r reaches r * (|cosine * a| + |sine * b|) along an axis, with the sine and
         * cosine of the angle of the axis's components in the disc's plane (fn_80031504). */
        rotation *= fn_8001E044(*otherCylinder->fn_800314FC(), fn_8040B0C0(otherAngle));
        Fn8040Vector3 axisX(rotation.values[0][0], rotation.values[1][0], rotation.values[2][0]);
        Fn8040Vector3 axisY(rotation.values[0][1], rotation.values[1][1], rotation.values[2][1]);
        Fn8040Vector3 axisZ(rotation.values[0][2], rotation.values[1][2], rotation.values[2][2]);
        float h = cylinder->m_cylinder.GetHalfLength();
        float r = cylinder->m_cylinder.GetRadius();
        float otherH = otherCylinder->m_cylinder.GetHalfLength();
        float otherR = otherCylinder->m_cylinder.GetRadius();
        float sine0;
        float cosine0;
        float sine1;
        float cosine1;

        fn_80031504(&sine0, &cosine0, axisY.x, axisX.x);
        if (fn_8000A980(offset.x) >
            0.001f + (r + otherR * (fn_8000A980(cosine0 * axisX.x) + fn_8000A980(sine0 * axisY.x)) +
                      otherH * fn_8000A980(axisZ.x))) {
            return false;
        }

        fn_80031504(&sine0, &cosine0, axisY.z, axisX.z);
        if (fn_8000A980(offset.z) >
            0.001f + (h + otherR * (fn_8000A980(cosine0 * axisX.z) + fn_8000A980(sine0 * axisY.z)) +
                      otherH * fn_8000A980(axisZ.z))) {
            return false;
        }

        fn_80031504(&sine1, &cosine1, axisX.y, axisX.x);
        float distance = Dot(offset, axisX);
        if (fn_8000A980(distance) >
            0.001f + (otherR + r * (fn_8000A980(cosine1 * axisX.x) + fn_8000A980(sine1 * axisX.y)) +
                      h * fn_8000A980(axisX.z))) {
            return false;
        }

        fn_80031504(&sine1, &cosine1, axisZ.y, axisZ.x);
        distance = Dot(offset, axisZ);
        if (fn_8000A980(distance) >
            0.001f + (otherH + r * (fn_8000A980(cosine1 * axisZ.x) + fn_8000A980(sine1 * axisZ.y)) +
                      h * fn_8000A980(axisZ.z))) {
            return false;
        }

        cosine0 = (0.0f == axisX.x * axisY.z + axisX.z * -axisY.x) ? 0.0f : 1.0f;
        if (fn_8000A980(-offset.z * axisY.x + offset.x * axisY.z) >
            0.001f + (r * fn_8000A980(axisY.z) + h * fn_8000A980(axisY.x) +
                      otherH * fn_8000A980(axisX.y) + otherR * fn_8000A980(cosine0 * axisZ.y))) {
            return false;
        }

        fn_80031504(&sine0, &cosine0, axisY.x * axisZ.z + axisY.z * -axisZ.x,
                    axisX.x * axisZ.z + axisX.z * -axisZ.x);
        if (fn_8000A980(-offset.z * axisZ.x + offset.x * axisZ.z) >
            0.001f + (r * fn_8000A980(axisZ.z) + h * fn_8000A980(axisZ.x) +
                      otherR * (fn_8000A980(cosine0 * axisY.y) + fn_8000A980(sine0 * axisX.y)))) {
            return false;
        }

        fn_80031504(&sine1, &cosine1, axisY.x, -axisY.y);
        cosine0 = (0.0f == axisX.x * -axisY.y + axisX.y * axisY.x) ? 0.0f : 1.0f;
        if (fn_8000A980(-offset.x * axisY.y + offset.y * axisY.x) >
            0.001f + (r * (fn_8000A980(cosine1) * fn_8000A980(axisY.y) +
                           fn_8000A980(sine1) * fn_8000A980(axisY.x)) +
                      otherH * fn_8000A980(axisX.z) + otherR * cosine0 * fn_8000A980(axisZ.z))) {
            return false;
        }

        fn_80031504(&sine1, &cosine1, axisZ.x, -axisZ.y);
        fn_80031504(&sine0, &cosine0, axisY.x * -axisZ.y + axisY.y * axisZ.x,
                    axisX.x * -axisZ.y + axisX.y * axisZ.x);
        return !(fn_8000A980(-offset.x * axisZ.y + offset.y * axisZ.x) >
                 0.001f +
                     (r * (fn_8000A980(cosine1) * fn_8000A980(axisZ.y) +
                           fn_8000A980(sine1) * fn_8000A980(axisZ.x)) +
                      otherR * (fn_8000A980(cosine0 * axisY.z) + fn_8000A980(sine0 * axisX.z))));
    }
    return false;
}

} // namespace

void RangeCylinder::UnkSlot14() {}

void RangeCylinder::UnkSlot6(const UnkRotation3 *rotation) {
    m_cylinder.m_rotation = *rotation;
    UnkSlot21();
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->UnkSlot7());
    }
}

void RangeCylinder::UnkSlot5(const Fn8040Vector3 *center) {
    m_cylinder.m_center = fn_8001DFE8(*center);
    UnkSlot21();
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->UnkSlot7());
    }
}

int RangeCylinder::UnkSlot3() {
    return m_cylinder.field_0x20;
}

const UnkRotation3 *RangeCylinder::UnkSlot2() {
    return &m_cylinder.m_rotation;
}

Fn8040Vector3 RangeCylinder::UnkSlot1() {
    return fn_800169F8(&m_cylinder.m_center);
}

UnkRotation3 RangeCylinder::UnkSlot0() {
    if (!field_0x24.expired()) {
        boost::shared_ptr<CharaColli::CharaColliBase> owner(field_0x24);
        owner->UnkSlot29();
        return fn_80029418(&m_world, owner->UnkSlot7());
    }
    return fn_80029418(&m_world, m_cylinder.field_0x20);
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
