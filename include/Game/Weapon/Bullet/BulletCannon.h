#ifndef GAME_WEAPON_BULLET_BULLETCANNON_H
#define GAME_WEAPON_BULLET_BULLETCANNON_H

#include "Game/Weapon/Bullet/BulletBase.h"
#include "Game/Weapon/Bullet/BulletCannonBomb.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Weapon/Bullet/BulletHit.h"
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
 * Each update advances its parabolic motion, tests m_attack along the step with TestHit, and
 * detonates on impact (creating a HealingBlast for HealCannon01 and HealCannon02, or a CannonBomb
 * for the other kinds) or deletes itself once m_distance reaches s_maxDistance. kind must be below
 * CannonKind::Count (it indexes s_cannonParams without a bounds check). Member names and
 * non-virtual method names are inferred from the bodies. */
class Cannon : public BulletBase {
  public:
    /* Initializes motion, range and attack callbacks for kind and tests at once what lies before
     * the muzzle (TestMuzzleHit). If that test reports a hit, calls OnHit() and deletes this before
     * returning, so the pointer returned by new can be dangling; the create functions of the bullet
     * descriptions do not keep it. */
    Cannon(const BulletParam &params, CannonKind::Id kind, float speed);
    virtual ~Cannon();
    /* Advances parabolic motion by dt, sweeps m_attack with TestHit, and deletes this after OnHit()
     * or once m_distance >= s_maxDistance. */
    virtual void Update(float dt);

    /* Builds the initial motion from params and launch speed (name inferred). */
    static Weapon::Bullet::BulletPosition InitMotion(const BulletParam &params, float speed);
    /* Advances motion under gravity over dt seconds (name inferred). */
    static Weapon::Bullet::BulletPosition
    AdvanceMotion(const Weapon::Bullet::BulletPosition &motion, float dt);
    /* Follows the path of a bullet for at most maxTime seconds and until it has gone maxDistance,
     * and returns the first hit (name inferred). */
    static BulletHit EstimateHit(const BulletParam &params, float maxDistance, float speed,
                                 float maxTime);
    /* The callbacks of m_attack (names inferred). OnHitBefore writes the normalised velocity to
     * param.m_direction and the speed to param.m_speed, and when param.m_damage is 0 it sets
     * m_isHit of the payload and param.m_isCancelled. OnHitAfter records the hit target, copies
     * param.m_result to m_attackResult of the payload, and sets its m_isHit for
     * ATTACK_RESULT_DAMAGED, ATTACK_RESULT_DESTROYED and ATTACK_RESULT_BLOCKED. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Handles impact: for HealCannon01 and HealCannon02 plays SE_SY46_HEALCANNON2 and creates a
     * HealingBlast of TYPE_LEVEL1 and TYPE_LEVEL2; for other kinds spawns a CannonBomb carrying
     * m_attack when hit.m_attackResult is ATTACK_RESULT_DAMAGED or ATTACK_RESULT_DESTROYED (name
     * inferred). */
    void OnHit(const BulletHit &hit);
    /* Plays the trail effect of the bullet's kind, when it has one, and moves it to the bullet
     * (name inferred). */
    void StartEffect();
    /* Clears ELEMENT_ACTIVE on m_effect and resets it when live (name inferred). */
    void StopEffect();
    /* Updates m_effect's position and rotation while live (name inferred). */
    void UpdateEffect();

    /* 0x3C */ float m_range;
    /* 0x40 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x48 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x50 */ CannonKind::Id m_kind;
};
CHECK_SIZEOF_GC(Weapon::Bullet::Cannon, 0x54);
CHECK_SIZEOF_PS2(Weapon::Bullet::Cannon, 0x80);

} // namespace Bullet
} // namespace Weapon

#endif
