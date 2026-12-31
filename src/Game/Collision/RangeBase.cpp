/* SonicteamUSA::System::Range::RangeBase (USA (GUPE8P) 0x80028C94 to 0x80029378): the base of the
 * range classes, followed in the link by RangeBox's file. Besides the class's own functions it
 * keeps the out-of-line copies of the shared and weak pointer functions for CharaColliBase that its
 * owner tests use, and of CharaColliBase::GetRotateOrder.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/Collision/RangeBase.h"

#include "Game/Collision/CharaColliBase.h"
#include "boost/shared_ptr.hpp"

using Sonicteam::System::Geometry::Line;

namespace SonicteamUSA {
namespace System {
namespace Range {

RangeBase::RangeBase(s32 type, const Vector3 &position, u32 flags, u32 id,
                     boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : m_position(position), m_type(type), m_enabled(true), m_flags(flags), m_id(id),
      m_owner(owner) {}

RangeBase::~RangeBase() {}

void RangeBase::UpdateTransformFlags() {
    const Vector3 &center = GetCenter();
    if (0.0f == center.x && 0.0f == center.y && 0.0f == center.z) {
        m_transformFlags = 0;
    } else {
        m_transformFlags = TRANSFORM_HAS_OFFSET;
    }

    const Angle3 *rotation = GetRotation();
    if (0.0f != rotation->x) {
        m_transformFlags |= TRANSFORM_ROTATED_X;
    }
    if (0.0f != rotation->y) {
        m_transformFlags |= TRANSFORM_ROTATED_Y;
    }
    if (0.0f != rotation->z) {
        m_transformFlags |= TRANSFORM_ROTATED_Z;
    }
}

bool RangeBase::TestBoundingSpheres(const RangeBase *other) const {
    float radius = 0.001f + (m_boundingRadius + other->m_boundingRadius);
    return DistanceSquared(m_position, other->m_position) <= radius * radius;
}

bool RangeBase::IsNearVerticalLine(const Vector3 *point, const Line *segment, float radius,
                                   Vector3 *closest, float *distanceSq) {
    //! @bug Every caller passes the square of its radius already, which is squared again below.
    float horizontalSq = (point->x - segment->start.x) * (point->x - segment->start.x) +
                         (point->z - segment->start.z) * (point->z - segment->start.z);
    if (horizontalSq > radius * radius) {
        return false;
    }

    Vector3 direction = segment->end - segment->start;
    Vector3 offset = *point - segment->start;
    float along = Dot(offset, direction);
    if (along > 0.0f) {
        if (along >= Dot(direction, direction)) {
            if (closest) {
                *closest = segment->end;
            }
            float endSq = DistanceSquared(*point, segment->end);
            if (distanceSq) {
                *distanceSq = endSq;
            }
            return endSq <= radius * radius;
        }
        if (closest) {
            closest->x = segment->start.x;
            closest->y = point->y;
            closest->z = segment->start.z;
        }
        if (distanceSq) {
            *distanceSq = horizontalSq;
        }
        return true;
    }

    if (closest) {
        *closest = segment->start;
    }
    float startSq = offset.LengthSquared();
    if (distanceSq) {
        *distanceSq = startSq;
    }
    return startSq <= radius * radius;
}

RotateOrder RangeBase::GetOwnerRotateOrder() {
    boost::shared_ptr<CharaColli::CharaColliBase> owner = m_owner.lock();
    if (owner) {
        return owner->GetRotateOrder();
    }
    return ROTATE_ORDER_XYZ;
}

void RangeBase::UpdateOwnerTransform() {
    boost::shared_ptr<CharaColli::CharaColliBase> owner = m_owner.lock();
    if (owner) {
        owner->UpdateTransform();
        /* The original destroys owner on this path before its own exit, as this return does. */
        return;
    }
}

void RangeBase::UnkSlot15() {}

void RangeBase::DrawDebug() {}

RotateOrder RangeBase::GetRotateOrder() {
    return ROTATE_ORDER_XYZ;
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
