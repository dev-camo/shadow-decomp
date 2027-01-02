#ifndef GAME_COLLISION_RANGESPHERESHAPE_H
#define GAME_COLLISION_RANGESPHERESHAPE_H

#include "Game/Math/Geometry.h"
#include "Game/Math/ToRwV3d.h"
#include <rw/rwcore.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

/* The shape of a RangeSphere, relative to the collision object that owns the range (name inferred).
 * DebugDispSphere keeps one, too.
 *
 * The centre is an RwV3d, unlike that of Geometry's Sphere: the constructor (USA (GUPE8P)
 * 0x80035CEC) converts its vector through a zero template (0x804AB040), as the conversions to RwV3d
 * elsewhere do, and DebugDispSphere converts it back with ToVector3 before it draws. */
struct RangeSphereShape {
    RangeSphereShape(const Vector3 &center, float radius)
        : m_center(ToRwV3d(center)), m_radius(radius) {}

    /* 0x00 */ RwV3d m_center;
    /* 0x0C */ float m_radius;
};
CHECK_SIZEOF(RangeSphereShape, 0x10);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

#endif
