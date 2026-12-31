#ifndef GAME_VEHICLE_VEHICLECOLLISION_H
#define GAME_VEHICLE_VEHICLECOLLISION_H

#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"

namespace Vehicle {
class TVehicleBase;
} // namespace Vehicle

/* How the vehicles and the gadgets that fall or are thrown meet the collision of the world. All
 * names are inferred from what the functions do. */

/* Returns whether the segment meets a surface that kills (attribute 0x20; for the player such a
 * surface sets the touch flag FallDead). A segment shorter than 0.01 meets none. The reference is
 * inferred: VehicleCharaColli::Move passes the segment that the constructor has just built, with no
 * reload of its address, as for a temporary. */
bool HitsDeadSurface(const Sonicteam::System::Geometry::Line &segment);

/* The bits of the flags of MoveSphereWithCollision. */
enum SweepFlag {
    /* Set by the call when there is ground below the sphere, otherwise reset. */
    SWEEP_FLAG_GROUND = 0,
    /* The sphere bounces off what it hits at an angle; without this flag it slides along. A head-on
     * hit stops it either way. */
    SWEEP_FLAG_BOUNCE = 1
};

/* Moves a sphere of the given radius from *position along *movement, as far as the collision of the
 * world lets it. Returns whether it hit something.
 * - *position becomes the new centre.
 * - At each hit, *movement loses the part that points into the surface, unless it points away from
 *   the surface (its dot product with the normal is above 0). When nothing is left along the
 *   surface, *movement becomes 0. Otherwise SWEEP_FLAG_BOUNCE sends that part back, multiplied by
 *   half the cosine of the angle between it and *movement: with an upward normal, (3, -4, 0)
 *   becomes (3, 1.6, 0).
 * - Then SWEEP_FLAG_GROUND is set when something lies below the new centre, at a distance above 0
 *   and up to 1.5 * radius, and *movement does not point up (its y is at most 0.1).
 * - vehicle may be null, as it is for the gadgets. Its own two collision objects (GetRideColli and
 *   GetHitColli) do not count, and it gets an OnCollision for each hit from which *movement does
 *   not point away.
 * - extraMask adds to the attributes of the surfaces that count (0x1A93).
 *
 * Seven gadgets call it (Bomb::Bomb, HealingUnit::HealingUnit, Parachute::Parachute and the four
 * containers). Each fetches the CharaColliManager just before the call and does not use it. The PS2
 * release (SLUS-21261) and the North American Xbox release do the same in all seven. */
bool MoveSphereWithCollision(Vehicle::TVehicleBase *vehicle, Vector3 *position, Vector3 *movement,
                             BitSet32 *flags, float radius, int extraMask);
/* The same. When the test below the new centre finds a hit at a distance above 0, it also stores
 * the point and the normal of that hit, whatever *movement is; otherwise it leaves both alone. Both
 * pointers may be null. */
bool MoveSphereWithCollision(Vector3 *groundPoint, Vector3 *groundNormal,
                             Vehicle::TVehicleBase *vehicle, Vector3 *position, Vector3 *movement,
                             BitSet32 *flags, float radius, int extraMask);

#endif
