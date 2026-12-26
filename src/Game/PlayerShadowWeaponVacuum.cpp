#include "Game/PlayerShadowWeapon.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/WeaponVacuumBase.h"
#include "boost/shared_ptr.hpp"

namespace {

using Player::Shadow::ShadowWeapon;

/* ControlVacuum (class name from RTTI, @unnamed@PlayerShadowWeaponVacuum_cpp@::ControlVacuum):
 * the control object of a held vacuum weapon (type Vacuum). Member names are inferred. */
class ControlVacuum : public Player::Shadow::ControlWeaponBase {
  public:
    ControlVacuum(Player::Shadow::ShadowWeapon *owner,
                  const boost::shared_ptr<Weapon::WeaponBase> &weapon);
    virtual ~ControlVacuum();
    virtual void Update(float dt);

  private:
    /* 0x08 */ boost::shared_ptr<Weapon::WeaponVacuumBase> m_weapon;
    /* 0x10 */ int m_state;  /* 0, 1, 100 to 103 and 200 */
    /* 0x14 */ float m_time; /* seconds; restarted when an object is shot */
};

ControlVacuum::ControlVacuum(Player::Shadow::ShadowWeapon *owner,
                             const boost::shared_ptr<Weapon::WeaponBase> &weapon)
    : ControlWeaponBase(owner) {
    m_weapon = boost::dynamic_pointer_cast<Weapon::WeaponVacuumBase>(weapon);
    m_weapon->SyncAmmo(m_owner->GetAmmo());
    m_state = 0;
    //! @bug m_time is left unset, and Update adds the time step to it on every call (USA (GUPE8P)
    //! 0x8023D834), so the first frames read an unset float. Only state 200 tests it, and state 103
    //! sets it to 0 before entering state 200, so the unset value never decides anything.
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

/* Steps the vacuum sequence (behaviour from the bytes): state 0 waits until no kind-1 object is
 * being pulled in (GetVacuumingObjectCount() == 0); state 1 waits for FLAG_TRIGGER; state 100
 * starts sucking once the player's motion allows it and returns to state 0 when the trigger is
 * released; state 101 stops once an object has arrived; state 102 stops when the trigger is
 * released; state 103 shoots an arrived object, passing the player's field_0x18 (its velocity,
 * inferred); state 200 waits 0.3 seconds. Every frame the weapon learns the player's status bit
 * UnlimitedBullet and SearchWeaponTarget follows whether a held object has arrived; ammunition
 * spent is taken from the owner, an empty owner stops the weapon, and an idle owner left without
 * ammunition gets its slot 11 call. */
void ControlVacuum::Update(float dt) {
    m_time += dt;

    switch (m_state) {
    case 0:
        if (m_weapon->GetVacuumingObjectCount() == 0) {
            m_owner->m_flags.Reset(ShadowWeapon::FLAG_ATTACKING);
            m_owner->DisableWeaponIK();
            m_state++;
        }
        break;
    case 1:
        if (m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER)) {
            m_owner->m_flags.Set(ShadowWeapon::FLAG_ATTACKING);
            m_owner->EnableWeaponIK();
            m_state = 100;
        }
        break;
    case 100:
        if (!m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER)) {
            m_state = 0;
        } else if (m_owner->m_owner->m_motion->fn_800AA640()) {
            m_weapon->StartVacuum();
            m_state++;
        }
        break;
    case 101:
        if (m_weapon->IsHeldObjectArrived()) {
            m_owner->m_flags.Reset(ShadowWeapon::FLAG_ATTACKING);
            m_weapon->StopVacuum();
            m_state++;
        }
        /* fall through */
    case 102:
        if (!m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER)) {
            m_weapon->StopVacuum();
            m_state = 103;
        }
        break;
    case 103:
        if (m_weapon->IsHeldObjectArrived()) {
            m_weapon->Shoot(&m_owner->m_owner->field_0x18);
            m_owner->m_flags.Set(ShadowWeapon::FLAG_FIRED);
            m_time = 0.0f;
            m_state = 200;
        } else if (!m_weapon->HasHeldObject()) {
            m_state = 0;
        }
        break;
    case 200:
        if (m_time > 0.3f) {
            m_state = 0;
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
        m_owner->UnkSlot11();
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
