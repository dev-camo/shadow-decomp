#ifndef GAME_WEAPONLASERBASE_H
#define GAME_WEAPONLASERBASE_H

#include "Game/WeaponGunBase.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Weapon {

/* Weapon::WeaponLaserBase (class name from RTTI, with Weapon::WeaponGunBase as its direct base).
 * Constructor (USA 0x80221A9C) constructs WeaponGunBase and the 12-byte subobject at 0x3C via
 * fn_80051EB4; destructor (USA 0x802219C0) destroys field_0x3C via fn_80051DBC. */
class WeaponLaserBase : public WeaponGunBase {
  public:
    WeaponLaserBase(const boost::weak_ptr<CharInfo> &owner, int weaponType);
    virtual ~WeaponLaserBase();

    /* 0x3C */ u8 field_0x3C[0xC];
};
CHECK_SIZEOF(Weapon::WeaponLaserBase, 0x48);

} // namespace Weapon

#endif
