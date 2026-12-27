#ifndef GAME_BULLETHOMING_H
#define GAME_BULLETHOMING_H

#include "Game/BulletBase.h"
#include "Game/EffectLauncherIndex.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkResult_80051B58.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class UnkBulletModel_8005930C;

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

/* Weapon::Bullet::Homing (class name from RTTI, with Weapon::Bullet::BulletBase as its only direct
 * base): homing missile/projectile used by lock-on weapons. Steers its velocity toward m_target
 * each update while m_target is valid, sweeps collision along the step (against the target's
 * CharInfo via fn_800582AC when flag 2 is set, or fn_8005AFE4 otherwise), and detonates on hit or
 * when flag 1 is set and m_distance reaches m_range. Member names and non-virtual method names are
 * inferred from the bodies. */
class Homing : public BulletBase {
  public:
    Homing(const UnkParams_80051D10 &params, int kind, float range);
    virtual ~Homing();
    virtual void Update(float dt);

    /* Steers velocity toward m_target (when valid), advances position by velocity * dt, and
     * updates rotation from velocity (name inferred). */
    Weapon::Bullet::BulletPosition AdvanceMotion(const Weapon::Bullet::BulletPosition &motion,
                                                 float dt);
    /* Plays the hit effect (0xED) and, when the kind's sound id is non-negative, the hit sound
     * (name inferred). */
    void OnHit(const UnkResult_80051B58 &hit);
    /* Launches the homing trail effect via fn_8005E374 (name inferred). */
    void StartEffect(EffectLauncherIndex launcher, int effectId);
    /* Clears ELEMENT_ACTIVE on m_effect and resets it when live (name inferred). */
    void StopEffect();
    /* Updates m_effect's position and rotation while live (name inferred). */
    void UpdateEffect();
    /* Attack callbacks installed on m_attack (names inferred, numbered by slot). Callback 0 writes
     * normalised velocity to param.m_direction and speed to param.m_speed; callback 1 records the
     * hit target, copies param.m_result to result->field_0x38, and sets result->field_0x34 for
     * ATTACK_RESULT_DAMAGED, ATTACK_RESULT_DESTROYED and ATTACK_RESULT_BLOCKED. */
    void OnAttackCallback0(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnAttackCallback1(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x3C */ boost::shared_ptr<LockonTarget> m_target;
    /* 0x44 */ float m_range;
    /* 0x48 */ float m_turnRate;
    /* 0x4C */ float m_turnAccel;
    /* 0x50 */ int m_kind;
    /* 0x54 */ UnkBulletModel_8005930C *m_model;
    /* 0x58 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x60 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x68 */ UnkBitFlagWord<u32> m_flags;
};
CHECK_SIZEOF(Weapon::Bullet::Homing, 0x6C);

} // namespace Bullet
} // namespace Weapon

#endif
