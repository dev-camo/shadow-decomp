#ifndef GAME_WEAPON_BULLET_BULLETGUN_H
#define GAME_WEAPON_BULLET_BULLETGUN_H

#include "Game/Weapon/Bullet/BulletBase.h"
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

/* What a bullet of a gun does where it hits (see BulletGun::OnHit), named after the weapons. An
 * enumeration in the original too: the value is a word in the GameCube releases (USA (GUPE8P)
 * 0x80056600) and a single byte in the PS2 release (SLUS-21261, 0x312700), as the enumerations of
 * the two compilers are. The names are inferred. */
namespace HitKind {
enum Id {
    /* The HandGun, the SubMachineGun, the AutoRifle, the AntiAircraftRifle, the Vulcan and the
     * EggGun. */
    Gun = 0,
    /* The LightShot, the FlashShot and the HeavyShot. */
    LightShot,
    GunBattery,
    BKBattery,
    /* Nothing passes it. Its effect is COMMON_EFFECT_BK_HIT_B, and the HeavyShot in flight has
     * COMMON_EFFECT_BK_BULLET_B. */
    HeavyShot,
    Katana01,
    Katana02,
    ShadowRifle
};
} // namespace HitKind

/* Weapon::Bullet::BulletGun (class name from RTTI, with Weapon::Bullet::BulletBase as its only
 * direct base): straight-flying projectile used by gun weapons. Each update in STATE_FLY advances
 * its motion, tests m_attack along the segment it moved this update (TestHit), and spawns a
 * per-kind hit effect (or a CannonBomb for the BKBattery) on impact (advancing m_state to clean up
 * and delete on the next two updates), or deletes itself immediately once m_distance >= m_range.
 * Member names and non-virtual method names are inferred from the bodies. */
class BulletGun : public BulletBase {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_FLY = 0,
        /* The bullet has hit something; the next Update releases the attack and the effect. */
        STATE_HIT,
        /* The next Update deletes the bullet. */
        STATE_END
    };

    /* The values of m_hitResult (names inferred). An enumeration in the original, as HitKind is
     * (SLUS-21261, 0x3120F4). */
    enum HitResult {
        HIT_RESULT_STOPPED = 1, /* the attack has stopped the bullet */
        HIT_RESULT_NONE = 2     /* before each test of the flight */
    };

    BulletGun(const BulletParam &params, int effectId, float damage, float range, float speed,
              HitKind::Id hitKind);
    virtual ~BulletGun();
    virtual void Update(float dt);

    /* Returns motion with its position moved by velocity * dt (name inferred). */
    static Weapon::Bullet::BulletPosition
    AdvanceMotion(const Weapon::Bullet::BulletPosition &motion, float dt);
    /* Advances flight by dt, tests the segment it moved with TestHit, updates effect, and deletes
     * the bullet once m_distance >= m_range (name inferred). */
    void UpdateFly(float dt);
    /* Releases m_attack and stops m_effect (name inferred). */
    void Cleanup();
    /* Plays the effects of m_hitKind or, for the BKBattery, creates a CannonBomb (name
     * inferred). */
    void OnHit(const BulletHit &hit);
    /* The callbacks of m_attack (names inferred). OnHitBefore writes the normalised velocity to
     * param.m_direction and m_speed to param.m_speed; OnHitAfter records the hit target, copies
     * param.m_result to m_attackResult of the payload, and sets m_hitResult and the payload's
     * m_isHit for ATTACK_RESULT_DAMAGED, ATTACK_RESULT_DESTROYED and ATTACK_RESULT_BLOCKED. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Launches effectId when non-negative and updates its transform (name inferred). */
    void StartEffect(int effectId);
    /* Stops and resets m_effect when still live (name inferred). */
    void StopEffect();
    /* Updates m_effect's position and rotation while live (name inferred). */
    void UpdateEffect();

    /* Follows the path of a bullet in steps of 0.25 seconds, for at most time seconds and until it
     * has gone range, and returns the first hit (name inferred). */
    static BulletHit EstimateHit(const BulletParam &params, float range, float speed, float time);

    /* 0x3C */ int m_state; /* a State */
    /* 0x40 */ float m_range;
    /* 0x44 */ float m_speed;
    /* 0x48 */ HitResult m_hitResult; /* nothing reads it */
    /* 0x4C */ HitKind::Id m_hitKind;
    /* 0x50 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x58 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF_GC(Weapon::Bullet::BulletGun, 0x60);
CHECK_SIZEOF_PS2(Weapon::Bullet::BulletGun, 0x80);

} // namespace Bullet
} // namespace Weapon

#endif
