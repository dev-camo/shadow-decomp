#ifndef GAME_VEHICLE_VEHICLERESOURCE_H
#define GAME_VEHICLE_VEHICLERESOURCE_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetTypeInfo.h"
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

extern "C" {
/* Returns 0 (the return type is inferred). Vehicle::InitializeTable calls it. */
int fn_801C0AD4(void);
/* Empty. Vehicle::FinalizeTable calls it before clearing the flags of the vehicle kinds. */
void fn_801C0ADC(void);
}

/* These entries bracket the vehicle types in g_gadgetTypeInfos (indices 0x107 and
 * 0x111). Their names follow the strings in the two descriptors. */
extern GadgetTypeInfo g_vehicleDataStartGadgetTypeInfo;
extern GadgetTypeInfo g_vehicleDataEndGadgetTypeInfo;

/* The driver of the vehicle picks up every weapon on the ground that colli touches, if the weapon
 * is of a kind that a driver can take (Weapon::CanPickUpInVehicle) and the driver can take weapons
 * at all (CanPlayerPickUpWeapons): each of these weapons receives a UseCommand that names the
 * vehicle as its user. Without a driver, or when colli is empty, nothing happens. When the
 * allocation of a command fails, the weapon receives a null pointer. (Name inferred.) */
void PickUpWeapons(Vehicle::TVehicleBase *vehicle,
                   boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> colli);
/* Creates the attack of a vehicle's body, with the kinds ATTACK_KIND_BODY and ATTACK_KIND_VEHICLE
 * and the strength ATTACK_LEVEL_3. Its damage is 0; the vehicles set it in hitBeforeCallback. owner
 * becomes its owner. The result holds a null pointer when the allocation fails. (Name inferred; the
 * parameters follow Weapon::Bullet::CreateAttack.) */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
CreateVehicleAttack(boost::weak_ptr<CharInfo> owner, AttackCallback hitBeforeCallback,
                    AttackCallback hitAfterCallback);

#endif
