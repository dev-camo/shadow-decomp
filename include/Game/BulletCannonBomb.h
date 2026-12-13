#ifndef GAME_BULLETCANNONBOMB_H
#define GAME_BULLETCANNONBOMB_H

#include "Game/BulletBase.h"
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

/* Weapon::Bullet::CannonBomb (class name from RTTI, with Weapon::Bullet::BulletBase as its only
 * direct base): expanding explosion sphere spawned from an impacting cannon bullet. It copies
 * position/owner from the parent bullet, plays a sound and effect from its per-kind table, creates
 * a sphere collision probe whose radius grows linearly over the entry's duration, and destroys
 * itself in Update once m_timer reaches the duration. Member names and non-virtual method names
 * are inferred from the bodies. */
class CannonBomb : public BulletBase {
  public:
    CannonBomb(const BulletBase &parent, int kind,
               boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> *prevAttack);
    virtual ~CannonBomb();
    virtual void Update(float dt);

    /* Creates the explosion sphere probe and attack object, installs the callbacks, copies any
     * already-hit targets from prevAttack when non-expired, and sets the initial probe size (name
     * inferred; prevAttack must be non-null, unchecked). */
    void
    SetupCollision(const BulletBase &parent,
                   boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> *prevAttack,
                   float attackPower);
    /* Resets m_colli when non-null (name inferred). */
    void ClearCollision();
    /* Updates m_colli position to m_motion.position and scales its radius to
     * m_maxRadius * m_timer / duration (name inferred). */
    void UpdateCollision();
    /* Attack callbacks installed on m_attack (names inferred, numbered by slot). Callback 0
     * (slot 0) is empty; callback 1 (slot 1) records the hit target in m_attack's hit list. */
    void OnAttackCallback0(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnAttackCallback1(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* Allocates a self-owning CannonBomb (deleted by its own Update; name inferred; parent and
     * prevAttack must be non-null, unchecked). */
    static void
    Create(const BulletBase *parent, int kind,
           boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> *prevAttack);

    /* 0x3C */ float m_timer;
    /* 0x40 */ float m_maxRadius;
    /* 0x44 */ int m_kind;
    /* 0x48 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x50 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
};
CHECK_SIZEOF(Weapon::Bullet::CannonBomb, 0x58);

} // namespace Bullet
} // namespace Weapon

#endif
