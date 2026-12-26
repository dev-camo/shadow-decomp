#include "Game/PlayerShadowWeapon.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/StageStatus.h"
#include "Game/WeaponLockonBase.h"
#include "boost/shared_ptr.hpp"

namespace {

using Player::Shadow::ShadowWeapon;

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
    m_owner->m_flags.Reset(ShadowWeapon::FLAG_ATTACKING);
    m_owner->DisableWeaponIK();
}

/* Steps the lock-on sequence (behaviour from the bytes; WeaponLockonBase method names are
 * inferred):
 * state 0 waits out the cooldown and then for FLAG_TRIGGER; state 1 waits for the player's motion
 * and starts locking on; state 2 stops locking on once the lock count reaches the ammunition left;
 * state 3 cancels on FLAG_CANCEL, or fires when the trigger is released; state 4 waits until the
 * weapon is done; state 100 returns to state 0. Shots fired cost ammunition and set FLAG_FIRED; an
 * owner left without ammunition gets its slot 11 call. */
void ControlLockon::Update(float dt) {
    PlayerStageStatus *playerStatus =
        StageStatus::Instance()->GetPlayer(m_owner->m_owner->field_0x54);

    switch (m_state) {
    case 0:
        if (m_cooldown > 0.0f) {
            m_cooldown -= dt;
            if (m_cooldown <= 0.0f) {
                m_cooldown = 0.0f;
            }
        } else if (m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER)) {
            m_owner->m_flags.Set(ShadowWeapon::FLAG_ATTACKING);
            m_owner->EnableWeaponIK();
            m_state++;
        }
        break;
    case 1:
        if (m_owner->m_owner->m_motion->fn_800AA640()) {
            m_weapon->EnableLockon();
            m_state++;
        }
        break;
    case 2:
        if (playerStatus == NULL || playerStatus->m_bullets.Get() <= m_weapon->GetTargetCount()) {
            m_weapon->DisableLockon();
            m_state++;
        }
        /* fall through */
    case 3:
        if (m_owner->m_flags.Test(ShadowWeapon::FLAG_CANCEL)) {
            m_weapon->ResetLockon();
            m_state = 100;
        } else if (!m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER)) {
            m_weapon->DisableLockon();
            m_cooldown = m_weapon->StartFire();
            m_state++;
        }
        break;
    case 4:
        if (m_weapon->GetTargetCount() <= 0) {
            m_state = 100;
        }
        break;
    case 100:
        m_state = 0;
        m_owner->m_flags.Reset(ShadowWeapon::FLAG_ATTACKING);
        m_owner->DisableWeaponIK();
        break;
    }

    int shots = m_weapon->GetFiredCount();
    if (shots) {
        m_owner->m_flags.Set(ShadowWeapon::FLAG_FIRED);
        m_owner->AddAmmo(-shots);
    }

    if (!m_owner->HasAmmo()) {
        m_owner->UnkSlot11();
    }
}

} // namespace

namespace Player {
namespace Shadow {

/* Makes the control object of a lock-on weapon (name inferred; see PlayerShadowWeapon.h). */
ControlWeaponBase *CreateControlLockon(ShadowWeapon *owner,
                                       const boost::shared_ptr<Weapon::WeaponBase> &weapon) {
    return new ControlLockon(owner, weapon);
}

} // namespace Shadow
} // namespace Player
