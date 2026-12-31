#ifndef GAME_WEAPON_WEAPONUTILITY_H
#define GAME_WEAPON_WEAPONUTILITY_H

#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Math/Matrix34.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"

namespace Sonicteam {
namespace Gindows {
namespace Utility {
namespace VariableEditor {
class VariableGroup;
} // namespace VariableEditor
} // namespace Utility
} // namespace Gindows
} // namespace Sonicteam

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

/* The weapons' group in the variable editor (VariableEditor.h). The released game has no
 * editor: GetVariableGroup returns null, and DeleteVariableGroup does nothing. In the E3 2005
 * prototype (G9SJ8P) the first one looks for the group "Weapon" and creates it when it is missing
 * (0x800844F4), the files of the weapons and bullets put their tuned values into it, and the second
 * one deletes it (0x80084574). The names are inferred. */
Sonicteam::Gindows::Utility::VariableEditor::VariableGroup *GetVariableGroup();
void DeleteVariableGroup();

} // namespace Weapon

#endif
