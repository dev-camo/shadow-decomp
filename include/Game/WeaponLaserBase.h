#ifndef GAME_WEAPONLASERBASE_H
#define GAME_WEAPONLASERBASE_H

#include "Game/UnkParams_80051D10.h"
#include "Game/WeaponGunBase.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Weapon {

/* Weapon::WeaponLaserBase (class name from RTTI, with Weapon::WeaponGunBase as its direct base).
 * The laser weapons copy field_0x3C into the parameters of each shot. The constructor and
 * destructor are inline: their out-of-line copies (USA (GUPE8P) 0x80221A9C and 0x802219C0) and
 * the class's vtable and RTTI are in Game/WeaponLaserRifle.cpp, their first user; its vtable has
 * null entries for Shoot and ShootAt. */
class WeaponLaserBase : public WeaponGunBase {
  public:
    WeaponLaserBase(const boost::weak_ptr<CharInfo> &owner, int weaponType)
        : WeaponGunBase(owner, weaponType) {}
    virtual ~WeaponLaserBase() {}

    /* Sets the motion callback of the shots (name inferred; the out-of-line copy at USA (GUPE8P)
     * 0x8023CDE8 forwards to field_0x3C's assignment from a function). */
    void
    SetMotionCallback(const boost::function1<Weapon::Bullet::BulletPosition,
                                             Weapon::Bullet::LaserReflectEventArgs &> &callback) {
        field_0x3C = callback;
    }

    /* 0x3C */ UnkMotionCallback_80051EB4 field_0x3C;
};
CHECK_SIZEOF(Weapon::WeaponLaserBase, 0x48);

} // namespace Weapon

#endif
