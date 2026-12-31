#include "Game/Player/PlayerShadowWeapon.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Weapon/WeaponLockonBase.h"
#include "boost/shared_ptr.hpp"

namespace {

using Player::Shadow::ShadowWeapon;

/* ControlLockon (class name from RTTI, @unnamed@PlayerShadowWeaponLockon_cpp@::ControlLockon):
 * the control object of a held lock-on weapon (type Lockon). Member names are inferred. */
class ControlLockon : public Player::Shadow::ControlWeaponBase {
  public:
    /* Control sequence states stored in m_state (names inferred from Update; m_state stays int
     * because the PS2 release SLUS-21261 accesses it as a four-byte word at 0x503C84-0x503EA8,
     * and Update advances states with m_state++). */
    enum State {
        STATE_IDLE = 0,
        STATE_WAIT_AIM = 1,
        STATE_LOCKING = 2,
        STATE_WAIT_RELEASE = 3,
        STATE_FIRING = 4,
        STATE_FINISH = 100
    };

    ControlLockon(Player::Shadow::ShadowWeapon *owner,
                  const boost::shared_ptr<Weapon::WeaponBase> &weapon);
    virtual ~ControlLockon();
    virtual void Update(float dt);

  private:
    /* 0x08 */ boost::shared_ptr<Weapon::WeaponLockonBase> m_weapon;
    /* 0x10 */ int m_state;      /* State value (see Update) */
    /* 0x14 */ float m_cooldown; /* seconds before STATE_IDLE accepts the trigger again */
};

ControlLockon::ControlLockon(Player::Shadow::ShadowWeapon *owner,
                             const boost::shared_ptr<Weapon::WeaponBase> &weapon)
    : ControlWeaponBase(owner) {
    m_weapon = boost::dynamic_pointer_cast<Weapon::WeaponLockonBase>(weapon);
    m_state = STATE_IDLE;
    m_cooldown = 0.0f;
}

/* Ends a lock-on left running, as STATE_FINISH does. */
ControlLockon::~ControlLockon() {
    m_owner->m_flags.Reset(ShadowWeapon::FLAG_ATTACKING);
    m_owner->DisableWeaponIK();
}

/* Steps the lock-on sequence (behaviour from the bytes; WeaponLockonBase method names are
 * inferred): STATE_IDLE waits out the cooldown and then for FLAG_TRIGGER; STATE_WAIT_AIM waits for
 * the player's motion and starts locking on; STATE_LOCKING stops locking on once the lock count
 * reaches the ammunition left; STATE_WAIT_RELEASE cancels on FLAG_CANCEL, or fires when the
 * trigger is released; STATE_FIRING waits until the weapon is done; STATE_FINISH returns to
 * STATE_IDLE. Shots fired cost ammunition and set FLAG_FIRED; without ammunition the player drops
 * the weapon. */
void ControlLockon::Update(float dt) {
    PlayerStageStatus *playerStatus =
        StageStatus::Instance()->GetPlayer(m_owner->m_owner->GetUserID());

    switch (m_state) {
    case STATE_IDLE:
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
    case STATE_WAIT_AIM:
        if (m_owner->m_owner->m_motion->IsAimed()) {
            m_weapon->EnableLockon();
            m_state++;
        }
        break;
    case STATE_LOCKING:
        if (!playerStatus || playerStatus->m_bullets.Get() <= m_weapon->GetTargetCount()) {
            m_weapon->DisableLockon();
            m_state++;
        }
        /* fall through */
    case STATE_WAIT_RELEASE:
        if (m_owner->m_flags.Test(ShadowWeapon::FLAG_CANCEL)) {
            m_weapon->ResetLockon();
            m_state = STATE_FINISH;
        } else if (!m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER)) {
            m_weapon->DisableLockon();
            m_cooldown = m_weapon->StartFire();
            m_state++;
        }
        break;
    case STATE_FIRING:
        if (m_weapon->GetTargetCount() <= 0) {
            m_state = STATE_FINISH;
        }
        break;
    case STATE_FINISH:
        m_state = STATE_IDLE;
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
        m_owner->CastWeapon();
        return;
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
