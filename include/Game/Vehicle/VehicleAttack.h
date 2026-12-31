#ifndef GAME_VEHICLE_VEHICLEATTACK_H
#define GAME_VEHICLE_VEHICLEATTACK_H

#include "Game/Common/AttackCallback.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
}
} // namespace System
} // namespace SonicteamUSA

namespace Vehicle {

class AttackImpl;

/* The attack of a vehicle (class name inferred: Player::Attack is the class in front of
 * Player::AttackImpl, and this one is in front of Vehicle::AttackImpl). It creates the attack
 * object of the vehicle's collision object and calls the vehicle's callbacks when that attack
 * object reports a hit. An AttackImpl (defined in VehicleAttack.cpp) does the work.
 *
 * The constructor (USA (GUPE8P) 0x801B4EBC) allocates the AttackImpl without checking the
 * allocation, which must succeed: every member dereferences it unchecked. It leaves the vehicle
 * uninitialized: SetVehicle must set it (to a live character info or null) before
 * SetDamageCallback is called. The attack object is held only weakly. The callbacks installed in it
 * hold a raw pointer to the AttackImpl and are never removed, so the attack object must not call
 * them after this object is destroyed. The method names are inferred. */
class Attack {
  public:
    Attack();
    ~Attack();

    /* Switch the collision object off (CharaColliBase::Disable with -1) and on (Enable), when there
     * is one. */
    void DisableCollision();
    void EnableCollision();
    void ClearDamageCallback();
    /* Stores callback as the damage callback, whether or not the attack object still exists. Only
     * when it does, AttackImpl::OnDamage is installed in it, with the defense 0; that function
     * ignores some attacks (see SetVehicle) and calls callback for the others. */
    void SetDamageCallback(const AttackCallback &callback);
    /* Stores the callbacks before and after a hit, whether or not the attack object still exists.
     * Only when it does, it gets an attack with the vehicle's body (ATTACK_KIND_BODY, strength 3,
     * damage 0) whose callbacks call the stored ones. */
    void SetHitCallbacks(const AttackCallback &hitBeforeCallback,
                         const AttackCallback &hitAfterCallback);
    /* Releases the collision object when there is one. The weak reference to the attack object and
     * the callbacks installed in it stay. */
    void ReleaseCollision();
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> GetCollision();
    /* Stores collision and keeps a weak reference to the attack object that
     * CharaColliManager::CreateAttack returns for it. */
    void SetCollision(
        const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> &collision);
    /* Stores vehicle for AttackImpl::OnDamage, which ignores the attacks of its own user and of
     * NPCs. Every caller passes its vehicle. It must stay live, or be null, while the attack object
     * can call OnDamage. */
    void SetVehicle(CharInfo *vehicle);
    AttackImpl *GetImpl() const;

    /* 0x0 */ boost::scoped_ptr<AttackImpl> m_impl;
};
CHECK_SIZEOF(Vehicle::Attack, 0x4);

} // namespace Vehicle

#endif
