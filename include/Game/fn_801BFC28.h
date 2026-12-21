#ifndef GAME_FN_801BFC28_H
#define GAME_FN_801BFC28_H

#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"

namespace Vehicle {
class TVehicleBase;
} // namespace Vehicle

/* Whether the hit that fn_800979E8 reports for the segment has bit 0x20 in its attribute word
 * (behaviour from its body; the meaning of the bit and the original name are unknown). It returns
 * false without a test when the segment is shorter than 0.01 (squared length below 0.0001), and
 * when fn_800979E8 stores no attribute (no hit, or a distance that is not positive), since the
 * word starts at 0. The car's code calls it at USA (GUPE8P) 0x801BC430, and fn_80333590 at
 * 0x80333690. The reference parameter is inferred: fn_80333590 passes the segment that the
 * constructor has just built, with no reload of its address, as for a temporary. */
extern "C" bool fn_801BFB70(const Sonicteam::System::Geometry::Line &segment);

/* The ground sweep of the vehicles and of the dropped and thrown gadgets (behaviour inferred from
 * the bodies, Game/fn_801BFB70.cpp; what the tests are for and the original names are unknown). The
 * parameter names are inferred.
 *
 * fn_801BFC28 passes 0, 0 and its arguments to USA (GUPE8P) fn_801BFC68 (0x801BFC68; Japan
 * (GUPJ8P) 0x801BFFCC, PAL (GUPP8P) 0x801C0008). That clears bit 0 of flags, passes bit 1 as the
 * sweep's slide flag, moves position along movement with a budget of 8 hits (checked only between
 * the sweep's passes, so the last pass handles all of its hits) and sets bit 0 again when the
 * segment from the new position to 1.5 * radius below it hits something with a positive distance
 * and movement's y component is at most 0.1. It returns whether the moving sphere hit anything.
 * The HEALING_UNIT gadget's unit passes 0 for vehicle and mask, the address of a copy of its
 * previous position, its movement since then and 10 for radius; Vehicle::BirdBase::Update
 * (0x802CB9F0) passes its own object as vehicle, whose collision objects (TVehicleBase::fn_801B6350
 * and fn_801B6380) the tests then skip.
 *
 * The seven callers that pass 0 for vehicle (the calls at USA 0x800EE8DC, 0x800F7028, 0x800FA110,
 * 0x800FD424, 0x80107FD8, 0x80278448 and 0x80292BE4) all call WorldSingleton::Instance first and
 * discard its result, then load the arguments in the same order, which suggests a shared inline
 * wrapper that is not recovered. The recovered callers among them (Bomb::Bomb::UpdateMotion at
 * 0x800EE8DC, Container::ContainerNormal::UpdateMotion at 0x800F7028,
 * Container::ContainerHard::UpdateMotion at 0x800FA110, Container::ContainerWeapon::UpdateMotion at
 * 0x800FD424, HealingUnit::HealingUnit::UpdateMotion at 0x80107FD8,
 * Container::ContainerSecret::UpdateMotion at 0x80278448 and Parachute::Parachute::UpdateMotion at
 * 0x80292BE4) write the getter call as its own statement. */
/* movement is not const: fn_801BFC68 passes it on to fn_801BFFD8, which zeroes it, adds to it and
 * assigns it on some paths (USA (GUPE8P) 0x801C0240, 0x801C02B0 and 0x801C02C0). */
extern "C" bool fn_801BFC28(Vehicle::TVehicleBase *vehicle, Fn8040Vector3 *position,
                            Fn8040Vector3 *movement, UnkBitFlags_80014E04 *flags, int mask,
                            float radius);
/* The function fn_801BFC28 calls, with its first two arguments. fn_801BFC68 passes them on to
 * fn_801BFDD0, which assigns its probe's hit point to hitPoint and the hit's vector at 0x20 to
 * hitNormal when the probe hits, skipping a null pointer (behaviour from its body); the vector
 * pointer types follow from those assignments. mask is combined with 0x1A93 into the flag mask of
 * both tests. */
extern "C" bool fn_801BFC68(Fn8040Vector3 *hitPoint, Fn8040Vector3 *hitNormal,
                            Vehicle::TVehicleBase *vehicle, Fn8040Vector3 *position,
                            Fn8040Vector3 *movement, UnkBitFlags_80014E04 *flags, int mask,
                            float radius);

#endif
