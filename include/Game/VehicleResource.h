#ifndef GAME_VEHICLERESOURCE_H
#define GAME_VEHICLERESOURCE_H

#include "Game/CharaColliAttack.h"
#include "Game/GadgetTypeInfo.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace Vehicle {
class TVehicleBase;
} // namespace Vehicle

/* Helpers of the VehicleResource file that the vehicle kind table calls (placeholder names). */
extern "C" {
/* Returns 0 (the return type is inferred). fn_801B48B4 calls it. */
int fn_801C0AD4(void);
/* Empty. fn_801B486C calls it before clearing the flags of the vehicle kinds. */
void fn_801C0ADC(void);
}

/* The set-object types "VehicleDataStart" and "VehicleDataEnd" (names from their records). The
 * set-object type table at 0x8052B080 (USA (GUPE8P)) lists the first record at 0x8052B49C and the
 * second at 0x8052B4C4. */
extern GadgetTypeInfo lbl_8053BF10;
extern GadgetTypeInfo lbl_8053BF34;

/* The original names are unknown (placeholder names); the behaviour comes from the bodies. */
extern "C" {
/* The hooks of the two records. VehicleDataStart's first hook resets the resource request list
 * g_resourceRequests (ClearResourceRequests) and calls fn_801B48B4 of the vehicle kind table; its
 * second hook is empty. VehicleDataEnd's first hook allocates a ResourceOneFileReq for
 * "common/vehicleResource.one" with g_resourceRequests, constructed only when the allocation
 * succeeds, and passes it (null when the allocation fails) to ResourceManager::Register with
 * RESOURCE_VEHICLE; its second hook calls ResourceManager::Remove with RESOURCE_VEHICLE and then
 * fn_801B486C of the vehicle kind table. */
void fn_801C0658(void);
void fn_801C0654(void);
void fn_801C05F8(void);
void fn_801C05CC(void);

/* Does nothing unless the vehicle's character info (fn_801B67C4) still exists, probe holds a
 * collision object and that character can take weapons (CanPlayerPickUpWeapons). Then, for each hit
 * in the probe's hit list whose character info still exists and has ID_WEAPON (a weapon on the
 * ground), it passes that character info's m_weaponKind to fn_8005B81C (a lookup in the weapon
 * table) and, when that returns true, passes the character info's ReceiveCommand a new UseCommand
 * naming the vehicle (its GetSelf weak pointer) as the user. The command and the weak pointers for
 * it are constructed only when the allocation succeeds; otherwise a null command is passed. The
 * callers at 0x801AE8C4, 0x801B1CB8 and 0x802CBCB8 (USA (GUPE8P)) pass the collision object of
 * their attack (Vehicle::Attack::GetCollision) and their own object as the vehicle; the one at
 * 0x801BEA30 passes the probe of TVehicleBase's fn_801B6380 and its pointer at 0x264 as the
 * vehicle. */
void fn_801C067C(Vehicle::TVehicleBase *vehicle,
                 boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe);
/* Allocates an attack object, constructed only when the allocation succeeds, and returns it in a
 * shared pointer. When the allocation fails, the shared pointer is still constructed from the null
 * pointer (which allocates a shared count for it) and returned with a null pointee. When the
 * pointee is not null, first sets the object up with SetAttack: ATTACK_KIND_BODY and
 * ATTACK_KIND_VEHICLE with the strength 3, the damage 0 and the two callbacks; then it stores owner
 * as its owner. If the shared count cannot be allocated, it deletes the object and reports
 * std::bad_alloc through boost::throw_exception. The parameter spellings follow fn_8005A300, which
 * has the same shape. */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
fn_801C08F0(boost::weak_ptr<CharInfo> owner, AttackCallback hitBeforeCallback,
            AttackCallback hitAfterCallback);
}

#endif
