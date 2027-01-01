#ifndef GAME_WEAPON_BULLET_BULLETHOMING_H
#define GAME_WEAPON_BULLET_BULLETHOMING_H

#include "Game/Weapon/Bullet/BulletBase.h"
#include "Game/Effect/EffectLauncherIndex.h"
#include "Game/System/BitSet.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Weapon/Bullet/BulletHit.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Effect {
namespace System {
class EffectElement;
} // namespace System
} // namespace Effect

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
class CharaColliAttack;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace Weapon {

class LockonTarget;

namespace Bullet {

class BulletModel;

/* The kinds of Weapon::Bullet::Homing: the index into the parameters of the class. An enumeration
 * in the original too: the value is a word in the GameCube releases (USA (GUPE8P) 0x80057D50) and a
 * single byte in the PS2 release (SLUS-21261, 0x3D5544), as the enumerations of the two compilers
 * are. The names are inferred. */
namespace HomingKind {
enum Id {
    AntiTankMissile = 0,
    /* The two RocketLaunchers and the ArkCannon. */
    RocketLauncher,
    /* The WormShooter and the WideWormShooter. */
    WormShooter,
    BigWormShooter,
    AirBolt,
    EggShadowAndroid,
    GunBigfoot,
    EggLastMech,

    Count
};
} // namespace HomingKind

/* Weapon::Bullet::Homing (class name from RTTI, with Weapon::Bullet::BulletBase as its only direct
 * base): homing missile/projectile used by lock-on weapons. Steers its velocity toward m_target
 * each update while m_target is valid, sweeps collision along the step (against the target's
 * CharInfo with TestTargetHit when FLAG_TARGET_ONLY is set, otherwise with TestHit), and detonates
 * on hit or with FLAG_LIMITED_RANGE once m_distance reaches m_range. Member names and non-virtual
 * method names are inferred from the bodies. */
class Homing : public BulletBase {
  public:
    /* The bits of m_flags (names inferred). */
    enum Flag {
        /* The bullet ends at m_range. Also set when there is no target to follow any more. */
        FLAG_LIMITED_RANGE = 1,
        /* While the bullet has a target, it hits only that, not what is in between
         * (TestTargetHit). */
        FLAG_TARGET_ONLY = 2
    };

    Homing(const BulletParam &params, HomingKind::Id kind, float range);
    virtual ~Homing();
    virtual void Update(float dt);

    /* Steers velocity toward m_target (when valid), advances position by velocity * dt, and
     * updates rotation from velocity (name inferred). */
    Weapon::Bullet::BulletPosition AdvanceMotion(const Weapon::Bullet::BulletPosition &motion,
                                                 float dt);
    /* Plays COMMON_EFFECT_HIT_MISSILE and, when the kind's sound id is non-negative, the hit sound
     * (name inferred). */
    void OnHit(const BulletHit &hit);
    /* Plays the trail effect effectId of launcher (name inferred). */
    void StartEffect(EffectLauncherIndex launcher, int effectId);
    /* Clears ELEMENT_ACTIVE on m_effect and resets it when live (name inferred). */
    void StopEffect();
    /* Updates m_effect's position and rotation while live (name inferred). */
    void UpdateEffect();
    /* The callbacks of m_attack (names inferred). OnHitBefore writes the normalised velocity to
     * param.m_direction and the speed to param.m_speed; OnHitAfter records the hit target, copies
     * param.m_result to m_attackResult of the payload, and sets its m_isHit for
     * ATTACK_RESULT_DAMAGED, ATTACK_RESULT_DESTROYED and ATTACK_RESULT_BLOCKED. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x3C */ boost::shared_ptr<LockonTarget> m_target;
    /* 0x44 */ float m_range;
    /* How fast the bullet turns towards its target, in radians per second, and how fast that
     * grows. */
    /* 0x48 */ float m_rotateSpeed;
    /* 0x4C */ float m_rotateSpeedInc;
    /* 0x50 */ HomingKind::Id m_kind;
    /* 0x54 */ BulletModel *m_model;
    /* 0x58 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x60 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x68 */ BitSet32 m_flags;
};
CHECK_SIZEOF_GC(Weapon::Bullet::Homing, 0x6C);
CHECK_SIZEOF_PS2(Weapon::Bullet::Homing, 0x90);

} // namespace Bullet
} // namespace Weapon

#endif
