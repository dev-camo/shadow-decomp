#ifndef GAME_BULLETCANNON_H
#define GAME_BULLETCANNON_H

#include "Game/BulletBase.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkResult_80051B58.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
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
namespace Bullet {

/* Weapon::Bullet::Cannon (class name from RTTI, with Weapon::Bullet::BulletBase as its only direct
 * base): self-owning ballistic projectile affected by gravity (must be heap-allocated with new).
 * Each update advances its parabolic motion, tests m_attack along the step via fn_8005AFE4, and
 * detonates on impact (spawning a HealingBlast via fn_80107060 for kinds 7 and 8, or a CannonBomb
 * for other kinds) or deletes itself once m_distance reaches s_maxDistance. kind must be in 0..8
 * (indexes s_cannonParams without a bounds check). Member names and non-virtual method names are
 * inferred from the bodies. */
class Cannon : public BulletBase {
  public:
    /* Initializes motion, range and attack callbacks for kind (0..8) and runs an immediate
     * fn_8005B1F8 hit test. If that test reports a hit, calls OnHit() and deletes this before
     * returning, so the pointer returned by new can be dangling; the factory helpers discard it. */
    Cannon(const UnkParams_80051D10 &params, int kind, float speed);
    virtual ~Cannon();
    /* Advances parabolic motion by dt, sweeps m_attack via fn_8005AFE4, and deletes this after
     * OnHit() or once m_distance >= s_maxDistance. */
    virtual void Update(float dt);

    /* Builds the initial motion from params and launch speed (name inferred). */
    static Weapon::Bullet::BulletPosition InitMotion(const UnkParams_80051D10 &params, float speed);
    /* Advances motion under gravity over dt seconds (name inferred). */
    static Weapon::Bullet::BulletPosition
    AdvanceMotion(const Weapon::Bullet::BulletPosition &motion, float dt);
    /* Simulates the projectile trajectory up to maxTime seconds and returns the first hit result
     * (name inferred). */
    static UnkResult_80051B58 TestTrajectory(const UnkParams_80051D10 &params, float maxDistance,
                                             float speed, float maxTime);
    /* Attack callbacks installed on m_attack (names inferred, numbered by slot). Callback 0 writes
     * normalised velocity to param.m_direction, speed to param.m_speed, and when param.m_damage ==
     * 0.0f sets result->field_0x34 = 1 and param.m_isCancelled = true; callback 1 records the hit
     * target, copies param.m_result to result->field_0x38, and sets result->field_0x34 for
     * ATTACK_RESULT_DAMAGED, ATTACK_RESULT_DESTROYED and ATTACK_RESULT_BLOCKED. */
    void OnAttackCallback0(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnAttackCallback1(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Handles impact: for kinds 7 and 8 plays sound 0xE02E and spawns a HealingBlast via
     * fn_80107060; for other kinds spawns a CannonBomb carrying m_attack when hit.field_0x38 is
     * ATTACK_RESULT_DAMAGED or ATTACK_RESULT_DESTROYED (name inferred). */
    void OnHit(const UnkResult_80051B58 &hit);
    /* Launches the cannon trail effect via fn_8005E32C when the kind has a non-negative effect id
     * and syncs its transform (name inferred). */
    void StartEffect();
    /* Clears ELEMENT_ACTIVE on m_effect and resets it when live (name inferred). */
    void StopEffect();
    /* Updates m_effect's position and rotation while live (name inferred). */
    void UpdateEffect();

    /* 0x3C */ float m_range;
    /* 0x40 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x48 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x50 */ int m_kind;
};
CHECK_SIZEOF(Weapon::Bullet::Cannon, 0x54);

} // namespace Bullet
} // namespace Weapon

#endif
