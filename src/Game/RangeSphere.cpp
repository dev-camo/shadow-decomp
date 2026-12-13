/* SonicteamUSA::System::Range::RangeSphere (USA (GUPE8P) 0x80034AD4 to 0x80035D84), followed in
 * the link by RangeTriangle's file. Besides the class's own functions it defines
 * UnkSphere_80035CEC's constructor, the sphere tests that RangeBox's and RangeCapsule's files call
 * too (fn_80034C1C, fn_80035010, fn_800356A4 and fn_80035840) and g_emptyOwner.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/RangeSphere.h"

#include "Game/CharaColliBase.h"
#include "Game/ToRwV3d.h"
#include "Game/UnkRangeDesc_80037668.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> g_emptyOwner;

UnkSphere_80035CEC::UnkSphere_80035CEC(const Fn8040Vector3 &center, float radius)
    : m_center(ToRwV3d(center)), m_radius(radius) {}

namespace SonicteamUSA {
namespace System {
namespace Range {

namespace {

bool TestSphere(RangeBase *range, RangeBase *other);

/* The tests of UnkSlot16, by the other range's kind (RangeBase's word at 0x14). TestSphere is a
 * placeholder name, inferred from the kind it tests against. */
bool (*s_tests[])(RangeBase *range, RangeBase *other) = {TestSphere};

} // namespace

