#ifndef GAME_BULLETBASE_H
#define GAME_BULLETBASE_H

#include "Game/UnkParams_80051D10.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace Weapon {
namespace Bullet {

/* The 0x24-byte record at 0x4 of every Weapon::Bullet::BulletBase (class name from the RTTI string
 * of a bound function in Game/PlayerShadowWeaponGun.cpp). Its default constructor (0x80052390)
 * sets only rotation (to 0), the constructor at 0x80053878 copies its three arguments, the copy
 * constructor is at 0x80052914 and the assignment at 0x8005246C. Member names are inferred: fn_8005A228 sets velocity to a
 * direction scaled by a speed and rotation to a pitch and yaw with a zero roll, and
 * Weapon::Bullet::ChaosSpear::ChaosSpear moves position by velocity * dt. The type of rotation is
 * inferred: the copy constructor copies position and velocity through Vector3's out-of-line
 * copy constructor and rotation member by member, as UnkRotation3 is copied. */
class BulletPosition {
  public:
    /* An inline function: the PS2 release (SLUS-21261) expands it in the call operator of the laser
     * bullet's callback (0x4E8470). */
    BulletPosition() {}
    BulletPosition(const Vector3 &pos, const Vector3 &vel, const UnkRotation3 &rot);
    /* Copy constructor (USA (GUPE8P) 0x80052914) and operator= (0x8005246C) are implicit. */

    /* 0x00 */ Vector3 position;
    /* 0x0C */ Vector3 velocity;
    /* 0x18 */ UnkRotation3 rotation;
};
CHECK_SIZEOF(Weapon::Bullet::BulletPosition, 0x24);

} // namespace Bullet
} // namespace Weapon

extern "C" {
/* Builds a motion from the bullet parameters: position is field_0x10 of params; velocity is
 * field_0x1C normalised and scaled by speed plus the dot product of field_0x28 with that unit
 * vector when the product is above 0; rotation is the pitch and yaw that ForwardToAngles gives for
 * the negated field_0x1C, with a zero roll (behaviour from its body; the name of the function is
 * unknown, the reference and the by-value result are inferred). */
Weapon::Bullet::BulletPosition fn_8005A228(const UnkParams_80051D10 &params, float speed);
}

namespace Weapon {
namespace Bullet {

/* Weapon::Bullet::BulletBase (class name from RTTI): the base of the bullets. Its constructor
 * (0x8005230C) and destructor (0x80052240) are out of line; the constructor copies field_0x34 of
 * the parameters to field_0x28 and the parameters' owner to m_owner, sets m_cullingGroup to the
 * group of a player's attacks when field_0x28 is 0 and to that of an enemy's otherwise, sets
 * m_distance to 0 and passes the bullet to fn_80058B80 with the object that
 * UnkManagerSingleton_800522A8::Instance() returns; the destructor passes it to fn_80058B5C with
 * the same object. Slot 1 of its vtable (0x8051D840) is null (a pure virtual function). Member
 * names are inferred where they are not placeholders; the reference parameter of the constructor is
 * inferred. */
class BulletBase {
  public:
    BulletBase(const UnkParams_80051D10 &params);
    /* Copies motion, field_0x28, m_cullingGroup and m_owner from other, resets m_distance to 0 and
     * registers with the bullet list (USA (GUPE8P) 0x800523A4). */
    BulletBase(const BulletBase &other);
    virtual ~BulletBase();
    /* Weapon::Bullet::ChaosSpear::ChaosSpear moves its motion by dt (name inferred). */
    virtual void Update(float dt) = 0;

    /* 0x04 */ Weapon::Bullet::BulletPosition m_motion;
    /* 0x28 */ int field_0x28;
    /* 0x2C */ boost::weak_ptr<CharInfo> m_owner;
    /* What the bullet's tests pass as their culling group. */
    /* 0x34 */ int m_cullingGroup;
    /* Weapon::Bullet::ChaosSpear::ChaosSpear adds the length of each step to it. */
    /* 0x38 */ float m_distance;
};
CHECK_SIZEOF(Weapon::Bullet::BulletBase, 0x3C);

} // namespace Bullet
} // namespace Weapon

#endif
