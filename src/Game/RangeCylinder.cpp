/* SonicteamUSA::System::Range::RangeCylinder (USA (GUPE8P) 0x80030ADC to 0x800348D4), followed in
 * the link by RangePlane's file. Besides the class's own functions it defines RangeCylinderShape's
 * constructor and the sine, cosine and two-component vector helpers that other files call too.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/RangeCylinder.h"

#include "Game/CharaColliBase.h"
#include "Game/RangeBox.h"
#include "Game/RangeCapsule.h"
#include "Game/RangeDesc.h"
#include "Game/RangeSphere.h"
#include "Game/SineCosine.h"
#include "Game/ToRwV3d.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Collision::CollisionHitInfo;

namespace SonicteamUSA {
namespace System {
namespace Range {

RangeCylinderShape::RangeCylinderShape(const Vector3 &center, const Angle3 &rotation,
                                       RotateOrder order, float halfLength, float radius)
    : m_center(ToRwV3d(center)), m_halfLength(halfLength), m_radius(radius), m_rotation(rotation),
      m_order(order) {}

RangeCylinder::RangeCylinder(const RangeDesc &desc, const Vector3 *position, const Angle3 *rotation,
                             RotateOrder order, boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : RangeBase(RANGE_CYLINDER, *position, desc.flags, desc.id, owner),
      m_cylinder(*static_cast<const RangeCylinderShape *>(desc.shape.data)) {
    UpdateTransformFlags();
    SetTransform(position, rotation, order);
    UpdateBoundingRadius();
}

RangeCylinder::~RangeCylinder() {}

namespace {

bool TestRangeSphere(const RangeBase *range, const RangeBase *other);
bool TestRangeCapsule(const RangeBase *range, const RangeBase *other);
bool TestRangeCylinder(const RangeBase *range, const RangeBase *other);

/* The tests of the first DetectIntersectionByMyMethods, by the type of the other range (names
 * inferred). const is inferred from the loads of the cylinder's size in TestRangeCapsule and
 * TestRangeCylinder. */
bool (*s_tests[])(const RangeBase *range, const RangeBase *other) = {
    TestRangeSphere,
    RangeCylinder::TestRangeBox,
    TestRangeCapsule,
    TestRangeCylinder,
};

} // namespace

bool RangeCylinder::DetectIntersectionByMyMethods(RangeBase *other) {
    return s_tests[other->m_type](this, other);
}

