#ifndef GAME_WEAPONUTILITY_H
#define GAME_WEAPONUTILITY_H

#include "Game/Bullet.h"
#include "Game/Matrix34.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"

namespace Weapon {

class LockonTarget;
class WeaponBase;

/* These build the parameters of a bullet that weapon shoots from the position of matrix. The side
 * is Side::Player when the weapon's owner still exists and is a player (by its category), otherwise
 * Side::Enemy. weapon and matrix must not be null, which nothing tests. The name, the by-value
 * returns and the pointer, const and reference spellings are inferred. */

/* The bullet flies along the z axis of matrix. The shooter's velocity is that of the weapon's
 * owner, or 0 when that is gone. */
Bullet::BulletParam MakeBulletParam(const WeaponBase *weapon, const Matrix34 *matrix);
/* The bullet flies along the z axis of matrix. */
Bullet::BulletParam MakeBulletParam(const WeaponBase *weapon, const Matrix34 *matrix,
                                    const Vector3 &shooterVelocity);
/* The bullet flies towards the position target. */
Bullet::BulletParam MakeBulletParam(const WeaponBase *weapon, const Matrix34 *matrix,
                                    const Vector3 &shooterVelocity, const Vector3 &target);
/* For a weapon that locks on: the bullet starts along the z axis of matrix and gets target to
 * follow. The shooter's velocity is that of the weapon's owner when it is a player, otherwise 0. */
Bullet::BulletParam MakeBulletParam(const WeaponBase *weapon, const Matrix34 *matrix,
                                    const boost::shared_ptr<LockonTarget> &target);

} // namespace Weapon

extern "C" {
/* Returns 0. Weapon::InitializeTable calls it. */
int fn_800690D8(void);
/* Empty. Weapon::FinalizeTable calls it. */
void fn_800690E0(void);
}

#endif
