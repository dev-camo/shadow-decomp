#ifndef GAME_COLLISION_COLLISIONPLANE_H
#define GAME_COLLISION_COLLISIONPLANE_H

#include "Game/Math/Vector3.h"
#include "layout_check.h"
#include <list>

namespace SonicteamUSA {
namespace System {
namespace Collision {

/* A plane that the two triangle tests of SphereTriangle.h check a triangle against (name
 * inferred; layout from TestSphereTriangle, which reads the point at 0x8 and the normal at 0x14 of
 * each list node, after the node's two links). */
struct CollisionPlane {
    /* 0x0 */ Vector3 point;
    /* 0xC */ Vector3 normal;
};
CHECK_SIZEOF_GC(CollisionPlane, 0x18);

/* The list of planes that the two triangle tests walk. The game never passes one: the only caller
 * of CollisionManager's SweepSphereInWorld, FindHitsAlongMotionInWorld, passes 0. The out-of-line
 * copies of its end, begin and postfix increment follow SweepSphereTriangle, which first uses them
 * (USA (GUPE8P) 0x80023AA0-0x80023B24: end calls the sentinel accessor at 0x80023AD4, which returns
 * the list's address plus 4). It is not a CollisionResultList, whose nodes link at 0x1C. */
typedef std::list<CollisionPlane> CollisionPlaneList;

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

#endif
