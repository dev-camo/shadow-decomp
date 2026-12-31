#ifndef GAME_COLLISION_RANGECAPSULESHAPE_H
#define GAME_COLLISION_RANGECAPSULESHAPE_H

#include "Game/Math/RotateOrder.h"
#include "Game/Math/Geometry.h"
#include <rw/rwcore.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

/* The shape of a RangeCapsule, relative to the collision object that owns the range (name
 * inferred). DebugDispCapsule keeps one, too. The capsule lies along its z axis; the half length is
 * that of its straight part, so each end reaches a radius farther. The constructor is at USA
 * (GUPE8P) 0x80030A5C, in RangeCapsule.cpp. RangeCylinderShape has the same members. */
struct RangeCapsuleShape {
    RangeCapsuleShape(const Vector3 &center, const Angle3 &rotation, RotateOrder order,
                      float halfLength, float radius);

    /* Matching workaround: no copy of these inline accessors is known; they are inferred from the
     * assignment of the registers. Reading the members through them gives the original's registers
     * in RangeCapsule::TestLineSide (f31 for both loads of the half length, f30 for the root t, USA
     * (GUPE8P) 0x8002FFF0 and 0x80030154) and leaves every other function that reads them
     * unchanged; reading the members directly swaps f30 and f31 there. Revisit if a release with a
     * copy turns up. */
    float GetHalfLength() const {
        return m_halfLength;
    }
    float GetRadius() const {
        return m_radius;
    }

    /* 0x00 */ RwV3d m_center;
    /* 0x0C */ float m_halfLength;
    /* 0x10 */ float m_radius;
    /* 0x14 */ Angle3 m_rotation;
    /* 0x20 */ RotateOrder m_order; /* of m_rotation */
};
CHECK_SIZEOF(RangeCapsuleShape, 0x24);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

#endif
