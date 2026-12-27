#ifndef GAME_BULLETGUN_H
#define GAME_BULLETGUN_H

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

/* Weapon::Bullet::BulletGun (class name from RTTI, with Weapon::Bullet::BulletBase as its only
 * direct base): straight-flying projectile used by gun weapons. Each update in state 0 advances
 * its motion, tests m_attack along the segment it moved this update (fn_8005AFE4), and spawns a
 * per-kind hit effect (or a CannonBomb for kind 3) on impact (advancing m_state to clean up and
 * delete on the next two updates), or deletes itself immediately once m_distance >= m_range. Member
 * names and non-virtual method names are inferred from the bodies. */
class BulletGun : public BulletBase {
  public:
    BulletGun(const UnkParams_80051D10 &params, float attackPower, float range, float speed,
              int effectId, int hitKind);
    virtual ~BulletGun();
    virtual void Update(float dt);

    /* Returns motion with its position moved by velocity * dt (name inferred). */
    static Weapon::Bullet::BulletPosition
    AdvanceMotion(const Weapon::Bullet::BulletPosition &motion, float dt);
    /* Advances flight by dt, tests segment collision via fn_8005AFE4, updates effect, and deletes
     * the bullet once m_distance >= m_range (name inferred). */
    void UpdateFly(float dt);
    /* Releases m_attack and stops m_effect (name inferred). */
    void Cleanup();
    /* Plays the per-m_hitKind impact effect or spawns a CannonBomb (case 3) (name inferred). */
    void OnHit(const UnkResult_80051B58 &hit);
    /* Attack callbacks installed on m_attack (names inferred, numbered by slot). Callback 0 writes
     * normalised velocity to param.m_direction and m_speed to param.m_speed; callback 1 records the
     * hit target, copies param.m_result to result->field_0x38, and sets m_hitResult and
     * result->field_0x34 for ATTACK_RESULT_DAMAGED, ATTACK_RESULT_DESTROYED and
     * ATTACK_RESULT_BLOCKED. */
    void OnAttackCallback0(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnAttackCallback1(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Launches effectId when non-negative and updates its transform (name inferred). */
    void StartEffect(int effectId);
    /* Stops and resets m_effect when still live (name inferred). */
    void StopEffect();
    /* Updates m_effect's position and rotation while live (name inferred). */
    void UpdateEffect();

    /* Steps a probe ray in 0.25s increments up to time and range, returning the first hit (name
     * inferred). */
    static UnkResult_80051B58 TestTrajectory(const UnkParams_80051D10 &params, float range,
                                             float speed, float time);

    /* 0x3C */ int m_state;
    /* 0x40 */ float m_range;
    /* 0x44 */ float m_speed;
    /* 0x48 */ int m_hitResult;
    /* 0x4C */ int m_hitKind;
    /* 0x50 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x58 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF(Weapon::Bullet::BulletGun, 0x60);

} // namespace Bullet
} // namespace Weapon

#endif
