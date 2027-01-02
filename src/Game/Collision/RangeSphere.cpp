/* SonicteamUSA::System::Range::RangeSphere (USA (GUPE8P) 0x80034AD4 to 0x80035D84), followed in the
 * link by RangeTriangle's file. Besides the class's own functions it defines the tests against a
 * sphere that RangeBox's and RangeCapsule's files call, too, and g_emptyOwner, and it keeps the
 * copy of RangeSphereShape's constructor.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/Collision/RangeSphere.h"

#include "Game/Collision/CharaColliBase.h"
#include "Game/Collision/RangeDesc.h"
#include "Game/Math/ToRwV3d.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Collision::CollisionHitInfo;
using SonicteamUSA::System::Range::RangeBase;

const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> g_emptyOwner;

namespace SonicteamUSA {
namespace System {
namespace Range {

/* Matching workaround: stands in for a function that the linker removed, as
 * UnkDeadStripped_8002DBC8 does in RangeBox.cpp. The PS2 release (SLUS-21261) has
 * RangeSphereShape's constructor expanded in CharaColliManager::CreateSphere (0x37236C) and
 * DebugDispSphere (0x2B2308); the GameCube's only copy (USA (GUPE8P) 0x80035CEC) stands at the end
 * of this file's code. */
RangeSphereShape UnkDeadStripped_80035CEC(const Vector3 &center, float radius) {
    return RangeSphereShape(center, radius);
}

namespace {

bool TestRangeSphere(RangeBase *range, RangeBase *other);

/* The tests of the first DetectIntersectionByMyMethods, by the type of the other range (names
 * inferred). */
bool (*s_tests[])(RangeBase *range, RangeBase *other) = {TestRangeSphere};

} // namespace

