#ifndef GAME_PLAYER_PLAYERWEAPONBASE_H
#define GAME_PLAYER_PLAYERWEAPONBASE_H

#include "Game/Player/PlayerBase.h"
#include "Game/System/Task.h"
#include "Game/Weapon/WeaponKind.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Weapon {
class WeaponBase;
}

namespace Player {

/* Player::WeaponBase (class name from RTTI, with Task as its only base; not Weapon::WeaponBase of
 * WeaponBase.h): the part of the player that holds a weapon. It exists without a weapon too.
 * The constructor stores it in its owner's m_weapon, and the destructor clears that.
 * Player::Shadow::ShadowWeapon is its only derived class.
 *
 * The names of the functions are inferred. StartUse, CancelUse, EndUse, AddWeapon and CastWeapon
 * follow the names of the commands that call them ("StartUseWeapon" and so on in the table of the
 * commands, PlayerCommand.cpp). */
class WeaponBase : public Task {
  public:
    WeaponBase(Task *parent, const boost::shared_ptr<PlayerBase> &owner);
    virtual ~WeaponBase();
    virtual void Update(float dt) = 0;
    /* Give the player a weapon of a kind, with its pickup sound, or a weapon that exists already.
     * The ammunition is the kind's default amount when ammo is negative. A weapon of the same kind
     * only adds its ammunition; any other weapon that the player holds disappears. They have one
     * name because the North American Xbox release has them the other way round in the tables of
     * this class and of ShadowWeapon (0xA05A0, then 0xA0520): Microsoft's compiler reverses the
     * order of overloaded virtual functions. */
    virtual void AddWeapon(Weapon::Kind::Id kind, int ammo) = 0;
    virtual void AddWeapon(const boost::shared_ptr<Weapon::WeaponBase> &weapon, int ammo) {}
    /* Returns the weapon that the player holds, or null. */
    virtual boost::shared_ptr<Weapon::WeaponBase> GetWeapon() {
        return boost::shared_ptr<Weapon::WeaponBase>();
    }
    /* Return the kind, the type and the range of the weapon, or 0 without one. */
    virtual Weapon::Kind::Id GetKind() = 0;
    virtual int GetType() = 0;
    virtual float GetRange() = 0;
    /* Pull the trigger, break off the use of the weapon, and release the trigger. The first one
     * sets the status bit UseWeapon, the others clear it. */
    virtual void StartUse() = 0;
    virtual void CancelUse() = 0;
    virtual void EndUse() = 0;
    /* Drops the weapon, unless the status bit WeaponLocked is set. */
    virtual void CastWeapon() = 0;
    /* Takes the weapon away without dropping it. */
    virtual void RemoveWeapon() = 0;
    virtual void Hide() = 0;
    virtual void Show() = 0;
    /* Whether the player can take a weapon of the same kind for its ammunition
     * (PlayerControlUserInput.cpp); always true. */
    virtual bool CanAddAmmo() = 0;
    /* Whether an attack with the weapon runs. */
    virtual bool IsAttacking() = 0;
    /* Whether the last Update fired a shot, or a stick hit something in it. */
    virtual bool HasFired() = 0;
    virtual bool HasMeleeHit() = 0;

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_owner;
};
CHECK_SIZEOF(WeaponBase, 0x30);

} // namespace Player

#endif
