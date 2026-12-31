#ifndef GAME_COLLISION_RANGECYLINDERSHAPE_H
#define GAME_COLLISION_RANGECYLINDERSHAPE_H

#include "Game/Math/RotateOrder.h"
#include "Game/Math/Geometry.h"
#include <rw/rwcore.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

/* The shape of a RangeCylinder, relative to the collision object that owns the range (name
 * inferred). DebugDispCylinder keeps one, too. The cylinder lies along its z axis. The constructor
 * is at USA (GUPE8P) 0x80034854, in RangeCylinder.cpp. */
struct RangeCylinderShape {
    RangeCylinderShape(const Vector3 &center, const Angle3 &rotation, RotateOrder order,
                       float halfLength, float radius);

    /* 0x00 */ RwV3d m_center;
    /* 0x0C */ float m_halfLength;
    /* 0x10 */ float m_radius;
    /* 0x14 */ Angle3 m_rotation;
    /* 0x20 */ RotateOrder m_order; /* of m_rotation */
};
CHECK_SIZEOF(RangeCylinderShape, 0x24);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

#endif
