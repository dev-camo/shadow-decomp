#ifndef GAME_WEAPON_BULLET_BULLETCHAOSSPEAR_H
#define GAME_WEAPON_BULLET_BULLETCHAOSSPEAR_H

#include "Game/Weapon/Bullet/BulletBase.h"
#include "Game/Effect/EffectLauncherPJS.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
class CharaColliAttack;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace Weapon {
namespace Bullet {
namespace ChaosSpear {

/* Weapon::Bullet::ChaosSpear::ChaosSpear (class name from RTTI, with Weapon::Bullet::BulletBase as
 * its only direct base): the spear that Weapon::ChaosSpear::ChaosSpear fires. It flies along its
 * motion with an attack object and an effect, and destroys itself in Update when it hits something
 * or once m_distance has reached the distance GetRange returns. Member names and the names of the
 * non-virtual methods are inferred from the code. */
class ChaosSpear : public BulletBase {
  public:
    /* Clamps charge: from 0.9995 on, it becomes 1 and the charge counts as full. */
    ChaosSpear(const BulletParam &params, float charge,
               const boost::shared_ptr<Effect::PJS::Launcher> &launcher);
    virtual ~ChaosSpear();
    /* Moves the motion's position by velocity * dt, adds the step's length to m_distance and tests
     * the attack along the step with TestHit. At a hit it plays the hit effect and moves the
     * position to that of the hit instead. It then calls UpdateEffectMatrix and deletes the spear
     * after a hit or when m_distance >= 400 units. */
    virtual void Update(float dt);

    /* The two callbacks that CreateAttack gives the attack object (names inferred). OnHitBefore
     * stores the normalised velocity in the parameter's m_direction and the speed (500 units a
     * second) in m_speed. OnHitAfter passes a copy of the parameter's m_defender to AddHit of the
     * attack object (m_attack is not tested for null), copies m_result to m_attackResult of the
     * payload and, when it is ATTACK_RESULT_DAMAGED, ATTACK_RESULT_DESTROYED or
     * ATTACK_RESULT_BLOCKED, sets its m_isHit. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Only when the weak reference m_effect locks to a non-null effect (tested at USA (GUPE8P)
     * 0x802F1D24-0x802F1D2C; otherwise it writes nothing): builds a matrix at the motion's
     * position, applies Matrix34::RotateX with the first and Matrix34::RotateY with the second
     * angle that ZAxisToAngles gives for the negated velocity, scales it by m_effectScale and
     * passes it to SetBaseMatrix (name inferred). */
    void UpdateEffectMatrix();
    /* When the effect has not expired, requests its stop and releases it (name inferred). */
    void StopEffect();
    /* Sets m_effectScale (1 for a full charge, otherwise 1 + m_charge), requests
     * SUPER_SHADOW_EFFECT_CHAOS_SPEAR_MAX for a full charge, otherwise
     * SUPER_SHADOW_EFFECT_CHAOS_SPEAR, stores the returned weak reference (which can be empty) in
     * m_effect and calls UpdateEffectMatrix, which updates the matrix only while that reference
     * locks (name inferred). */
    void StartEffect();
    /* Requests an effect at the hit's position along its normal (SUPER_SHADOW_EFFECT_CSHIT_MAX for
     * a full charge, otherwise SUPER_SHADOW_EFFECT_CSHIT) and does not keep it (name inferred). */
    void PlayHitEffect(const BulletHit &hit);

    /* 0x3C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x44 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x4C */ float m_effectScale;
    /* 0x50 */ boost::shared_ptr<Effect::PJS::Launcher> m_launcher;
    /* The constructor's charge, set to 1 from 0.9995 on. */
    /* 0x58 */ float m_charge;
    /* The attack's damage: 14 * m_charge + 6. */
    /* 0x5C */ float m_damage;
    /* 0x60 */ bool m_fullCharge;
};
CHECK_SIZEOF_GC(Weapon::Bullet::ChaosSpear::ChaosSpear, 0x64);
CHECK_SIZEOF_PS2(Weapon::Bullet::ChaosSpear::ChaosSpear, 0x90);

/* Functions of the same file that Weapon::ChaosSpear::ChaosSpear calls (names, parameter names
 * and const reference spellings inferred). */
/* Allocates 0x64 bytes and, when that succeeds, constructs a Weapon::Bullet::ChaosSpear::ChaosSpear
 * there with params, charge and launcher. The void return is inferred: the body leaves the
 * allocation or constructor result in r3, and the only caller discards it. */
void Create(const BulletParam &params, float charge,
            const boost::shared_ptr<Effect::PJS::Launcher> &launcher);
/* Returns the distance after which the spear destroys itself (40 metres). */
float GetRange();

} // namespace ChaosSpear
} // namespace Bullet
} // namespace Weapon

#endif