RangeSphere::RangeSphere(const RangeDesc &desc, const Vector3 *position,
                         boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : RangeBase(RANGE_SPHERE, *position, desc.flags, desc.id, owner),
      m_sphere(*static_cast<const RangeSphereShape *>(desc.shape.data)) {
    UpdateTransformFlags();
    SetTransform(position, &g_zeroRotation, ROTATE_ORDER_XYZ);
    UpdateBoundingRadius();
}

RangeSphere::~RangeSphere() {}

bool RangeSphere::DetectIntersectionByMyMethods(RangeBase *other) {
    return s_tests[other->m_type](this, other);
}

bool RangeSphere::DetectIntersectionByMyMethods(RangeBase *other, CollisionHitInfo *info,
                                                CollisionHitInfo *otherInfo) {
    switch (other->m_type) {
    case RANGE_SPHERE: {
        bool hit = false;
        if (info) {
            hit = other->TestSphere(Sphere(&m_position, GetRadius()), info);
        }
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

bool RangeSphere::TestLine(const Line *segment, CollisionHitInfo *info) {
    return TestLineSphere(m_position, GetRadius(), segment, info);
}

bool RangeSphere::TestVerticalLine(const Line *segment, CollisionHitInfo *info) {
    return TestVerticalLineSphere(m_position, GetRadius(), segment, info);
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* A hit when the segment starts inside the sphere (the normal then points straight up or down,
 * against the segment) or passes within radius of the centre (the hit point is where it enters the
 * sphere). A segment whose ends are at the same height divides by zero, unchecked. */
bool TestVerticalLineSphere(const Vector3 &center, float radius, const Line *segment,
                            CollisionHitInfo *info) {
    float radiusSq = radius * radius;
    Vector3 closest;
    float distanceSq;
    bool hit = RangeBase::IsNearVerticalLine(&center, segment, radiusSq, &closest, &distanceSq);
    if (hit && info) {
        if (DistanceSquared(center, segment->start) < radiusSq) {
            info->SetPoint(segment->start);
            info->SetDistance(0.0f);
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
            info->SetDistance(std::fabs(closest.y - segment->start.y));
            info->SetSeparation(info->GetDistance());
            info->SetNormal((closest - center).Normalized());
            info->m_kind = COLLISION_HIT_FACE;
        }
    }
    return hit;
}

/* A hit when the segment starts inside the sphere (the normal then points back along the segment)
 * or passes within radius of the centre (the hit point is where its line enters the sphere). A
 * segment of zero length divides by zero, unchecked. */
bool TestLineSphere(const Vector3 &center, float radius, const Line *segment,
                    CollisionHitInfo *info) {
    float radiusSq = radius * radius;
    Vector3 closest;
    float distanceSq = DistanceSquaredToSegment(&center, segment, &closest);
    bool hit = distanceSq < radiusSq;
    if (hit && info) {
        if (DistanceSquared(center, segment->start) < radiusSq) {
            info->SetPoint(segment->start);
            info->SetDistance(0.0f);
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
            info->SetDistance(Distance(closest, segment->start));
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

bool RangeSphere::TestSphere(const Sphere &sphere, CollisionHitInfo *info) {
    return TestSphereSphere(m_position, GetRadius(), sphere, info);
}

bool RangeSphere::SweepSphere(const Sphere *sphere, Vector3 *motion, CollisionHitInfo *info) {
    return SweepSphereSphere(m_position, GetRadius(), sphere, motion, info);
}

void RangeSphere::SetTransform(const Vector3 *position, const Angle3 *rotation, RotateOrder order) {
    if (!(m_transformFlags & TRANSFORM_HAS_OFFSET) ||
        (0.0f == rotation->x && 0.0f == rotation->y && 0.0f == rotation->z)) {
        m_position = *position + GetCenter();
    } else {
        Matrix34 matrix;
        matrix = Matrix34::Translation(*position);
        RotateMatrix(&matrix, rotation, order);
        m_position = matrix.TransformPoint(GetCenter());
    }
}

void RangeSphere::SetTransform(const Matrix34 *matrix) {
    m_position = matrix->TransformPoint(GetCenter());
}

void RangeSphere::UpdateBoundingRadius() {
    m_boundingRadius = GetRadius();
}

void RangeSphere::Scale(const Vector3 *scale) {
    Vector3 center = GetCenter();
    center.x *= scale->x;
    center.y *= scale->y;
    center.z *= scale->z;
    SetCenter(&center);
    if (m_owner.lock()) {
        CharaColli::CharaColliBase *owner = m_owner.lock().get();
        SetTransform(owner->GetPosition(), &g_zeroRotation, ROTATE_ORDER_XYZ);
    }
    SetSize(scale->x * GetRadius(), 0.0f, 0.0f);
}

void RangeSphere::GetSize(float *x, float *y, float *z) {
    *x = GetRadius();
}

void RangeSphere::SetSize(float x, float y, float z) {
    SetRadius(x);
    UpdateBoundingRadius();
}

namespace {

bool TestRangeSphere(RangeBase *range, RangeBase *other) {
    RangeSphere *sphere = static_cast<RangeSphere *>(range);
    RangeSphere *otherSphere = static_cast<RangeSphere *>(other);
    float reach = 0.001f + (sphere->GetRadius() + otherSphere->GetRadius());
    return DistanceSquared(sphere->m_position, otherSphere->m_position) < reach * reach;
}

} // namespace

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* When sphere's centre lies inside the other sphere, it is the hit point, and the normal points
 * away from center or, if the two are the same, is the default one. Otherwise the hit point is on
 * the other sphere's surface, on the side of sphere's centre. */
bool TestSphereSphere(const Vector3 &center, float radius, const Sphere &sphere,
                      CollisionHitInfo *info) {
    float distanceSq = DistanceSquared(center, sphere.center);
    if (distanceSq < radius * radius) {
        if (info) {
            info->SetPoint(sphere.center);
            info->SetDistance(0.0f);
            info->SetSeparation(-sphere.radius - (radius - std::sqrt(distanceSq)));
            if (center == sphere.center) {
                info->m_kind = COLLISION_HIT_COINCIDENT;
                info->SetNormal(g_defaultHitNormal);
            } else {
                info->m_kind = COLLISION_HIT_INSIDE;
                info->SetNormal((sphere.center - center).Normalized());
            }
        }
        return true;
    }
    if (distanceSq < (radius + sphere.radius) * (radius + sphere.radius)) {
        Vector3 normal = (sphere.center - center).Normalized();
        if (info) {
            info->SetPoint(center + normal * radius);
            info->SetDistance(std::sqrt(distanceSq) - radius);
            info->SetSeparation(info->GetDistance() - sphere.radius);
            info->m_kind = COLLISION_HIT_FACE;
            info->SetNormal(normal);
        }
        return true;
    }
    return false;
}

/* A sphere that overlaps the other from the start does not move, and its hit is as in
 * TestSphereSphere, except that a centre exactly on the other sphere's surface counts as inside. A
 * gap in which the squared distance is less than 0.001f greater than the squared sum of the radii
 * counts as an overlap, too. */
bool SweepSphereSphere(const Vector3 &center, float radius, const Sphere *sphere, Vector3 *motion,
                       CollisionHitInfo *info) {
    Vector3 offset = sphere->center - center;
    float distanceSq = Dot(offset, offset);
    float reach = radius + sphere->radius;
    if (distanceSq <= radius * radius) {
        motion->Clear();
        if (info) {
            info->SetPoint(sphere->center);
            info->SetDistance(0.0f);
            info->SetSeparation(-sphere->radius - (radius - std::sqrt(distanceSq)));
            info->m_contact = COLLISION_CONTACT_OVERLAPPING;
            if (center == sphere->center) {
                info->m_kind = COLLISION_HIT_COINCIDENT;
                info->SetNormal(g_defaultHitNormal);
            } else {
                info->m_kind = COLLISION_HIT_INSIDE;
                info->SetNormal((sphere->center - center).Normalized());
            }
        }
        return true;
    }
    float reachSq = reach * reach;
    if (distanceSq < 0.001f + reachSq) {
        Vector3 normal = (sphere->center - center).Normalized();
        motion->Clear();
        if (info) {
            info->SetPoint(center + normal * radius);
            info->SetDistance(std::sqrt(distanceSq) - radius);
            info->SetSeparation(info->GetDistance() - sphere->radius);
            info->m_kind = COLLISION_HIT_FACE;
            info->m_contact = COLLISION_CONTACT_OVERLAPPING;
            info->SetNormal(normal);
        }
        return true;
    }
    /* Which of the roots lie on the motion. */
    enum { ROOT_0 = 1, ROOT_1 = 2 };
    int roots = 0;
    float along = Dot(offset, *motion);
    float motionSq = Dot(*motion, *motion);
    if (along >= 0.0f) {
        return false;
    }
    float root0;
    float root1;
    if (SolveQuadratic(motionSq, 2.0f * along, distanceSq - reachSq, &root0, &root1)) {
        if (0.0f <= root0 && root0 <= 1.0f) {
            roots = ROOT_0;
        }
        if (0.0f <= root1 && root1 <= 1.0f) {
            roots |= ROOT_1;
        }
        if (roots == 0) {
            return false;
        }
        switch (roots) {
        case ROOT_0:
            *motion *= root0;
            break;
        case ROOT_1:
            *motion *= root1;
            break;
        case ROOT_0 | ROOT_1:
            *motion *= root0 < root1 ? root0 : root1;
            break;
        }
        if (info) {
            Vector3 normal = (offset + *motion).Normalized();
            info->SetPoint(center + normal * radius);
            info->SetDistance(sphere->radius);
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

void RangeSphere::SetRotation(const Angle3 *rotation) {}

void RangeSphere::SetCenter(const Vector3 *center) {
    m_sphere.m_center = ToRwV3d(*center);
    UpdateTransformFlags();
    if (m_owner.lock()) {
        CharaColli::CharaColliBase *owner = m_owner.lock().get();
        SetTransform(owner->GetPosition(), &g_zeroRotation, ROTATE_ORDER_XYZ);
    }
}

void RangeSphere::SetRadius(float radius) {
    m_sphere.m_radius = radius;
}

const Angle3 *RangeSphere::GetRotation() {
    return &g_zeroRotation;
}

Vector3 RangeSphere::GetCenter() {
    return ToVector3(&m_sphere.m_center);
}

Angle3 RangeSphere::GetWorldRotation() {
    return g_zeroRotation;
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
