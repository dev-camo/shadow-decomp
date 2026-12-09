#ifndef GAME_WEAPONLASERBASE_H
#define GAME_WEAPONLASERBASE_H

#include "Game/UnkParams_80051D10.h"
#include "Game/WeaponGunBase.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Weapon {

/* Weapon::WeaponLaserBase (class name from RTTI, with Weapon::WeaponGunBase as its direct base).
 * The laser weapons copy field_0x3C into the parameters of each shot. Constructor (USA (GUPE8P)
 * 0x80221A9C), destructor (0x802219C0). */
class WeaponLaserBase : public WeaponGunBase {
  public:
    WeaponLaserBase(const boost::weak_ptr<CharInfo> &owner, int weaponType);
    virtual ~WeaponLaserBase();

    /* 0x3C */ UnkMotionCallback_80051EB4 field_0x3C;
};
CHECK_SIZEOF(Weapon::WeaponLaserBase, 0x48);

} // namespace Weapon

#endif
