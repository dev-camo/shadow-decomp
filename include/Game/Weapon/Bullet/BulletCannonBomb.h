#ifndef GAME_WEAPON_BULLET_BULLETCANNONBOMB_H
#define GAME_WEAPON_BULLET_BULLETCANNONBOMB_H

#include "Game/Weapon/Bullet/BulletBase.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
class CharaColliAttack;
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace Weapon {
namespace Bullet {

/* The kinds of Weapon::Bullet::Cannon and of the explosion CannonBomb: the index into the
 * parameters of both classes. An enumeration in the original too: the value is a word in the
 * GameCube releases (USA (GUPE8P) 0x80053EE8) and a single byte in the PS2 release (SLUS-21261,
 * 0x3D8D08), as the enumerations of the two compilers are. The names are inferred. */
namespace CannonKind {
enum Id {
    Grenade = 0,
    Bazooka,
    TankCannon,
    BlackBarrel,
    BigBarrel,
    EggBazooka,
    /* Only an explosion: the BKBattery shoots a Weapon::Bullet::BulletGun. */
    BKBattery,
    /* These two have no explosion: they heal where they hit. */
    HealCannon01,
    HealCannon02,

    Count
};
} // namespace CannonKind

/* Weapon::Bullet::CannonBomb (class name from RTTI, with Weapon::Bullet::BulletBase as its only
 * direct base): expanding explosion sphere spawned from an impacting cannon bullet. It copies
 * position/owner from the parent bullet, plays a sound and effect from its per-kind table, creates
 * a collision sphere whose radius grows linearly over the entry's duration, and destroys itself in
 * Update once m_timer reaches the duration. Member names and non-virtual method names are inferred
 * from the bodies. */
class CannonBomb : public BulletBase {
  public:
    CannonBomb(
        const BulletBase &parent, CannonKind::Id kind,
        const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &prevAttack);
    virtual ~CannonBomb();
    virtual void Update(float dt);

    /* Creates the explosion's collision sphere and attack object, installs the callbacks, copies
     * any already-hit targets from prevAttack when non-expired, and sets the sphere's initial size
     * (name inferred). */
    void SetupCollision(
        const BulletBase &parent, float damage,
        const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &prevAttack);
    /* Resets m_colli when non-null (name inferred). */
    void ClearCollision();
    /* Updates m_colli position to m_motion.position and scales its radius to
     * m_maxRadius * m_timer / duration (name inferred). */
    void UpdateCollision();
    /* The callbacks of m_attack (names inferred). OnHitBefore is empty; OnHitAfter records the hit
     * target in m_attack's hit list. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* Allocates a self-owning CannonBomb (deleted by its own Update; name inferred; parent must be
     * non-null, unchecked). */
    static void
    Create(const BulletBase *parent, CannonKind::Id kind,
           const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &prevAttack);

    /* 0x3C */ float m_timer;
    /* 0x40 */ float m_maxRadius;
    /* 0x44 */ CannonKind::Id m_kind;
    /* 0x48 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x50 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
};
CHECK_SIZEOF_GC(Weapon::Bullet::CannonBomb, 0x58);
CHECK_SIZEOF_PS2(Weapon::Bullet::CannonBomb, 0x80);

} // namespace Bullet
} // namespace Weapon

#endif
