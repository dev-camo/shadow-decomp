#ifndef GAME_LASERREFLECTEVENTARGS_H
#define GAME_LASERREFLECTEVENTARGS_H

#include "Game/BulletBase.h"
#include "Game/UnkResult_80051B58.h"
#include "layout_check.h"

namespace Weapon {
namespace Bullet {

/* The 0x84-byte record that a laser hit passes to the parameters' motion callback (class name from
 * the RTTI string of a bound function in Game/PlayerShadowWeaponGun.cpp; built at USA (GUPE8P)
 * 0x80220D24 in BulletLaser.cpp): the hit result, the shot's motion before the step, and that
 * motion moved to the hit's position. Its constructor
 * (0x80220F14) copies the three, and its destructor (0x80220EC8) destroys the hit result. */
struct LaserReflectEventArgs {
    LaserReflectEventArgs(const UnkResult_80051B58 &hit,
                          const Weapon::Bullet::BulletPosition &motion,
                          const Weapon::Bullet::BulletPosition &next)
        : hit(hit), motion(motion), next(next) {}

    /* 0x00 */ UnkResult_80051B58 hit;
    /* 0x3C */ Weapon::Bullet::BulletPosition motion;
    /* 0x60 */ Weapon::Bullet::BulletPosition next;
};
CHECK_SIZEOF(Weapon::Bullet::LaserReflectEventArgs, 0x84);

} // namespace Bullet
} // namespace Weapon

#endif
