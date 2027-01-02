#ifndef GAME_COLLISION_RANGEBOXSHAPE_H
#define GAME_COLLISION_RANGEBOXSHAPE_H

#include "Game/Math/RotateOrder.h"
#include "Game/Math/Geometry.h"
#include "Game/Math/ToRwV3d.h"
#include <rw/rwcore.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

/* The shape of a RangeBox or a RangePlane, relative to the collision object that owns the range
 * (name inferred). DebugDispBox keeps one, too. */
struct RangeBoxShape {
    RangeBoxShape(const Vector3 &center, const Vector3 &halfSize, const Angle3 &rotation,
                  RotateOrder order)
        : m_center(ToRwV3d(center)), m_halfSize(ToRwV3d(halfSize)), m_rotation(rotation),
          m_order(order) {}

    /* 0x00 */ RwV3d m_center;
    /* 0x0C */ RwV3d m_halfSize;
    /* 0x18 */ Angle3 m_rotation;
    /* 0x24 */ RotateOrder m_order; /* of m_rotation */
};
CHECK_SIZEOF(RangeBoxShape, 0x28);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

#endif
