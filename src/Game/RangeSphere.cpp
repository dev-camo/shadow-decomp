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

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionHitInfo;

boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> g_emptyOwner;

UnkSphere_80035CEC::UnkSphere_80035CEC(const Vector3 &center, float radius)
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

RangeSphere::RangeSphere(const UnkRangeDesc_80037668 &desc, const Vector3 *position,
                         boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : RangeBase(0, *position, desc.field_0x8, desc.field_0xC, owner),
      field_0x2C(*static_cast<const UnkSphere_80035CEC *>(desc.shape.data)) {
    UnkSlot21();
    UnkSlot18(position, &g_zeroRotation, ROTATE_ORDER_XYZ);
    UnkSlot20();
}

RangeSphere::~RangeSphere() {}

bool RangeSphere::UnkSlot16(RangeBase *other) {
    return s_tests[other->field_0x14](this, other);
}

bool RangeSphere::UnkSlot17(RangeBase *other, CollisionHitInfo *info, CollisionHitInfo *otherInfo) {
    switch (other->field_0x14) {
    case 0: {
        bool hit = false;
        if (info != NULL) {
            hit = other->UnkSlot12(UnkSphere_80021C04(&field_0x4, UnkSlot22()), info);
        }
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

bool RangeSphere::UnkSlot10(const Line *segment, CollisionHitInfo *info) {
    return fn_800356A4(field_0x4, segment, info, UnkSlot22());
}

bool RangeSphere::UnkSlot11(const Line *segment, CollisionHitInfo *info) {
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
extern "C" bool fn_80035840(const Vector3 &center, const Line *segment, CollisionHitInfo *info,
                            float radius) {
    float radiusSq = radius * radius;
    Vector3 closest;
    float distanceSq;
    bool hit = SonicteamUSA::System::Range::RangeBase::fn_80028F64(&center, segment, radiusSq,
                                                                   &closest, &distanceSq);
    if (hit && info != NULL) {
        if (DistanceSquared(center, segment->start) < radiusSq) {
            info->SetPoint(segment->start);
            info->m_distance = 0.0f;
            info->SetSeparation(0.0f);
            info->SetNormal(segment->start.y > segment->end.y ? Vector3(0.0f, 1.0f, 0.0f)
                                                              : Vector3(0.0f, -1.0f, 0.0f));
            info->m_kind = COLLISION_HIT_INSIDE;
            return true;
        }
        if (distanceSq < radiusSq) {
            float dx = center.x - segment->start.x;
            float dz = center.z - segment->start.z;
            distanceSq = dx * dx + dz * dz;
            float height = segment->start.y - segment->end.y;
            float back = std::sqrt((radiusSq - distanceSq) / (height * height));
            closest.y -= back * (segment->end.y - segment->start.y);
            info->SetPoint(closest);
            info->m_distance = std::fabs(closest.y - segment->start.y);
            info->SetSeparation(info->GetDistance());
            info->SetNormal((closest - center).Normalized());
            info->m_kind = COLLISION_HIT_FACE;
        }
    }
    return hit;
}

/* Tests segment against the sphere of the given centre and radius: a hit when the segment's start
 * lies inside the sphere (the normal points back along the segment) or when the segment passes
 * within radius of the centre (the hit point is where the segment's line enters the sphere).
 * segment must be non-null and info may be null; a segment of zero length divides by zero,
 * unchecked. */
extern "C" bool fn_800356A4(const Vector3 &center, const Line *segment, CollisionHitInfo *info,
                            float radius) {
    float radiusSq = radius * radius;
    Vector3 closest;
    float distanceSq = DistanceSquaredToSegment(&center, segment, &closest);
    bool hit = distanceSq < radiusSq;
    if (hit && info != NULL) {
        if (DistanceSquared(center, segment->start) < radiusSq) {
            info->SetPoint(segment->start);
            info->m_distance = 0.0f;
            info->SetSeparation(0.0f);
            info->SetNormal((segment->start - segment->end).Normalized());
            info->m_kind = COLLISION_HIT_INSIDE;
            return true;
        }
        if (distanceSq < radiusSq) {
            float lineDistanceSq = DistanceSquaredToLine(&center, segment, &closest);
            float back = std::sqrt((radiusSq - lineDistanceSq) /
                                   DistanceSquared(segment->start, segment->end));
            closest -= (segment->end - segment->start) * back;
            info->SetPoint(closest);
            info->m_distance = Distance(closest, segment->start);
            info->SetSeparation(info->GetDistance());
            info->SetNormal((closest - center).Normalized());
            info->m_kind = COLLISION_HIT_FACE;
        }
    }
    return hit;
}

namespace SonicteamUSA {
namespace System {
namespace Range {

bool RangeSphere::UnkSlot12(const UnkSphere_80021C04 &sphere, CollisionHitInfo *info) {
    return fn_80035010(field_0x4, sphere, info, UnkSlot22());
}

bool RangeSphere::UnkSlot13(const UnkSphere_80021C04 *sphere, Vector3 *motion,
                            CollisionHitInfo *info) {
    return fn_80034C1C(field_0x4, sphere, motion, info, UnkSlot22());
}

void RangeSphere::UnkSlot18(const Vector3 *position, const Angle3 *rotation, RotateOrder order) {
    if (!(field_0x18 & 1) || (0.0f == rotation->x && 0.0f == rotation->y && 0.0f == rotation->z)) {
        field_0x4 = *position + UnkSlot1();
    } else {
        Matrix34 matrix;
        matrix = Matrix34::Translation(*position);
        RotateMatrix(&matrix, rotation, order);
        field_0x4 = matrix * UnkSlot1();
    }
}

void RangeSphere::UnkSlot19(const Matrix34 *matrix) {
    field_0x4 = *matrix * UnkSlot1();
}

void RangeSphere::UnkSlot20() {
    field_0x10 = UnkSlot22();
}

void RangeSphere::UnkSlot7(const Vector3 *vector) {
    Vector3 center = UnkSlot1();
    center.x *= vector->x;
    center.y *= vector->y;
    center.z *= vector->z;
    UnkSlot5(&center);
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), &g_zeroRotation, ROTATE_ORDER_XYZ);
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
    return DistanceSquared(sphere->field_0x4, otherSphere->field_0x4) < reach * reach;
}

} // namespace

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* Tests sphere against the sphere of the given centre and radius. When sphere's centre lies inside
 * the given sphere, the hit point is that centre (the normal points away from the given centre,
 * or is the default one when the two centres coincide); when the spheres only overlap, the hit
 * point is on the given sphere's surface towards sphere's centre. info may be null. */
extern "C" bool fn_80035010(const Vector3 &center, const UnkSphere_80021C04 &sphere,
                            CollisionHitInfo *info, float radius) {
    float distanceSq = DistanceSquared(center, sphere.m_center);
    if (distanceSq < radius * radius) {
        if (info != NULL) {
            info->SetPoint(sphere.m_center);
            info->m_distance = 0.0f;
            info->SetSeparation(-sphere.m_radius - (radius - std::sqrt(distanceSq)));
            if (center == sphere.m_center) {
                info->m_kind = COLLISION_HIT_COINCIDENT;
                info->SetNormal(g_defaultHitNormal);
            } else {
                info->m_kind = COLLISION_HIT_INSIDE;
                info->SetNormal((sphere.m_center - center).Normalized());
            }
        }
        return true;
    }
    if (distanceSq < (radius + sphere.m_radius) * (radius + sphere.m_radius)) {
        Vector3 normal = (sphere.m_center - center).Normalized();
        if (info != NULL) {
            info->SetPoint(center + normal * radius);
            info->m_distance = std::sqrt(distanceSq) - radius;
            info->SetSeparation(info->GetDistance() - sphere.m_radius);
            info->m_kind = COLLISION_HIT_FACE;
            info->SetNormal(normal);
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
extern "C" bool fn_80034C1C(const Vector3 &point, const UnkSphere_80021C04 *sphere, Vector3 *motion,
                            CollisionHitInfo *info, float radius) {
    Vector3 offset = sphere->m_center - point;
    float distanceSq = Dot(offset, offset);
    float reach = radius + sphere->m_radius;
    if (distanceSq <= radius * radius) {
        motion->Clear();
        if (info != NULL) {
            info->SetPoint(sphere->m_center);
            info->m_distance = 0.0f;
            info->SetSeparation(-sphere->m_radius - (radius - std::sqrt(distanceSq)));
            info->m_contact = COLLISION_CONTACT_OVERLAPPING;
            if (point == sphere->m_center) {
                info->m_kind = COLLISION_HIT_COINCIDENT;
                info->SetNormal(g_defaultHitNormal);
            } else {
                info->m_kind = COLLISION_HIT_INSIDE;
                info->SetNormal((sphere->m_center - point).Normalized());
            }
        }
        return true;
    }
    float reachSq = reach * reach;
    if (distanceSq < 0.001f + reachSq) {
        Vector3 normal = (sphere->m_center - point).Normalized();
        motion->Clear();
        if (info != NULL) {
            info->SetPoint(point + normal * radius);
            info->m_distance = std::sqrt(distanceSq) - radius;
            info->SetSeparation(info->GetDistance() - sphere->m_radius);
            info->m_kind = COLLISION_HIT_FACE;
            info->m_contact = COLLISION_CONTACT_OVERLAPPING;
            info->SetNormal(normal);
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
    if (SolveQuadratic(&first, &second, motionSq, 2.0f * along, distanceSq - reachSq)) {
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
            *motion *= first;
            break;
        case 2:
            *motion *= second;
            break;
        case 3:
            *motion *= first < second ? first : second;
            break;
        }
        if (info != NULL) {
            Vector3 normal = (offset + *motion).Normalized();
            info->SetPoint(point + normal * radius);
            info->m_distance = sphere->m_radius;
            info->SetSeparation(0.0f);
            info->m_kind = COLLISION_HIT_FACE;
            info->m_contact = COLLISION_CONTACT_TOUCHING;
            info->SetNormal(normal);
        }
        return true;
    }
    return false;
}

namespace SonicteamUSA {
namespace System {
namespace Range {

void RangeSphere::DrawDebug() {}

void RangeSphere::UnkSlot6(const Angle3 *rotation) {}

void RangeSphere::UnkSlot5(const Vector3 *center) {
    field_0x2C.m_center = ToRwV3d(*center);
    UnkSlot21();
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), &g_zeroRotation, ROTATE_ORDER_XYZ);
    }
}

void RangeSphere::UnkSlot23(float radius) {
    field_0x2C.m_radius = radius;
}

const Angle3 *RangeSphere::UnkSlot2() {
    return &g_zeroRotation;
}

Vector3 RangeSphere::UnkSlot1() {
    return ToVector3(&field_0x2C.m_center);
}

Angle3 RangeSphere::UnkSlot0() {
    return g_zeroRotation;
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
