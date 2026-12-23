#include "Game/PlayerShadowWeapon.h"
#include "Game/PlayerBase.h"
#include "Game/WeaponStickBase.h"
#include "Game/fn_80169BB0.h"
#include "boost/shared_ptr.hpp"

namespace {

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

/* Starts the attack while flag 0 of the owner is set and ends it otherwise. Each hit costs one
 * unit of ammunition, sets flag 4 and makes the pad vibrate; an owner left without ammunition
 * gets its slot 11 call. */
void ControlStick::Update(float dt) {
    if (m_owner->m_flags.Test(0)) {
        m_weapon->StartAttack();
    } else {
        m_weapon->EndAttack();
    }

    if (m_weapon->GetHitCount() > 0) {
        m_owner->m_flags.Set(4);
        m_owner->AddAmmo(-m_weapon->GetHitCount());
        fn_8034DF48(1, m_owner->m_owner->field_0x54);
    }

    if (!m_owner->fn_8023AAB4()) {
        m_owner->UnkSlot11();
    }
}

} // namespace

/* Makes the control object of a stick weapon (placeholder name, see PlayerShadowWeapon.h). */
Player::Shadow::ControlWeaponBase *
fn_8023D560(Player::Shadow::ShadowWeapon *owner,
            const boost::shared_ptr<Weapon::WeaponBase> &weapon) {
    return new ControlStick(owner, weapon);
}