RangeSphere::RangeSphere(const UnkRangeDesc_80037668 &desc, const Fn8040Vector3 *position,
                         boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : RangeBase(0, *position, desc.field_0x8, desc.field_0xC, owner),
      field_0x2C(*static_cast<const UnkSphere_80035CEC *>(desc.shape.data)) {
    UnkSlot21();
    UnkSlot18(position, &lbl_805E07B8, 0);
    UnkSlot20();
}

RangeSphere::~RangeSphere() {}

bool RangeSphere::UnkSlot16(RangeBase *other) {
    return s_tests[other->field_0x14](this, other);
}

bool RangeSphere::UnkSlot17(RangeBase *other, UnkProbeHitPart_8001E9E8 *info,
                            UnkProbeHitPart_8001E9E8 *otherInfo) {
    switch (other->field_0x14) {
    case 0: {
        bool hit = false;
        /* Matching workaround: the spheres are temporaries whose addresses are passed directly
         * (MWCC extension), as in RangeBox::UnkSlot17: the original calls the out-of-line
         * constructor (calls at USA (GUPE8P) 0x80035AE0 and 0x80035B38) and passes the pointer it
         * returns. Revisit if UnkSlot12 is found to take a reference. */
        if (info != NULL) {
            hit = other->UnkSlot12(&UnkSphere_80021C04(&field_0x4, UnkSlot22()), info);
        }
        if (otherInfo != NULL) {
            float radius;
            other->UnkSlot4(&radius, NULL, NULL);
            hit = UnkSlot12(&UnkSphere_80021C04(&other->field_0x4, radius), otherInfo);
        }
        return hit;
    }
    }
    return false;
}

bool RangeSphere::UnkSlot10(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    return fn_800356A4(field_0x4, segment, info, UnkSlot22());
}

bool RangeSphere::UnkSlot11(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    return fn_80035840(field_0x4, segment, info, UnkSlot22());
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* Tests segment against the sphere of the given centre and radius, taking the segment to be
 * vertical: a hit when the segment's start lies inside the sphere (the normal points straight up
 * or down, against the segment's direction) or when the vertical segment passes within radius of
 * the centre (the hit point is where it enters the sphere). segment must be non-null and info may
 * be null; a segment whose ends are at the same height divides by zero, unchecked. */
extern "C" bool fn_80035840(const Fn8040Vector3 &center, const UnkSegment_80020A20 *segment,
                            UnkProbeHitPart_8001E9E8 *info, float radius) {
    float radiusSq = radius * radius;
    Fn8040Vector3 closest;
    float distanceSq;
    bool hit = SonicteamUSA::System::Range::RangeBase::fn_80028F64(&center, segment, radiusSq,
                                                                   &closest, &distanceSq);
    if (hit && info != NULL) {
        if (fn_8040D180(center, segment->start) < radiusSq) {
            info->fn_8002B29C(segment->start);
            info->field_0xC = 0.0f;
            info->field_0x10 = 0.0f;
            info->fn_8002B278(segment->start.y > segment->end.y ? Fn8040Vector3(0.0f, 1.0f, 0.0f)
                                                                : Fn8040Vector3(0.0f, -1.0f, 0.0f));
            info->field_0x2C = 3;
            return true;
        }
        if (distanceSq < radiusSq) {
            float dx = center.x - segment->start.x;
            float dz = center.z - segment->start.z;
            distanceSq = dx * dx + dz * dz;
            float height = segment->start.y - segment->end.y;
            float back = std::sqrt((radiusSq - distanceSq) / (height * height));
            closest.y -= back * (segment->end.y - segment->start.y);
            info->fn_8002B29C(closest);
            info->field_0xC = fn_8000A980(closest.y - segment->start.y);
            info->field_0x10 = info->fn_8002B270();
            info->fn_8002B278(fn_8040CEE8(closest - center));
            info->field_0x2C = 0;
        }
    }
    return hit;
}

/* Tests segment against the sphere of the given centre and radius: a hit when the segment's start
 * lies inside the sphere (the normal points back along the segment) or when the segment passes
 * within radius of the centre (the hit point is where the segment's line enters the sphere).
 * segment must be non-null and info may be null; a segment of zero length divides by zero,
 * unchecked. */
extern "C" bool fn_800356A4(const Fn8040Vector3 &center, const UnkSegment_80020A20 *segment,
                            UnkProbeHitPart_8001E9E8 *info, float radius) {
    float radiusSq = radius * radius;
    Fn8040Vector3 closest;
    float distanceSq = fn_8003C660(&center, segment, &closest);
    bool hit = distanceSq < radiusSq;
    if (hit && info != NULL) {
        if (fn_8040D180(center, segment->start) < radiusSq) {
            info->fn_8002B29C(segment->start);
            info->field_0xC = 0.0f;
            info->field_0x10 = 0.0f;
            info->fn_8002B278(fn_8040CEE8(segment->start - segment->end));
            info->field_0x2C = 3;
            return true;
        }
        if (distanceSq < radiusSq) {
            float lineDistanceSq = fn_8003C55C(&center, segment, &closest);
            float back =
                std::sqrt((radiusSq - lineDistanceSq) / fn_8040D180(segment->start, segment->end));
            SubtractVector(&closest, (segment->end - segment->start) * back);
            info->fn_8002B29C(closest);
            info->field_0xC = fn_8040D1B4(&closest, &segment->start);
            info->field_0x10 = info->fn_8002B270();
            info->fn_8002B278(fn_8040CEE8(closest - center));
            info->field_0x2C = 0;
        }
    }
    return hit;
}

namespace SonicteamUSA {
namespace System {
namespace Range {

bool RangeSphere::UnkSlot12(const UnkSphere_80021C04 *sphere, UnkProbeHitPart_8001E9E8 *info) {
    return fn_80035010(field_0x4, *sphere, info, UnkSlot22());
}

bool RangeSphere::UnkSlot13(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                            UnkProbeHitPart_8001E9E8 *info) {
    return fn_80034C1C(field_0x4, sphere, motion, info, UnkSlot22());
}

void RangeSphere::UnkSlot18(const Fn8040Vector3 *position, const UnkRotation3 *rotation, int arg2) {
    if (!(field_0x18 & 1) || (0.0f == rotation->x && 0.0f == rotation->y && 0.0f == rotation->z)) {
        field_0x4 = *position + UnkSlot1();
    } else {
        Fn8040Matrix34 matrix;
        matrix = fn_8040B034(*position);
        fn_8001E070(&matrix, rotation, arg2);
        field_0x4 = matrix * UnkSlot1();
    }
}

void RangeSphere::UnkSlot19(const Fn8040Matrix34 *matrix) {
    field_0x4 = *matrix * UnkSlot1();
}

void RangeSphere::UnkSlot20() {
    field_0x10 = UnkSlot22();
}

void RangeSphere::UnkSlot7(const Fn8040Vector3 *vector) {
    Fn8040Vector3 center = UnkSlot1();
    center.x *= vector->x;
    center.y *= vector->y;
    center.z *= vector->z;
    UnkSlot5(&center);
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), &lbl_805E07B8, 0);
    }
    UnkSlot8(vector->x * UnkSlot22(), 0.0f, 0.0f);
}

void RangeSphere::UnkSlot4(float *out0, float *out1, float *out2) {
    *out0 = UnkSlot22();
}

void RangeSphere::UnkSlot8(float x, float y, float z) {
    UnkSlot23(x);
    UnkSlot20();
}

namespace {

/* Both ranges must be spheres, unchecked. */
bool TestSphere(RangeBase *range, RangeBase *other) {
    RangeSphere *sphere = static_cast<RangeSphere *>(range);
    RangeSphere *otherSphere = static_cast<RangeSphere *>(other);
    float reach = 0.001f + (sphere->UnkSlot22() + otherSphere->UnkSlot22());
    return fn_8040D180(sphere->field_0x4, otherSphere->field_0x4) < reach * reach;
}

} // namespace

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* Tests sphere against the sphere of the given centre and radius. When sphere's centre lies inside
 * the given sphere, the hit point is that centre (the normal points away from the given centre,
 * or is the default one when the two centres coincide); when the spheres only overlap, the hit
 * point is on the given sphere's surface towards sphere's centre. info may be null. */
extern "C" bool fn_80035010(const Fn8040Vector3 &center, const UnkSphere_80021C04 &sphere,
                            UnkProbeHitPart_8001E9E8 *info, float radius) {
    float distanceSq = fn_8040D180(center, sphere.m_center);
    if (distanceSq < radius * radius) {
        if (info != NULL) {
            info->fn_8002B29C(sphere.m_center);
            info->field_0xC = 0.0f;
            info->field_0x10 = -sphere.m_radius - (radius - std::sqrt(distanceSq));
            if (center == sphere.m_center) {
                info->field_0x2C = 4;
                info->fn_8002B278(lbl_80570C00);
            } else {
                info->field_0x2C = 3;
                info->fn_8002B278(fn_8040CEE8(sphere.m_center - center));
            }
        }
        return true;
    }
    if (distanceSq < (radius + sphere.m_radius) * (radius + sphere.m_radius)) {
        Fn8040Vector3 normal = fn_8040CEE8(sphere.m_center - center);
        if (info != NULL) {
            info->fn_8002B29C(center + normal * radius);
            info->field_0xC = std::sqrt(distanceSq) - radius;
            info->field_0x10 = info->fn_8002B270() - sphere.m_radius;
            info->field_0x2C = 0;
            info->fn_8002B278(normal);
        }
        return true;
    }
    return false;
}

/* Sweeps sphere by motion against the sphere of the given centre (point) and radius. When the two
 * already overlap (the squared distance within 0.001f of the squared sum of the radii) motion is
 * zeroed; otherwise, when the sphere moves towards the point and meets it within motion, motion
 * is shortened to that contact. sphere and motion must be non-null, unchecked; info may be
 * null. */
extern "C" bool fn_80034C1C(const Fn8040Vector3 &point, const UnkSphere_80021C04 *sphere,
                            Fn8040Vector3 *motion, UnkProbeHitPart_8001E9E8 *info, float radius) {
    Fn8040Vector3 offset = sphere->m_center - point;
    float distanceSq = Dot(offset, offset);
    float reach = radius + sphere->m_radius;
    if (distanceSq <= radius * radius) {
        fn_8040CE60(motion);
        if (info != NULL) {
            info->fn_8002B29C(sphere->m_center);
            info->field_0xC = 0.0f;
            info->field_0x10 = -sphere->m_radius - (radius - std::sqrt(distanceSq));
            info->field_0x34 = 1;
            if (point == sphere->m_center) {
                info->field_0x2C = 4;
                info->fn_8002B278(lbl_80570C00);
            } else {
                info->field_0x2C = 3;
                info->fn_8002B278(fn_8040CEE8(sphere->m_center - point));
            }
        }
        return true;
    }
    float reachSq = reach * reach;
    if (distanceSq < 0.001f + reachSq) {
        Fn8040Vector3 normal = fn_8040CEE8(sphere->m_center - point);
        fn_8040CE60(motion);
        if (info != NULL) {
            info->fn_8002B29C(point + normal * radius);
            info->field_0xC = std::sqrt(distanceSq) - radius;
            info->field_0x10 = info->fn_8002B270() - sphere->m_radius;
            info->field_0x2C = 0;
            info->field_0x34 = 1;
            info->fn_8002B278(normal);
        }
        return true;
    }
    /* Bit 0: the first root lies in [0, 1]; bit 1: the second does. */
    int roots = 0;
    float along = Dot(offset, *motion);
    float motionSq = Dot(*motion, *motion);
    if (along >= 0.0f) {
        return false;
    }
    float first;
    float second;
    if (fn_8003B7AC(&first, &second, motionSq, 2.0f * along, distanceSq - reachSq)) {
        if (0.0f <= first && first <= 1.0f) {
            roots = 1;
        }
        if (0.0f <= second && second <= 1.0f) {
            roots |= 2;
        }
        if (roots == 0) {
            return false;
        }
        switch (roots) {
        case 1:
            fn_8040CE38(motion, first);
            break;
        case 2:
            fn_8040CE38(motion, second);
            break;
        case 3:
            fn_8040CE38(motion, first < second ? first : second);
            break;
        }
        if (info != NULL) {
            Fn8040Vector3 normal = fn_8040CEE8(offset + *motion);
            info->fn_8002B29C(point + normal * radius);
            info->field_0xC = sphere->m_radius;
            info->field_0x10 = 0.0f;
            info->field_0x2C = 0;
            info->field_0x34 = 0;
            info->fn_8002B278(normal);
        }
        return true;
    }
    return false;
}

namespace SonicteamUSA {
namespace System {
namespace Range {

void RangeSphere::UnkSlot14() {}

void RangeSphere::UnkSlot6(const UnkRotation3 *rotation) {}

void RangeSphere::UnkSlot5(const Fn8040Vector3 *center) {
    field_0x2C.m_center = fn_8001DFE8(center);
    UnkSlot21();
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), &lbl_805E07B8, 0);
    }
}

void RangeSphere::UnkSlot23(float radius) {
    field_0x2C.m_radius = radius;
}

const UnkRotation3 *RangeSphere::UnkSlot2() {
    return &lbl_805E07B8;
}

Fn8040Vector3 RangeSphere::UnkSlot1() {
    return fn_800169F8(&field_0x2C.m_center);
}

UnkRotation3 RangeSphere::UnkSlot0() {
    return lbl_805E07B8;
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
