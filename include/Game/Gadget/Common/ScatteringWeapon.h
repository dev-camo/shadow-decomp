#ifndef GAME_GADGET_COMMON_SCATTERINGWEAPON_H
#define GAME_GADGET_COMMON_SCATTERINGWEAPON_H

#include "Game/Weapon/WeaponKind.h"
#include "Game/Math/Geometry.h"

/* Allocates a 0x80-byte ScatteringWeapon task under the Gadget root and, when the allocation
 * succeeds (null check at 0x80221BEC, USA (GUPE8P)), constructs it (0x8022212C): the task copies
 * velocity and keeps the Weapon::Item that Weapon::CreateItem(weaponKind, ammo) creates (-1 gives
 * the default ammunition, 0 drops an empty weapon that vanishes instead of turning into a pickup).
 * When that item is null (check at 0x802221E4) the constructor finishes the task and returns;
 * otherwise it places the item so that its grip is at position and rotation (GetTransformFromGrip,
 * 0x8022222C). Name and behaviour inferred from the two bodies; confirmed free function (cdecl) in
 * the North American Xbox release (0x1B20B0). The references are inferred: BkWormBase passes
 * GetMatrixTranslation's result and a temporary vector straight to the call (0x80192DB8), which a
 * pointer parameter would not take without named objects. */
void SpawnScatteringWeapon(const Vector3 &position, const Angle3 &rotation, const Vector3 &velocity,
                           Weapon::Kind::Id weaponKind, int ammo);
/* As SpawnScatteringWeapon, but first adjusts copies of position and velocity
 * (ScatteringWeapon.cpp, ClipToSurface): it tests the segment from origin to position plus 0.2
 * metres along the unit direction from origin to position against the land. Without a hit, both
 * copies stay unchanged. Otherwise the position copy moves to the first hit, offset 0.1 metres
 * along the hit's normal, and the velocity copy is reflected on that normal when their dot product
 * is negative. Name inferred; confirmed free function (cdecl) in the North American Xbox release
 * (0x1B22E0). */
void SpawnScatteringWeaponClipped(const Vector3 &origin, const Vector3 &position,
                                  const Angle3 &rotation, const Vector3 &velocity,
                                  Weapon::Kind::Id weaponKind, int ammo);

#endif
