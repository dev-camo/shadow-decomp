#include "Game/Player/PlayerShadowWeapon.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Weapon/WeaponVacuumBase.h"
#include "boost/shared_ptr.hpp"

namespace {

using Player::Shadow::ShadowWeapon;

/* ControlVacuum (class name from RTTI, @unnamed@PlayerShadowWeaponVacuum_cpp@::ControlVacuum):
 * the control object of a held vacuum weapon (type Vacuum). Member names are inferred. */
class ControlVacuum : public Player::Shadow::ControlWeaponBase {
  public:
    /* Control sequence states stored in m_state (names inferred from Update; m_state stays int
     * because the PS2 release SLUS-21261 accesses it as a four-byte word at 0x504310 and
     * 0x504390-0x5045D0, and Update advances states with m_state++). */
    enum State {
        STATE_WAIT_CLEAR = 0,
        STATE_WAIT_TRIGGER = 1,
        STATE_WAIT_AIM = 100,
        STATE_VACUUMING = 101,
        STATE_WAIT_RELEASE = 102,
        STATE_SHOOT = 103,
        STATE_COOLDOWN = 200
    };

    ControlVacuum(Player::Shadow::ShadowWeapon *owner,
                  const boost::shared_ptr<Weapon::WeaponBase> &weapon);
    virtual ~ControlVacuum();
    virtual void Update(float dt);

  private:
    /* 0x08 */ boost::shared_ptr<Weapon::WeaponVacuumBase> m_weapon;
    /* 0x10 */ int m_state;  /* State value (see Update) */
    /* 0x14 */ float m_time; /* seconds; restarted when an object is shot */
};

ControlVacuum::ControlVacuum(Player::Shadow::ShadowWeapon *owner,
                             const boost::shared_ptr<Weapon::WeaponBase> &weapon)
    : ControlWeaponBase(owner) {
    m_weapon = boost::dynamic_pointer_cast<Weapon::WeaponVacuumBase>(weapon);
    m_weapon->SyncAmmo(m_owner->GetAmmo());
    m_state = STATE_WAIT_CLEAR;
    //! @bug m_time is left unset, and Update adds the time step to it on every call (USA (GUPE8P)
    //! 0x8023D834), so the first frames read an unset float. Only STATE_COOLDOWN tests it, and
    //! STATE_SHOOT sets it to 0 before entering STATE_COOLDOWN, so the unset value never decides
    //! anything.
#ifndef SHADOW_MATCHING
    m_time = 0.0f;
#endif
}

/* Clears FLAG_ATTACKING, disables weapon IK and clears the status bit SearchWeaponTarget. */
ControlVacuum::~ControlVacuum() {
    m_owner->m_flags.Reset(ShadowWeapon::FLAG_ATTACKING);
    m_owner->DisableWeaponIK();
    m_owner->m_owner->m_status.Reset(Player::PlayerStatus::SearchWeaponTarget);
}

/* Steps the vacuum sequence (behaviour from the bytes): STATE_WAIT_CLEAR waits until no kind-1
 * object is being pulled in (GetVacuumingObjectCount() == 0); STATE_WAIT_TRIGGER waits for
 * FLAG_TRIGGER; STATE_WAIT_AIM starts sucking once the player's motion allows it and returns to
 * STATE_WAIT_CLEAR when the trigger is released; STATE_VACUUMING stops once an object has arrived;
 * STATE_WAIT_RELEASE stops when the trigger is released; STATE_SHOOT shoots an arrived object,
 * passing the player's velocity; STATE_COOLDOWN waits 0.3 seconds. Every frame the weapon learns
 * the player's status bit UnlimitedBullet and SearchWeaponTarget follows whether a held object has
 * arrived; ammunition spent is taken from the owner. Without ammunition the vacuum stops, and once
 * it holds nothing and pulls nothing in, the player drops the weapon. */
void ControlVacuum::Update(float dt) {
    m_time += dt;

    switch (m_state) {
    case STATE_WAIT_CLEAR:
        if (m_weapon->GetVacuumingObjectCount() == 0) {
            m_owner->m_flags.Reset(ShadowWeapon::FLAG_ATTACKING);
            m_owner->DisableWeaponIK();
            m_state++;
        }
        break;
    case STATE_WAIT_TRIGGER:
        if (m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER)) {
            m_owner->m_flags.Set(ShadowWeapon::FLAG_ATTACKING);
            m_owner->EnableWeaponIK();
            m_state = STATE_WAIT_AIM;
        }
        break;
    case STATE_WAIT_AIM:
        if (!m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER)) {
            m_state = STATE_WAIT_CLEAR;
        } else if (m_owner->m_owner->m_motion->IsAimed()) {
            m_weapon->StartVacuum();
            m_state++;
        }
        break;
    case STATE_VACUUMING:
        if (m_weapon->IsHeldObjectArrived()) {
            m_owner->m_flags.Reset(ShadowWeapon::FLAG_ATTACKING);
            m_weapon->StopVacuum();
            m_state++;
        }
        /* fall through */
    case STATE_WAIT_RELEASE:
        if (!m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER)) {
            m_weapon->StopVacuum();
            m_state = STATE_SHOOT;
        }
        break;
    case STATE_SHOOT:
        if (m_weapon->IsHeldObjectArrived()) {
            m_weapon->Shoot(&m_owner->m_owner->m_velocity);
            m_owner->m_flags.Set(ShadowWeapon::FLAG_FIRED);
            m_time = 0.0f;
            m_state = STATE_COOLDOWN;
        } else if (!m_weapon->HasHeldObject()) {
            m_state = STATE_WAIT_CLEAR;
        }
        break;
    case STATE_COOLDOWN:
        if (m_time > 0.3f) {
            m_state = STATE_WAIT_CLEAR;
        }
        break;
    }

    m_weapon->SetUnlimitedAmmo(
        m_owner->m_owner->m_status.Test(Player::PlayerStatus::UnlimitedBullet));
    if (m_weapon->IsHeldObjectArrived()) {
        m_owner->m_owner->m_status.Set(Player::PlayerStatus::SearchWeaponTarget);
    } else {
        m_owner->m_owner->m_status.Reset(Player::PlayerStatus::SearchWeaponTarget);
    }

    m_owner->AddAmmo(-m_weapon->GetUsedAmmo());
    if (m_owner->GetAmmo() <= 0) {
        m_weapon->StopVacuum();
    }

    if (!m_owner->HasAmmo() && !m_weapon->HasHeldObject() && !m_weapon->IsHeldObjectArrived() &&
        m_weapon->GetVacuumingObjectCount() == 0) {
        m_owner->CastWeapon();
        return;
    }
}

} // namespace

namespace Player {
namespace Shadow {

/* Makes the control object of a vacuum weapon (name inferred; see PlayerShadowWeapon.h). */
ControlWeaponBase *CreateControlVacuum(ShadowWeapon *owner,
                                       const boost::shared_ptr<Weapon::WeaponBase> &weapon) {
    return new ControlVacuum(owner, weapon);
}

} // namespace Shadow
} // namespace Player
