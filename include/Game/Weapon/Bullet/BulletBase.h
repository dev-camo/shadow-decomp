#ifndef GAME_WEAPON_BULLET_BULLETBASE_H
#define GAME_WEAPON_BULLET_BULLETBASE_H

#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace Weapon {
namespace Bullet {

/* The 0x24-byte record at 0x4 of every Weapon::Bullet::BulletBase (class name from the RTTI string
 * of a bound function in PlayerShadowWeaponGun.cpp). Its default constructor (0x80052390) sets
 * only rotation (to 0), the constructor at 0x80053878 copies its three arguments, the copy
 * constructor is at 0x80052914 and the assignment at 0x8005246C. Member names are inferred:
 * InitMotion sets velocity to a direction scaled by a speed and rotation to a pitch and yaw with a
 * zero roll, and Weapon::Bullet::ChaosSpear::ChaosSpear moves position by velocity * dt. The type
 * of rotation is inferred: the copy constructor copies position and velocity through Vector3's
 * out-of-line copy constructor and rotation member by member, as Angle3 is copied. */
class BulletPosition {
  public:
    /* An inline function: the PS2 release (SLUS-21261) expands it in the call operator of the laser
     * bullet's callback (0x4E8470). */
    BulletPosition() {}
    /* Inline in the original too: the copy stands behind Cannon::AdvanceMotion, the first function
     * that calls it, and the North American Xbox release expands it in other files, in
     * Ring::AdvanceMotion (0x27AEA0) and InitMotion (0x27BD60). */
    BulletPosition(const Vector3 &pos, const Vector3 &vel, const Angle3 &rot)
        : position(pos), velocity(vel), rotation(rot) {}
    /* Copy constructor (USA (GUPE8P) 0x80052914) and operator= (0x8005246C) are implicit. */

    /* 0x00 */ Vector3 position;
    /* 0x0C */ Vector3 velocity;
    /* 0x18 */ Angle3 rotation;
};
CHECK_SIZEOF_GC(Weapon::Bullet::BulletPosition, 0x24);

/* Weapon::Bullet::BulletBase (class name from RTTI): the base of the bullets. Its constructor
 * (0x8005230C) and destructor (0x80052240) are out of line; the constructor copies the parameters'
 * side and owner, sets m_cullingGroup to the group of a player's attacks for Side::Player and to
 * that of an enemy's otherwise, sets m_distance to 0 and enters the bullet in the manager
 * (BulletManager::Add); the destructor takes it out (BulletManager::Remove). Slot 1 of its vtable
 * (0x8051D840) is null (a pure virtual function). Member names are inferred, and so is the
 * reference parameter of the constructor. */
class BulletBase {
  public:
    BulletBase(const BulletParam &params);
    /* Copies motion, m_side, m_cullingGroup and m_owner from other, resets m_distance to 0 and
     * enters itself in the manager (USA (GUPE8P) 0x800523A4). */
    BulletBase(const BulletBase &other);
    virtual ~BulletBase();
    /* Weapon::Bullet::ChaosSpear::ChaosSpear moves its motion by dt (name inferred). */
    virtual void Update(float dt) = 0;

    /* 0x04 */ Weapon::Bullet::BulletPosition m_motion;
    /* 0x28 */ Side::Id m_side;
    /* 0x2C */ boost::weak_ptr<CharInfo> m_owner;
    /* What the bullet's tests pass as their culling group. */
    /* 0x34 */ int m_cullingGroup;
    /* Weapon::Bullet::ChaosSpear::ChaosSpear adds the length of each step to it. */
    /* 0x38 */ float m_distance;
};
CHECK_SIZEOF_GC(Weapon::Bullet::BulletBase, 0x3C);

} // namespace Bullet
} // namespace Weapon

#endif