bool RangeCylinder::DetectIntersectionByMyMethods(RangeBase *other, CollisionHitInfo *info,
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

bool RangeCylinder::TestLine(const Line *segment, CollisionHitInfo *info) {
    float reach = 0.001f + m_boundingRadius;
    if (DistanceSquaredToSegment(&m_position, segment, NULL) > reach * reach) {
        return false;
    }
    return TestLineCapsAndSide(segment, info);
}

bool RangeCylinder::TestVerticalLine(const Line *segment, CollisionHitInfo *info) {
    float reach = 0.001f + m_boundingRadius;
    if (IsNearVerticalLine(&m_position, segment, reach * reach, NULL, NULL)) {
        return TestLineCapsAndSide(segment, info);
    }
    return false;
}

bool RangeCylinder::TestLineCapsAndSide(const Line *segment, CollisionHitInfo *info) {
    /* The original computes the segment's direction too but does not use it. */
    Vector3 motion(segment->end - segment->start);
    Vector3 offset(segment->start - m_axis.start);
    Vector3 axis(m_axis.end - m_axis.start);
    float along = Dot(axis, offset);
    float radius = m_cylinder.GetRadius();
    if (along < 0.0f) {
        Plane cap(m_axis.start, -m_direction);
        Vector3 hit;
        if (IntersectSegmentPlane(segment, &cap, &hit)) {
            if (DistanceSquared(m_axis.start, hit) < radius * radius) {
                if (info != NULL) {
                    info->SetPoint(hit);
                    info->m_distance = Distance(segment->start, hit);
                    info->SetSeparation(info->GetDistance());
                    info->SetNormal(-m_direction);
                    info->m_kind = COLLISION_HIT_FACE;
                }
                return true;
            }
            return TestLineSide(segment, info);
        }
        return false;
    }
    if (along > Dot(axis, axis)) {
        Plane cap(m_axis.end, m_direction);
        Vector3 hit;
        if (IntersectSegmentPlane(segment, &cap, &hit)) {
            if (DistanceSquared(m_axis.end, hit) < radius * radius) {
                if (info != NULL) {
                    info->SetPoint(hit);
                    info->m_distance = Distance(segment->start, hit);
                    info->SetSeparation(info->GetDistance());
                    info->SetNormal(m_direction);
                    info->m_kind = COLLISION_HIT_FACE;
                }
                return true;
            }
            return TestLineSide(segment, info);
        }
        return false;
    }
    return TestLineSide(segment, info);
}

bool RangeCylinder::TestSphere(const Sphere &sphere, CollisionHitInfo *info) {
    float reach = 0.001f + (sphere.radius + m_boundingRadius);
    if (DistanceSquared(m_position, sphere.center) > reach * reach) {
        return false;
    }
    Vector3 offset(sphere.center - m_axis.start);
    Vector3 axis(m_axis.end - m_axis.start);
    float along = Dot(axis, offset);
    float radius = m_cylinder.GetRadius();
    if (along < 0.0f) {
        /* Beyond the start: test the start cap's plane, then its rim. */
        Plane cap(m_axis.start, -m_direction);
        Vector3 closest;
        float distance = cap.Project(sphere.center, &closest);
        if (distance < sphere.radius) {
            float fromAxis = Distance(m_axis.start, closest);
            if (fromAxis < radius) {
                if (info != NULL) {
                    info->SetPoint(closest);
                    info->m_distance = distance;
                    info->SetSeparation(distance - sphere.radius);
                    info->m_kind = COLLISION_HIT_FACE;
                    info->SetNormal(-m_direction);
                }
                return true;
            }
            if (fromAxis < radius + sphere.radius) {
                Vector3 rim(m_axis.start + (closest - m_axis.start) * (radius / fromAxis));
                float rimSquared = DistanceSquared(sphere.center, rim);
                if (rimSquared < sphere.radius * sphere.radius) {
                    if (info != NULL) {
                        info->SetPoint(rim);
                        info->m_distance = std::sqrt(rimSquared);
                        info->SetSeparation(info->GetDistance() - sphere.radius);
                        info->m_kind = COLLISION_HIT_EDGE;
                        info->SetNormal((sphere.center - rim).Normalized());
                        if (distance < fromAxis) {
                            info->SetFaceNormal((closest - m_axis.start).Normalized());
                        } else {
                            info->SetFaceNormal(-m_direction);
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
    if (along > Dot(axis, axis)) {
        /* Beyond the end: the same for the end cap. */
        Plane cap(m_axis.end, m_direction);
        Vector3 closest;
        float distance = cap.Project(sphere.center, &closest);
        if (distance < sphere.radius) {
            float fromAxis = Distance(m_axis.end, closest);
            if (fromAxis < radius) {
                if (info != NULL) {
                    info->SetPoint(closest);
                    info->m_distance = distance;
                    info->SetSeparation(distance - sphere.radius);
                    info->m_kind = COLLISION_HIT_FACE;
                    info->SetNormal(m_direction);
                }
                return true;
            }
            if (fromAxis < radius + sphere.radius) {
                Vector3 rim(m_axis.end + (closest - m_axis.end) * (radius / fromAxis));
                float rimSquared = DistanceSquared(sphere.center, rim);
                if (rimSquared < sphere.radius * sphere.radius) {
                    if (info != NULL) {
                        info->SetPoint(rim);
                        info->m_distance = std::sqrt(rimSquared);
                        info->SetSeparation(info->GetDistance() - sphere.radius);
                        info->m_kind = COLLISION_HIT_EDGE;
                        info->SetNormal((sphere.center - rim).Normalized());
                        if (distance < fromAxis) {
                            info->SetFaceNormal((closest - m_axis.end).Normalized());
                        } else {
                            info->SetFaceNormal(m_direction);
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
    Vector3 foot(m_axis.start + axis * (along / Dot(axis, axis)));
    float footSquared = DistanceSquared(sphere.center, foot);
    float outer = radius + sphere.radius;
    if (footSquared < radius * radius) {
        /* The centre is inside the cylinder. */
        if (info != NULL) {
            info->SetPoint(sphere.center);
            info->m_distance = 0.0f;
            info->SetSeparation(-sphere.radius - (radius - std::sqrt(footSquared)));
            if (0.0f == footSquared) {
                info->m_kind = COLLISION_HIT_COINCIDENT;
                info->SetNormal(g_defaultHitNormal);
            } else {
                info->m_kind = COLLISION_HIT_INSIDE;
                info->SetNormal((sphere.center - foot).Normalized());
            }
        }
        return true;
    }
    if (footSquared < outer * outer) {
        if (info != NULL) {
            Vector3 normal((sphere.center - foot).Normalized());
            info->SetPoint(foot + normal * radius);
            info->SetNormal(normal);
            info->m_distance = std::sqrt(footSquared) - radius;
            info->SetSeparation(std::sqrt(footSquared) - radius - sphere.radius);
            info->m_kind = COLLISION_HIT_FACE;
        }
        return true;
    }
    return false;
}

bool RangeCylinder::TestLineSide(const Line *segment, CollisionHitInfo *info) {
    Vector3 worldDelta(segment->end - segment->start);
    Vector3 start(m_inverseWorld * segment->start);
    Vector3 delta(m_inverseWorld.TransformDirection(worldDelta));
    float radius = m_cylinder.GetRadius();
    if (start.x * start.x + start.y * start.y <= 1.0001f * (radius * radius)) {
        if (std::fabs(start.z) <= m_cylinder.GetHalfLength()) {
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
            Vector3 point(start + delta * t);
            if (std::fabs(point.z) <= m_cylinder.GetHalfLength()) {
                if (info != NULL) {
                    info->SetPoint(m_world * point);
                    info->m_distance = t * delta.Length();
                    info->SetSeparation(info->GetDistance());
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

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* The square of the distance from the origin to the segment from point to point plus direction
 * (name inferred). The North American Xbox release (0x3E660) takes both arguments in registers, as
 * that compiler does for a function that is local to its file. */
static float DistanceSquaredOriginToSegment(const Vector2 *point, const Vector2 *direction) {
    float along = -point->Dot(*direction);
    if (along > 0.0f) {
        float lengthSquared = direction->Dot(*direction);
        if (along >= lengthSquared) {
            const Vector2 &end = *point + *direction;
            return end.LengthSquared();
        }
        Vector2 nearest(*point + *direction * (along / lengthSquared));
        return nearest.LengthSquared();
    }
    return point->LengthSquared();
}

namespace SonicteamUSA {
namespace System {
namespace Range {

bool RangeCylinder::SweepSphereRim(float capZ, const Sphere *sphere, Vector3 *motion,
                                   const Vector3 *start, const Vector3 *delta,
                                   CollisionHitInfo *info) {
    /* Turn about the axis until the move has no x component; the centre then moves in the y-z
     * plane, along y = slope * z + offset, and meets the torus of the rim where a quartic in z
     * has a root. */
    float pitch;
    float roll;
    GetAngleXZ(delta, &pitch, &roll);
    Vector3 direction(RotateZ(*delta, -roll));
    Vector3 position(RotateZ(*start, -roll));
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
    float c = radiusSquared + q - sphere->radius * sphere->radius;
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
    if (SolveQuartic(&roots[0], &roots[1], &roots[2], &roots[3], cubic, quadratic, linear,
                     constant)) {
        float t = 100.0f;
        for (int i = 0; i < 4; i++) {
            float candidate = (roots[i] - position.z) / direction.z;
            if (0.0f <= candidate && candidate <= 1.0f && candidate < t) {
                t = candidate;
            }
        }
        if (0.0f <= t && t <= 1.0f) {
            *motion *= t;
            if (info != NULL) {
                Vector3 point(*delta * t + *start);
                Vector3 rim(point.x, point.y, 0.0f);
                rim = rim.Normalized() * m_cylinder.GetRadius();
                rim.z = capZ;
                info->SetPoint(m_world * rim);
                info->SetNormal(m_world.TransformDirection((point - rim).Normalized()));
                info->m_distance = sphere->radius;
                info->SetSeparation(0.0f);
                info->m_contact = COLLISION_CONTACT_TOUCHING;
                info->m_kind = COLLISION_HIT_FACE;
            }
            return true;
        }
        return false;
    }
    return false;
}

bool RangeCylinder::SweepSphereEndCap(const Sphere *sphere, Vector3 *motion, const Vector3 *start,
                                      const Vector3 *end, const Vector3 *delta,
                                      CollisionHitInfo *info) {
    float gap = m_cylinder.GetHalfLength() - (start->z - sphere->radius - 0.001f);
    if (gap < 0.0f && end->z - sphere->radius - 0.001f < m_cylinder.GetHalfLength()) {
        float t;
        if (0.0f != delta->z) {
            t = gap / delta->z;
        } else {
            t = 0.0f;
        }
        Vector3 point(*start + *delta * t);
        float reachSquared = 0.001f + m_cylinder.GetRadius();
        reachSquared *= reachSquared;
        if (point.x * point.x + point.y * point.y > reachSquared) {
            return false;
        }
        *motion *= t;
        if (info != NULL) {
            info->SetNormal(m_direction);
            point.z -= sphere->radius;
            info->SetPoint(m_world * point);
            info->m_distance = sphere->radius;
            info->SetSeparation(0.0f);
            info->m_contact = COLLISION_CONTACT_TOUCHING;
            info->m_kind = COLLISION_HIT_FACE;
        }
        return true;
    }
    return false;
}

bool RangeCylinder::SweepSphereStartCap(const Sphere *sphere, Vector3 *motion, const Vector3 *start,
                                        const Vector3 *end, const Vector3 *delta,
                                        CollisionHitInfo *info) {
    float gap = -m_cylinder.GetHalfLength() - (0.001f + (start->z + sphere->radius));
    if (gap > 0.0f && -m_cylinder.GetHalfLength() < 0.001f + (end->z + sphere->radius)) {
        float t;
        if (0.0f != delta->z) {
            t = gap / delta->z;
        } else {
            t = 0.0f;
        }
        Vector3 point(*start + *delta * t);
        float reachSquared = 0.001f + m_cylinder.GetRadius();
        reachSquared *= reachSquared;
        if (point.x * point.x + point.y * point.y > reachSquared) {
            return false;
        }
        *motion *= t;
        if (info != NULL) {
            info->SetNormal(-m_direction);
            point.z += sphere->radius;
            info->SetPoint(m_world * point);
            info->m_distance = sphere->radius;
            info->SetSeparation(0.0f);
            info->m_contact = COLLISION_CONTACT_TOUCHING;
            info->m_kind = COLLISION_HIT_FACE;
        }
        return true;
    }
    return false;
}

bool RangeCylinder::SweepSphere(const Sphere *sphere, Vector3 *motion, CollisionHitInfo *info) {
    float reach = 0.001f + (sphere->radius + m_boundingRadius);
    Line sweep(sphere->center, sphere->center + *motion);
    if (DistanceSquaredToSegment(&m_position, &sweep, NULL) > reach * reach) {
        return false;
    }
    Vector3 start(m_inverseWorld * sphere->center);
    Vector3 delta(m_inverseWorld.TransformDirection(*motion));
    Vector3 end(start + delta);
    if ((0.001f + (start.z + sphere->radius) < -m_cylinder.GetHalfLength() &&
         0.001f + (end.z + sphere->radius) < -m_cylinder.GetHalfLength()) ||
        (m_cylinder.GetHalfLength() < start.z - sphere->radius - 0.001f &&
         m_cylinder.GetHalfLength() < end.z - sphere->radius - 0.001f)) {
        return false;
    }
    Vector2 startAcross(start.x, start.y);
    float sideReach = 0.001f + (sphere->radius + m_cylinder.GetRadius());
    Vector2 deltaAcross(delta.x, delta.y);
    if (DistanceSquaredOriginToSegment(&startAcross, &deltaAcross) > sideReach * sideReach) {
        return false;
    }
    /* The original computes this squared distance but does not use it. */
    float startSquared = startAcross.LengthSquared();
    if (TestSphere(*sphere, info)) {
        motion->Clear();
        return true;
    }
    float radiusSquared = m_cylinder.GetRadius() * m_cylinder.GetRadius();
    Vector2 startInside(start.x, start.y);
    if (startInside.LengthSquared() <= radiusSquared) {
        Vector2 endInside(end.x, end.y);
        if (endInside.LengthSquared() <= radiusSquared) {
            /* Inside the side all the way: only a cap can be hit. */
            if (delta.z < 0.0f) {
                return SweepSphereEndCap(sphere, motion, &start, &end, &delta, info);
            }
            return SweepSphereStartCap(sphere, motion, &start, &end, &delta, info);
        }
    }
    if (std::fabs(delta.x) < 0.0001f && std::fabs(delta.y) < 0.0001f) {
        /* Moving along the axis: only a rim can be hit. */
        if (start.z > 0.0f && delta.z < 0.0f) {
            return SweepSphereRim(m_cylinder.GetHalfLength(), sphere, motion, &start, &delta, info);
        }
        if (start.z < 0.0f && delta.z > 0.0f) {
            return SweepSphereRim(-m_cylinder.GetHalfLength(), sphere, motion, &start, &delta,
                                  info);
        }
    } else {
        float outerSquared = 0.001f + (sphere->radius + m_cylinder.GetRadius());
        outerSquared *= outerSquared;
        Vector2 startOutside(start.x, start.y);
        if (startOutside.LengthSquared() >= outerSquared) {
            float root0;
            float root1;
            if (SolveQuadratic(delta.x * delta.x + delta.y * delta.y,
                               2.0f * (start.x * delta.x + start.y * delta.y),
                               start.x * start.x + start.y * start.y - outerSquared, &root0,
                               &root1)) {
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
                    Vector3 point(start + delta * t);
                    if (std::fabs(point.z) <= m_cylinder.GetHalfLength()) {
                        *motion *= t;
                        if (info != NULL) {
                            Vector3 normal(Vector3(point.x, point.y, 0.0f).Normalized());
                            Vector3 contact(normal * m_cylinder.GetRadius());
                            contact.z = point.z;
                            info->SetPoint(m_world * contact);
                            info->m_distance = sphere->radius;
                            info->SetSeparation(0.0f);
                            info->SetNormal(m_world.TransformDirection(normal));
                            info->m_contact = COLLISION_CONTACT_TOUCHING;
                            info->m_kind = COLLISION_HIT_FACE;
                        }
                        return true;
                    }
                    return SweepSphereCaps(sphere, motion, &start, &end, &delta, info);
                }
                return false;
            }
            return false;
        }
        return SweepSphereCaps(sphere, motion, &start, &end, &delta, info);
    }
    return false;
}

bool RangeCylinder::SweepSphereCaps(const Sphere *sphere, Vector3 *motion, const Vector3 *start,
                                    const Vector3 *end, const Vector3 *delta,
                                    CollisionHitInfo *info) {
    if (m_cylinder.GetHalfLength() < 0.001f + (start->z + sphere->radius) &&
        end->z - sphere->radius - 0.001f < m_cylinder.GetHalfLength()) {
        if (m_cylinder.GetHalfLength() < start->z - sphere->radius - 0.001f && delta->z < 0.0f &&
            SweepSphereEndCap(sphere, motion, start, end, delta, info)) {
            return true;
        }
        return SweepSphereRim(m_cylinder.GetHalfLength(), sphere, motion, start, delta, info);
    }
    if (-m_cylinder.GetHalfLength() > start->z - sphere->radius - 0.001f &&
        -m_cylinder.GetHalfLength() < 0.001f + (end->z + sphere->radius)) {
        if (-m_cylinder.GetHalfLength() > 0.001f + (start->z + sphere->radius) && delta->z > 0.0f &&
            SweepSphereStartCap(sphere, motion, start, end, delta, info)) {
            return true;
        }
        return SweepSphereRim(-m_cylinder.GetHalfLength(), sphere, motion, start, delta, info);
    }
    return false;
}

void RangeCylinder::SetTransform(const Vector3 *position, const Angle3 *rotation,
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

void RangeCylinder::SetTransform(const Matrix34 *matrix) {
    m_world = *matrix * Matrix34::Translation(GetCenter());
    RotateMatrix(&m_world, GetRotation(), GetRotateOrder());
    m_position.x = m_world.At(0, 3);
    m_position.y = m_world.At(1, 3);
    m_position.z = m_world.At(2, 3);
    m_inverseWorld = m_world.Inverse();
    UpdateAxis();
}

float RangeCylinder::GetHalfLength() {
    return m_cylinder.GetHalfLength();
}

void RangeCylinder::UpdateAxis() {
    Vector3 axis(0.0f, 0.0f, GetHalfLength());
    axis = m_world.TransformDirection(axis);
    m_axis.start = m_position - axis;
    m_axis.end = m_position + axis;
    m_direction = axis.Normalized();
}

void RangeCylinder::UpdateBoundingRadius() {
    float halfLength = m_cylinder.GetHalfLength();
    float radius = m_cylinder.GetRadius();
    m_boundingRadius = std::sqrt(halfLength * halfLength + radius * radius);
}

void RangeCylinder::Scale(const Vector3 *scale) {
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
    SetSize(scale->x * m_cylinder.GetRadius(), 0.0f, scale->z * m_cylinder.GetHalfLength());
}

void RangeCylinder::GetSize(float *x, float *y, float *z) {
    if (x != NULL) {
        *x = m_cylinder.GetRadius();
    }
    if (z != NULL) {
        *z = m_cylinder.GetHalfLength();
    }
}

void RangeCylinder::SetSize(float x, float y, float z) {
    m_cylinder.m_radius = x;
    m_cylinder.m_halfLength = z;
    UpdateBoundingRadius();
}

namespace {

bool TestRangeSphere(const RangeBase *range, const RangeBase *other) {
    const RangeCylinder *cylinder = static_cast<const RangeCylinder *>(range);
    const RangeSphere *sphere = static_cast<const RangeSphere *>(other);
    if (cylinder->TestBoundingSpheres(sphere)) {
        Sphere bounds(&sphere->m_position, sphere->GetRadius());
        /* Matching workaround: the table gets the mutable this of DetectIntersectionByMyMethods,
         * and this virtual test only reads the cylinder, but making TestSphere const changes two
         * instructions in RangeCapsule::TestSphere and four in RangeBox::TestLocalSphere. Revisit
         * when a const TestSphere keeps both matches. */
        return const_cast<RangeCylinder *>(cylinder)->TestSphere(bounds, NULL);
    }
    return false;
}

} // namespace

bool RangeCylinder::TestRangeBox(const RangeBase *range, const RangeBase *other) {
    const RangeCylinder *cylinder = static_cast<const RangeCylinder *>(range);
    const RangeBox *box = static_cast<const RangeBox *>(other);
    if (cylinder->TestBoundingSpheres(box)) {
        /* As in TestRangeCylinder, the cylinder is first turned about its axis until the box's
         * centre lies in its x-z plane. */
        Vector3 offset =
            cylinder->m_inverseWorld.TransformDirection(box->m_position - cylinder->m_position);
        float angle;
        if (std::fabs(offset.x) > 0.0001f) {
            angle = std::atan2(offset.y, offset.x);
        } else {
            angle = 0.0f;
        }
        Matrix34 rotation = Matrix34::RotationZ(-angle) * cylinder->m_inverseWorld;
        offset = rotation.TransformDirection(box->m_position - cylinder->m_position);
        /* The box's axes in the turned space, then the separating axis test. */
        rotation *= *box->GetWorldMatrix();
        Vector3 axisX(rotation.values[0][0], rotation.values[1][0], rotation.values[2][0]);
        Vector3 axisY(rotation.values[0][1], rotation.values[1][1], rotation.values[2][1]);
        Vector3 axisZ(rotation.values[0][2], rotation.values[1][2], rotation.values[2][2]);
        Vector3 halfSize(box->GetHalfSize());
        float h = cylinder->m_cylinder.GetHalfLength();
        float r = cylinder->m_cylinder.GetRadius();
        float sine;
        float cosine;
        float distance;

        if (std::fabs(offset.x) >
            0.001f + (r + halfSize.x * std::fabs(axisX.x) + halfSize.y * std::fabs(axisY.x) +
                      halfSize.z * std::fabs(axisZ.x))) {
            return false;
        }

        if (std::fabs(offset.z) >
            0.001f + (h + halfSize.x * std::fabs(axisX.z) + halfSize.y * std::fabs(axisY.z) +
                      halfSize.z * std::fabs(axisZ.z))) {
            return false;
        }

        GetDirectionSineCosine(&sine, &cosine, axisX.y, axisX.x);
        distance = Dot(offset, axisX);
        if (std::fabs(distance) >
            0.001f + (halfSize.x + r * (std::fabs(cosine * axisX.x) + std::fabs(sine * axisX.y)) +
                      h * std::fabs(axisX.z))) {
            return false;
        }

        GetDirectionSineCosine(&sine, &cosine, axisY.y, axisY.x);
        distance = Dot(offset, axisY);
        if (std::fabs(distance) >
            0.001f + (halfSize.y + r * (std::fabs(cosine * axisY.x) + std::fabs(sine * axisY.y)) +
                      h * std::fabs(axisY.z))) {
            return false;
        }

        GetDirectionSineCosine(&sine, &cosine, axisZ.y, axisZ.x);
        distance = Dot(offset, axisZ);
        if (std::fabs(distance) >
            0.001f + (halfSize.z + r * (std::fabs(cosine * axisZ.x) + std::fabs(sine * axisZ.y)) +
                      h * std::fabs(axisZ.z))) {
            return false;
        }

        if (std::fabs(-offset.z * axisX.x + offset.x * axisX.z) >
            0.001f + (r * std::fabs(axisX.z) + h * std::fabs(axisX.x) +
                      halfSize.y * std::fabs(axisZ.y) + halfSize.z * std::fabs(axisY.y))) {
            return false;
        }

        if (std::fabs(-offset.z * axisY.x + offset.x * axisY.z) >
            0.001f + (r * std::fabs(axisY.z) + h * std::fabs(axisY.x) +
                      halfSize.z * std::fabs(axisX.y) + halfSize.x * std::fabs(axisZ.y))) {
            return false;
        }

        if (std::fabs(-offset.z * axisZ.x + offset.x * axisZ.z) >
            0.001f + (r * std::fabs(axisZ.z) + h * std::fabs(axisZ.x) +
                      halfSize.x * std::fabs(axisY.y) + halfSize.y * std::fabs(axisX.y))) {
            return false;
        }

        GetDirectionSineCosine(&sine, &cosine, axisX.x, -axisX.y);
        if (std::fabs(-offset.x * axisX.y + offset.y * axisX.x) >
            0.001f + (r * (std::fabs(cosine * axisX.y) + std::fabs(sine * axisX.x)) +
                      halfSize.y * std::fabs(axisZ.z) + halfSize.z * std::fabs(axisY.z))) {
            return false;
        }

        GetDirectionSineCosine(&sine, &cosine, axisY.x, -axisY.y);
        if (std::fabs(-offset.x * axisY.y + offset.y * axisY.x) >
            0.001f + (r * (std::fabs(cosine * axisY.y) + std::fabs(sine * axisY.x)) +
                      halfSize.z * std::fabs(axisX.z) + halfSize.x * std::fabs(axisZ.z))) {
            return false;
        }

        GetDirectionSineCosine(&sine, &cosine, axisZ.x, -axisZ.y);
        return !(std::fabs(-offset.x * axisZ.y + offset.y * axisZ.x) >
                 0.001f + (r * (std::fabs(cosine * axisZ.y) + std::fabs(sine * axisZ.x)) +
                           halfSize.x * std::fabs(axisY.z) + halfSize.y * std::fabs(axisX.z)));
    }
    return false;
}

const Matrix34 *RangeCapsule::GetWorldMatrix() const {
    return &m_world;
}

namespace {

bool TestRangeCapsule(const RangeBase *range, const RangeBase *other) {
    /* Declaring capsuleEnd at its first use swaps r30 and r31 in 15 instructions. */
    const Vector3 *capsuleEnd;

    const RangeCylinder *cylinder = static_cast<const RangeCylinder *>(range);
    const RangeCapsule *capsule = static_cast<const RangeCapsule *>(other);
    if (cylinder->TestBoundingSpheres(capsule)) {
        /* As in TestRangeCylinder: the cylinder is turned about its axis until the capsule's centre
         * lies in its x-z plane, and the capsule about its own axis likewise. */
        Vector3 offset =
            cylinder->m_inverseWorld.TransformDirection(capsule->m_position - cylinder->m_position);
        float angle;
        if (std::fabs(offset.x) > 0.0001f) {
            angle = std::atan2(offset.y, offset.x);
        } else {
            angle = 0.0f;
        }
        Vector3 otherOffset =
            capsule->m_inverseWorld.TransformDirection(cylinder->m_position - capsule->m_position);
        float otherAngle;
        if (std::fabs(otherOffset.x) > 0.0001f) {
            otherAngle = std::atan2(otherOffset.y, otherOffset.x);
        } else {
            otherAngle = 0.0f;
        }
        Matrix34 rotation = Matrix34::RotationZ(-angle) * cylinder->m_inverseWorld;
        offset = rotation.TransformDirection(capsule->m_position - cylinder->m_position);
        /* The capsule's axes in the turned space, then the separating axis test of the
         * cylinder against the capsule's cylinder part (its segment widened by its radius). */
        rotation *= *capsule->GetWorldMatrix() * Matrix34::RotationZ(otherAngle);
        Vector3 axisX(rotation.values[0][0], rotation.values[1][0], rotation.values[2][0]);
        Vector3 axisY(rotation.values[0][1], rotation.values[1][1], rotation.values[2][1]);
        Vector3 axisZ(rotation.values[0][2], rotation.values[1][2], rotation.values[2][2]);
        float h = cylinder->m_cylinder.GetHalfLength();
        float r = cylinder->m_cylinder.GetRadius();
        float otherH = capsule->m_capsule.GetHalfLength();
        float otherR = capsule->m_capsule.GetRadius();
        float sine;
        float cosine;
        float length;

        if (std::fabs(offset.x) > 0.001f + (r + otherR + otherH * std::fabs(axisZ.x))) {
            return false;
        }

        if (std::fabs(offset.z) > 0.001f + (h + otherR + otherH * std::fabs(axisZ.z))) {
            return false;
        }

        GetDirectionSineCosine(&sine, &cosine, axisX.y, axisX.x);
        float distance = Dot(offset, axisX);
        if (std::fabs(distance) >
            0.001f + (otherR + r * (std::fabs(cosine * axisX.x) + std::fabs(sine * axisX.y)) +
                      h * std::fabs(axisX.z))) {
            return false;
        }

        GetDirectionSineCosine(&sine, &cosine, axisZ.y, axisZ.x);
        distance = Dot(offset, axisZ);
        if (std::fabs(distance) >
            0.001f +
                (otherH + otherR + r * (std::fabs(cosine * axisZ.x) + std::fabs(sine * axisZ.y)) +
                 h * std::fabs(axisZ.z))) {
            return false;
        }

        length = std::sqrt(axisY.x * axisY.x + axisY.z * axisY.z);
        if (std::fabs(-offset.z * axisY.x + offset.x * axisY.z) >
            0.001f + (r * std::fabs(axisY.z) + h * std::fabs(axisY.x) +
                      otherH * std::fabs(axisX.y) + otherR * length)) {
            return false;
        }

        length = std::sqrt(axisZ.z * axisZ.z + axisZ.x * axisZ.x);
        if (std::fabs(-offset.z * axisZ.x + offset.x * axisZ.z) >
            0.001f + (r * std::fabs(axisZ.z) + h * std::fabs(axisZ.x) + otherR * length)) {
            return false;
        }

        length = std::sqrt(axisY.x * axisY.x + axisY.y * axisY.y);
        GetDirectionSineCosine(&sine, &cosine, axisY.x, -axisY.y);
        if (std::fabs(-offset.x * axisY.y + offset.y * axisY.x) >
            0.001f + (r * (std::fabs(cosine * axisY.y) + std::fabs(sine * axisY.x)) +
                      otherH * std::fabs(axisX.z) + otherR * length)) {
            return false;
        }

        length = std::sqrt(axisZ.y * axisZ.y + axisZ.x * axisZ.x);
        GetDirectionSineCosine(&sine, &cosine, axisZ.x, -axisZ.y);
        if (std::fabs(-offset.x * axisZ.y + offset.y * axisZ.x) >
            0.001f +
                (r * (std::fabs(cosine * axisZ.y) + std::fabs(sine * axisZ.x)) + otherR * length)) {
            return false;
        }

        /* The capsule's end spheres against the cylinder's nearer cap: the point of the cap's
         * rim nearest each end, and the end's offset from that point measured along the cap's
         * axis, the rim direction and the centre offset. */
        offset = capsule->m_axis.start - cylinder->m_position;
        float along = Dot(offset, cylinder->m_direction);
        /* As with the radius below, the first end uses the getters and the second uses
         * the saved dimensions. The negative arm copies the half length before negation. */
        Vector3 capCenter =
            cylinder->m_direction * (along > 0.0f ? cylinder->m_cylinder.GetHalfLength()
                                                  : -cylinder->m_cylinder.GetHalfLength());
        Vector3 rim = Cross(capCenter, offset);
        /* The original tests whether the end lies on the cylinder's axis here but does nothing
         * with the result. */
        if (std::fabs(rim.x) < 0.001f && std::fabs(rim.y) < 0.001f && std::fabs(rim.z) < 0.001f) {
        }
        rim = Cross(rim, capCenter).Normalized() * cylinder->m_cylinder.GetRadius();
        Vector3 rimPoint = cylinder->m_position + capCenter + rim;
        Vector3 toEnd = capsule->m_axis.start - rimPoint;
        if (Dot(toEnd, capsule->m_direction) > -0.001f) {
            toEnd.Normalize();
            float alongAxis = Dot(toEnd, capCenter);
            float alongRim = Dot(toEnd, rim);
            float alongOffset = Dot(toEnd, offset);
            if (std::fabs(alongOffset) >
                0.001f + (otherR + (std::fabs(alongRim) + std::fabs(alongAxis)))) {
                return false;
            }
        }

        capsuleEnd = &capsule->m_axis.end;
        offset = *capsuleEnd - cylinder->m_position;
        along = Dot(offset, cylinder->m_direction);
        capCenter = cylinder->m_direction * (along > 0.0f ? h : -h);
        rim = Cross(capCenter, offset);
        if (std::fabs(rim.x) < 0.001f && std::fabs(rim.y) < 0.001f && std::fabs(rim.z) < 0.001f) {
        }
        rim = Cross(rim, capCenter).Normalized() * r;
        rimPoint = cylinder->m_position + capCenter + rim;
        toEnd = *capsuleEnd - rimPoint;
        if (Dot(toEnd, capsule->m_direction) < 0.001f) {
            toEnd.Normalize();
            float alongAxis = Dot(toEnd, capCenter);
            float alongRim = Dot(toEnd, rim);
            float alongOffset = Dot(toEnd, offset);
            if (std::fabs(alongOffset) >
                0.001f + (otherR + (std::fabs(alongRim) + std::fabs(alongAxis)))) {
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

/* On the y axis (x equal to 0) the cosine is 0 and the sine 1, also when y is negative; for the
 * zero vector the sine is 0 too. */
void GetDirectionSineCosine(float *sine, float *cosine, float y, float x) {
    if (x == 0.0f) {
        *cosine = 0.0f;
        *sine = (y == 0.0f) ? 0.0f : 1.0f;
        return;
    }
    GetSineCosine(sine, cosine, std::atan2(y, x));
}

namespace SonicteamUSA {
namespace System {
namespace Range {

const Matrix34 *RangeCylinder::GetWorldMatrix() const {
    return &m_world;
}

namespace {

bool TestRangeCylinder(const RangeBase *range, const RangeBase *other) {
    const RangeCylinder *cylinder = static_cast<const RangeCylinder *>(range);
    const RangeCylinder *otherCylinder = static_cast<const RangeCylinder *>(other);
    if (cylinder->TestBoundingSpheres(otherCylinder)) {
        /* Both cylinders are round about their axes (local z), so each is first turned about its
         * axis until the other's centre lies in its x-z plane. */
        Vector3 offset = cylinder->m_inverseWorld.TransformDirection(otherCylinder->m_position -
                                                                     cylinder->m_position);
        float angle;
        if (std::fabs(offset.x) > 0.0001f) {
            angle = std::atan2(offset.y, offset.x);
        } else {
            angle = 0.0f;
        }
        Vector3 otherOffset = otherCylinder->m_inverseWorld.TransformDirection(
            cylinder->m_position - otherCylinder->m_position);
        float otherAngle;
        if (std::fabs(otherOffset.x) > 0.0001f) {
            otherAngle = std::atan2(otherOffset.y, otherOffset.x);
        } else {
            otherAngle = 0.0f;
        }
        Matrix34 rotation = Matrix34::RotationZ(-angle) * cylinder->m_inverseWorld;
        offset = rotation.TransformDirection(otherCylinder->m_position - cylinder->m_position);
        /* The other cylinder's axes in the turned space, then the separating axis test. A disc of
         * radius r reaches r * (|cosine * a| + |sine * b|) along an axis, with the sine and cosine
         * of the angle of the axis's components in the disc's plane (GetDirectionSineCosine). */
        rotation *= *otherCylinder->GetWorldMatrix() * Matrix34::RotationZ(otherAngle);
        Vector3 axisX(rotation.values[0][0], rotation.values[1][0], rotation.values[2][0]);
        Vector3 axisY(rotation.values[0][1], rotation.values[1][1], rotation.values[2][1]);
        Vector3 axisZ(rotation.values[0][2], rotation.values[1][2], rotation.values[2][2]);
        float h = cylinder->m_cylinder.GetHalfLength();
        float r = cylinder->m_cylinder.GetRadius();
        float otherH = otherCylinder->m_cylinder.GetHalfLength();
        float otherR = otherCylinder->m_cylinder.GetRadius();
        float sine0;
        float cosine0;
        float sine1;
        float cosine1;

        GetDirectionSineCosine(&sine0, &cosine0, axisY.x, axisX.x);
        if (std::fabs(offset.x) >
            0.001f + (r + otherR * (std::fabs(cosine0 * axisX.x) + std::fabs(sine0 * axisY.x)) +
                      otherH * std::fabs(axisZ.x))) {
            return false;
        }

        GetDirectionSineCosine(&sine0, &cosine0, axisY.z, axisX.z);
        if (std::fabs(offset.z) >
            0.001f + (h + otherR * (std::fabs(cosine0 * axisX.z) + std::fabs(sine0 * axisY.z)) +
                      otherH * std::fabs(axisZ.z))) {
            return false;
        }

        GetDirectionSineCosine(&sine1, &cosine1, axisX.y, axisX.x);
        float distance = Dot(offset, axisX);
        if (std::fabs(distance) >
            0.001f + (otherR + r * (std::fabs(cosine1 * axisX.x) + std::fabs(sine1 * axisX.y)) +
                      h * std::fabs(axisX.z))) {
            return false;
        }

        GetDirectionSineCosine(&sine1, &cosine1, axisZ.y, axisZ.x);
        distance = Dot(offset, axisZ);
        if (std::fabs(distance) >
            0.001f + (otherH + r * (std::fabs(cosine1 * axisZ.x) + std::fabs(sine1 * axisZ.y)) +
                      h * std::fabs(axisZ.z))) {
            return false;
        }

        cosine0 = (0.0f == axisX.x * axisY.z + axisX.z * -axisY.x) ? 0.0f : 1.0f;
        if (std::fabs(-offset.z * axisY.x + offset.x * axisY.z) >
            0.001f + (r * std::fabs(axisY.z) + h * std::fabs(axisY.x) +
                      otherH * std::fabs(axisX.y) + otherR * std::fabs(cosine0 * axisZ.y))) {
            return false;
        }

        GetDirectionSineCosine(&sine0, &cosine0, axisY.x * axisZ.z + axisY.z * -axisZ.x,
                               axisX.x * axisZ.z + axisX.z * -axisZ.x);
        if (std::fabs(-offset.z * axisZ.x + offset.x * axisZ.z) >
            0.001f + (r * std::fabs(axisZ.z) + h * std::fabs(axisZ.x) +
                      otherR * (std::fabs(cosine0 * axisY.y) + std::fabs(sine0 * axisX.y)))) {
            return false;
        }

        GetDirectionSineCosine(&sine1, &cosine1, axisY.x, -axisY.y);
        cosine0 = (0.0f == axisX.x * -axisY.y + axisX.y * axisY.x) ? 0.0f : 1.0f;
        if (std::fabs(-offset.x * axisY.y + offset.y * axisY.x) >
            0.001f + (r * (std::fabs(cosine1) * std::fabs(axisY.y) +
                           std::fabs(sine1) * std::fabs(axisY.x)) +
                      otherH * std::fabs(axisX.z) + otherR * cosine0 * std::fabs(axisZ.z))) {
            return false;
        }

        GetDirectionSineCosine(&sine1, &cosine1, axisZ.x, -axisZ.y);
        GetDirectionSineCosine(&sine0, &cosine0, axisY.x * -axisZ.y + axisY.y * axisZ.x,
                               axisX.x * -axisZ.y + axisX.y * axisZ.x);
        return !(std::fabs(-offset.x * axisZ.y + offset.y * axisZ.x) >
                 0.001f + (r * (std::fabs(cosine1) * std::fabs(axisZ.y) +
                                std::fabs(sine1) * std::fabs(axisZ.x)) +
                           otherR * (std::fabs(cosine0 * axisY.z) + std::fabs(sine0 * axisX.z))));
    }
    return false;
}

} // namespace

void RangeCylinder::DrawDebug() {}

void RangeCylinder::SetRotation(const Angle3 *rotation) {
    m_cylinder.m_rotation = *rotation;
    UpdateTransformFlags();
    if (m_owner.lock()) {
        CharaColli::CharaColliBase *owner = m_owner.lock().get();
        SetTransform(owner->GetPosition(), owner->GetRotation(), owner->GetRotateOrder());
    }
}

void RangeCylinder::SetCenter(const Vector3 *center) {
    m_cylinder.m_center = ToRwV3d(*center);
    UpdateTransformFlags();
    if (m_owner.lock()) {
        CharaColli::CharaColliBase *owner = m_owner.lock().get();
        SetTransform(owner->GetPosition(), owner->GetRotation(), owner->GetRotateOrder());
    }
}

RotateOrder RangeCylinder::GetRotateOrder() {
    return m_cylinder.m_order;
}

const Angle3 *RangeCylinder::GetRotation() {
    return &m_cylinder.m_rotation;
}

Vector3 RangeCylinder::GetCenter() {
    return ToVector3(&m_cylinder.m_center);
}

Angle3 RangeCylinder::GetWorldRotation() {
    if (!m_owner.expired()) {
        boost::shared_ptr<CharaColli::CharaColliBase> owner(m_owner);
        owner->UpdateTransform();
        return MatrixToRotation(&m_world, owner->GetRotateOrder());
    }
    return MatrixToRotation(&m_world, m_cylinder.m_order);
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
