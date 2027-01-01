#ifndef GAME_WEAPON_WEAPONLASERBASE_H
#define GAME_WEAPON_WEAPONLASERBASE_H

#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Weapon/WeaponGunBase.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Weapon {

/* Weapon::WeaponLaserBase (class name from RTTI, with Weapon::WeaponGunBase as its direct base):
 * the base class of the laser weapons, whose bullets bounce. The constructor and destructor are
 * inline: their out-of-line copies (USA (GUPE8P) 0x80221A9C and 0x802219C0) and the class's vtable
 * and RTTI are in WeaponLaserRifle.cpp, their first user. */
class WeaponLaserBase : public WeaponGunBase {
  public:
    WeaponLaserBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind)
        : WeaponGunBase(owner, kind) {}
    virtual ~WeaponLaserBase() {}

    /* Sets the function that gives a bullet its new motion after a hit (name inferred; the
     * out-of-line copy is at 0x8023CDE8). */
    void SetReflectCallback(const LaserReflectCallback &callback) {
        m_reflectCallback = callback;
    }

    /* Every shot gets a copy of it (BulletParam::m_reflectCallback). */
    /* 0x3C */ LaserReflectCallbackHolder m_reflectCallback;
};
CHECK_SIZEOF_GC(Weapon::WeaponLaserBase, 0x48);

} // namespace Weapon

#endif
