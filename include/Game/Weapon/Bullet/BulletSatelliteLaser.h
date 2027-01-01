#ifndef GAME_WEAPON_BULLET_BULLETSATELLITELASER_H
#define GAME_WEAPON_BULLET_BULLETSATELLITELASER_H

#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectElement.h"
#include "Game/System/Task.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace BulletSatelliteLaser {

/* BulletSatelliteLaser::SatelliteLaser (class name from RTTI, with Task as its only base): the shot
 * of the weapon kinds SatelliteLaser01 and SatelliteLaser02. At the position of the parameters'
 * lock-on target it starts COMMON_EFFECT_SPCL_BL_LASER and plays SE_SY39_HUGELASER1; once its
 * timer, which starts at 1, has been counted down by the updates' time steps, it creates a
 * CommonBomb there for the owner, plays SE_SY40_HUGELASER2, makes the pads vibrate and finishes.
 * Without an owner or a target it finishes at once (behaviour inferred). Method and member names
 * are inferred. */
class SatelliteLaser : public Task {
  public:
    /* Weapon variant values stored in m_kind (names from SatelliteLaser01 and SatelliteLaser02;
     * m_kind stays int because the PS2 release SLUS-21261 accesses it as a four-byte word at
     * 0x54E61C and 0x54E3A8). */
    enum Kind { KIND_01 = 0, KIND_02 = 1 };

    SatelliteLaser(const Weapon::Bullet::BulletParam &params, int kind);
    virtual ~SatelliteLaser();
    /* Counts m_timer down by dt; when it reaches 0 or less, calls Explode and finishes the task. */
    virtual void Update(float dt);

    /* Creates the CommonBomb at m_position for the owner (CreateCommonBomb): COMMON_BOMB_SMALL with
     * the damage 10 for KIND_01, and COMMON_BOMB_NORMAL with 18 for any other kind. It hits gadgets
     * and, for Side::Player, enemies or, for Side::Enemy, players and vehicles. Then plays
     * SE_SY40_HUGELASER2 and makes the pads vibrate. */
    void Explode();

    /* 0x28 */ boost::weak_ptr<CharInfo> m_owner;
    /* 0x30 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x38 */ Weapon::Bullet::Side::Id m_side;
    /* 0x3C */ Vector3 m_position; /* the target's position at construction */
    /* 0x48 */ int m_kind;         /* Kind value (KIND_01 or KIND_02), from the create function */
    /* 0x4C */ float m_timer;      /* time left until the explosion; starts at 1 */
};
CHECK_SIZEOF_GC(SatelliteLaser, 0x50);
CHECK_SIZEOF_PS2(SatelliteLaser, 0x60);

} // namespace BulletSatelliteLaser

#endif
