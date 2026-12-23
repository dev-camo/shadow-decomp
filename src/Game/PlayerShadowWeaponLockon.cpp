#include "Game/PlayerShadowWeapon.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/UnkManager_80079808.h"
#include "Game/WeaponLockonBase.h"
#include "boost/shared_ptr.hpp"

namespace {

/* ControlLockon (class name from RTTI, @unnamed@PlayerShadowWeaponLockon_cpp@::ControlLockon):
 * the control object of a held lock-on weapon (type Lockon). Member names are inferred. */
class ControlLockon : public Player::Shadow::ControlWeaponBase {
  public:
    ControlLockon(Player::Shadow::ShadowWeapon *owner,
                  const boost::shared_ptr<Weapon::WeaponBase> &weapon);
    virtual ~ControlLockon();
    virtual void Update(float dt);

  private:
    /* 0x08 */ boost::shared_ptr<Weapon::WeaponLockonBase> m_weapon;
    /* 0x10 */ int m_state;      /* 0 to 4, and 100 to finish */
    /* 0x14 */ float m_cooldown; /* seconds before state 0 accepts the trigger again */
};

ControlLockon::ControlLockon(Player::Shadow::ShadowWeapon *owner,
                             const boost::shared_ptr<Weapon::WeaponBase> &weapon)
    : ControlWeaponBase(owner) {
    m_weapon = boost::dynamic_pointer_cast<Weapon::WeaponLockonBase>(weapon);
    m_state = 0;
    m_cooldown = 0.0f;
}

/* Ends a lock-on left running, as state 100 does. */
ControlLockon::~ControlLockon() {
    m_owner->m_flags.Reset(2);
    m_owner->fn_8023AC40();
}

/* Steps the lock-on sequence (behaviour from the bytes; the weapon calls are placeholders):
 * state 0 waits out the cooldown and then for flag 0 of the owner (the trigger); state 1 waits
 * for the player's motion and starts locking on; state 2 stops locking on once the lock count
 * reaches the ammunition left; state 3 cancels on flag 1, or fires when the trigger is released;
 * state 4 waits until the weapon is done; state 100 returns to state 0. Shots fired cost
 * ammunition and set flag 3; an owner left without ammunition gets its slot 11 call. */
void ControlLockon::Update(float dt) {
    UnkEntry_80178B5C *entry =
        fn_80178B5C(UnkManager_80079808::Instance(), m_owner->m_owner->field_0x54);

    switch (m_state) {
    case 0:
        if (m_cooldown > 0.0f) {
            m_cooldown -= dt;
            if (m_cooldown <= 0.0f) {
                m_cooldown = 0.0f;
            }
        } else if (m_owner->m_flags.Test(0)) {
            m_owner->m_flags.Set(2);
            m_owner->fn_8023ACA4();
            m_state++;
        }
        break;
    case 1:
        if (m_owner->m_owner->field_0x230->fn_800AA640()) {
            m_weapon->fn_8005FA68();
            m_state++;
        }
        break;
    case 2:
        if (entry == NULL || fn_8016EF30(&entry->m_bulletCount) <= m_weapon->fn_8005F9C8()) {
            m_weapon->fn_8005FA38();
            m_state++;
        }
        /* fall through */
    case 3:
        if (m_owner->m_flags.Test(1)) {
            m_weapon->fn_8005FA14();
            m_state = 100;
        } else if (!m_owner->m_flags.Test(0)) {
            m_weapon->fn_8005FA38();
            m_cooldown = m_weapon->fn_8005FA98();
            m_state++;
        }
        break;
    case 4:
        if (m_weapon->fn_8005F9C8() <= 0) {
            m_state = 100;
        }
        break;
    case 100:
        m_state = 0;
        m_owner->m_flags.Reset(2);
        m_owner->fn_8023AC40();
        break;
    }

    int shots = m_weapon->fn_8005F9A0();
    if (shots) {
        m_owner->m_flags.Set(3);
        m_owner->AddAmmo(-shots);
    }

    if (!m_owner->fn_8023AAB4()) {
        m_owner->UnkSlot11();
    }
}

} // namespace

/* Makes the control object of a lock-on weapon (placeholder name, see PlayerShadowWeapon.h). */
Player::Shadow::ControlWeaponBase *
fn_8023D150(Player::Shadow::ShadowWeapon *owner,
            const boost::shared_ptr<Weapon::WeaponBase> &weapon) {
    return new ControlLockon(owner, weapon);
}
