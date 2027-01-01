#ifndef GAME_PLAYER_LASERREFLECTEVENTARGS_H
#define GAME_PLAYER_LASERREFLECTEVENTARGS_H

#include "Game/Weapon/Bullet/BulletBase.h"
#include "Game/Weapon/Bullet/BulletHit.h"
#include "layout_check.h"

namespace Weapon {
namespace Bullet {

/* What a laser bullet passes to the m_reflectCallback of its BulletParam after a hit (class name
 * from the RTTI string of a bound function in PlayerShadowWeaponGun.cpp; built at USA (GUPE8P)
 * 0x80220D24 in BulletLaser.cpp): the hit, the bullet's motion before the step, and that motion
 * moved to the hit's position. */
struct LaserReflectEventArgs {
    LaserReflectEventArgs(const BulletHit &hit, const Weapon::Bullet::BulletPosition &motion,
                          const Weapon::Bullet::BulletPosition &next)
        : hit(hit), motion(motion), next(next) {}

    /* 0x00 */ BulletHit hit;
    /* 0x3C */ Weapon::Bullet::BulletPosition motion;
    /* 0x60 */ Weapon::Bullet::BulletPosition next;
};
CHECK_SIZEOF_GC(Weapon::Bullet::LaserReflectEventArgs, 0x84);

} // namespace Bullet
} // namespace Weapon

#endif
