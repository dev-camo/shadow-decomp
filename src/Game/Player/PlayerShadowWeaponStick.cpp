#include "Game/Player/PlayerShadowWeapon.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Weapon/WeaponStickBase.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "boost/shared_ptr.hpp"

namespace {

using Player::Shadow::ShadowWeapon;

/* ControlStick (class name from RTTI, @unnamed@PlayerShadowWeaponStick_cpp@::ControlStick): the
 * control object of a held stick weapon (type Stick). */
class ControlStick : public Player::Shadow::ControlWeaponBase {
  public:
    ControlStick(Player::Shadow::ShadowWeapon *owner,
                 const boost::shared_ptr<Weapon::WeaponBase> &weapon);
    virtual ~ControlStick();
    virtual void Update(float dt);

  private:
    /* 0x8 */ boost::shared_ptr<Weapon::WeaponStickBase> m_weapon;
};

ControlStick::ControlStick(Player::Shadow::ShadowWeapon *owner,
                           const boost::shared_ptr<Weapon::WeaponBase> &weapon)
    : ControlWeaponBase(owner) {
    m_weapon = boost::dynamic_pointer_cast<Weapon::WeaponStickBase>(weapon);
}

ControlStick::~ControlStick() {}

/* Starts the attack while FLAG_TRIGGER is set and ends it otherwise. Each hit costs one unit of
 * ammunition, sets FLAG_MELEE_HIT and makes the pad vibrate; without ammunition the player drops
 * the stick. */
void ControlStick::Update(float dt) {
    if (m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER)) {
        m_weapon->StartAttack();
    } else {
        m_weapon->EndAttack();
    }

    if (m_weapon->GetHitCount() > 0) {
        m_owner->m_flags.Set(ShadowWeapon::FLAG_MELEE_HIT);
        m_owner->AddAmmo(-m_weapon->GetHitCount());
        Vibration::Start(1, m_owner->m_owner->GetUserID());
    }

    if (m_owner->HasAmmo()) {
        return;
    }
    m_owner->CastWeapon();
}

} // namespace

namespace Player {
namespace Shadow {

/* Makes the control object of a stick weapon (name inferred; see PlayerShadowWeapon.h). */
ControlWeaponBase *CreateControlStick(ShadowWeapon *owner,
                                      const boost::shared_ptr<Weapon::WeaponBase> &weapon) {
    return new ControlStick(owner, weapon);
}

} // namespace Shadow
} // namespace Player
