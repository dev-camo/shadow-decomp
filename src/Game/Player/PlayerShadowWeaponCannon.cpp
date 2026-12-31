#include "Game/Player/PlayerShadowWeapon.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Vehicle/TVehicleBase.h"
#include "Game/Weapon/Bullet/BulletHit.h"
#include "Game/Weapon/WeaponCannonBase.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace {

using Player::Shadow::ShadowWeapon;

/* ControlCannon (class name from RTTI, @unnamed@PlayerShadowWeaponCannon_cpp@::ControlCannon):
 * the control object of a held cannon (type Cannon). It also keeps an aiming effect that follows
 * the point the cannon would hit. Member and method names are inferred. */
class ControlCannon : public Player::Shadow::ControlWeaponBase {
  public:
    ControlCannon(Player::Shadow::ShadowWeapon *owner,
                  const boost::shared_ptr<Weapon::WeaponBase> &weapon);
    virtual ~ControlCannon();
    virtual void Update(float dt);

  private:
    void CreateAimEffect();
    void UpdateAimEffect();

    /* 0x08 */ boost::shared_ptr<Weapon::WeaponCannonBase> m_weapon;
    /* 0x10 */ float m_cooldown; /* seconds before the next shot, from Shoot */
    /* 0x14 */ int m_shots;      /* shots fired since the trigger was pressed */
    /* 0x18 */ boost::weak_ptr<Effect::System::EffectElement> m_aimEffect;
};

ControlCannon::ControlCannon(Player::Shadow::ShadowWeapon *owner,
                             const boost::shared_ptr<Weapon::WeaponBase> &weapon)
    : ControlWeaponBase(owner) {
    m_weapon = boost::dynamic_pointer_cast<Weapon::WeaponCannonBase>(weapon);
    m_cooldown = 0.0f;
    //! @bug m_shots is left unset. Update sets it to 0 when a burst starts, but increments it for
    //! every shot the weapon reports (USA (GUPE8P) 0x8023BC38) and reads it in the burst end test
    //! (0x8023BC6C), so a shot or a test before the first burst reads an unset value. In this
    //! class only the burst start sets FLAG_ATTACKING, and the test has no effect without it.
#ifndef SHADOW_MATCHING
    m_shots = 0;
#endif
}

/* Clears FLAG_ATTACKING, disables weapon IK and stops the aiming effect. */
ControlCannon::~ControlCannon() {
    m_owner->DisableWeaponIK();
    m_owner->m_flags.Reset(ShadowWeapon::FLAG_ATTACKING);
    if (!m_aimEffect.expired()) {
        m_aimEffect.lock()->RequestStop();
    }
}

/* Counts down the cooldown and fires while FLAG_ATTACKING is set, the player's motion allows it and
 * the status bits Damage and Dead are clear. FLAG_TRIGGER starts a burst, FLAG_CANCEL or a fired
 * shot ends it; each shot sets FLAG_FIRED and costs ammunition. The player's ability UseWeapon
 * selects EnableWeaponIK or DisableWeaponIK. */
void ControlCannon::Update(float dt) {
    if (m_owner->m_owner->m_abilities.Test(Player::PlayerAbility::UseWeapon)) {
        m_owner->EnableWeaponIK();
    } else {
        m_owner->DisableWeaponIK();
    }

    if (m_cooldown > 0.0f) {
        m_cooldown -= dt;
        if (m_cooldown <= 0.0f) {
            m_cooldown = 0.0f;
        }
    }

    if (m_owner->m_flags.Test(ShadowWeapon::FLAG_TRIGGER) &&
        !m_owner->m_flags.Test(ShadowWeapon::FLAG_ATTACKING) && m_cooldown == 0.0f) {
        m_shots = 0;
        m_owner->m_flags.Set(ShadowWeapon::FLAG_ATTACKING);
    }

    if (m_owner->m_flags.Test(ShadowWeapon::FLAG_ATTACKING) &&
        m_owner->m_owner->m_motion->IsAimed() && m_cooldown == 0.0f &&
        !m_owner->m_owner->m_status.Test(Player::PlayerStatus::Damage) &&
        !m_owner->m_owner->m_status.Test(Player::PlayerStatus::Dead)) {
        m_cooldown = m_weapon->Shoot();
    }

    if (m_weapon->GetFiredCount()) {
        m_shots++;
        m_owner->m_flags.Set(ShadowWeapon::FLAG_FIRED);
    }

    if ((m_owner->m_flags.Test(ShadowWeapon::FLAG_CANCEL) || m_shots > 0) &&
        m_owner->m_flags.Test(ShadowWeapon::FLAG_ATTACKING)) {
        if (m_cooldown < 0.0f) {
            m_cooldown = 0.0f;
        }
        m_owner->m_flags.Reset(ShadowWeapon::FLAG_ATTACKING);
        m_owner->m_flags.Reset(ShadowWeapon::FLAG_TRIGGER);
    }

    m_owner->AddAmmo(-m_weapon->GetFiredCount());
    if (!m_owner->HasAmmo()) {
        m_owner->CastWeapon();
        return;
    }
    UpdateAimEffect();
}

/* Creates the aiming effect of the weapon without an owner and hides it. */
void ControlCannon::CreateAimEffect() {
    if (m_aimEffect.expired()) {
        int id;
        switch (m_weapon->GetKind()) {
        case Weapon::Kind::BlackBarrel:
        case Weapon::Kind::BigBarrel:
            id = COMMON_EFFECT_CURSOR_BK;
            break;
        default:
            id = COMMON_EFFECT_CURSOR_GUN_2;
            break;
        }
        m_aimEffect = Weapon::CreateEffect(id, boost::weak_ptr<CharInfo>(g_noCharInfo));
        if (!m_aimEffect.expired()) {
            m_aimEffect.lock()->Hide();
        }
    }
}

/* Hides the aiming effect, and shows it at the point the cannon would hit, turned along the shot,
 * unless the player drives a vehicle that has a weapon or the player's IsHidden is true. */
void ControlCannon::UpdateAimEffect() {
    if (m_aimEffect.expired()) {
        CreateAimEffect();
    }
    if (!m_aimEffect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect = m_aimEffect.lock();
        effect->Hide();

        if (m_owner->m_owner->m_status.Test(Player::PlayerStatus::Drive)) {
            boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_owner->m_owner->m_vehicle.lock();
            if (vehicle && vehicle->HasWeapon()) {
                return;
            }
        }
        if (m_owner->m_owner->IsHidden()) {
            return;
        }

        if (m_owner->m_owner->m_motion->IsAimed()) {
            Weapon::Bullet::BulletHit hit = m_weapon->EstimateHit();
            if (hit.m_isHit) {
                Angle2 angles = ForwardToAngles(hit.m_movement.Normalized());
                Vector3 rotation;
                rotation.Set(angles.x, angles.y, 0.0f);
                effect->SetBasePosition(hit.m_position);
                effect->SetBaseRotation(rotation);
                effect->Show();
            }
        }
    }
}

} // namespace

namespace Player {
namespace Shadow {

/* Makes the control object of a cannon (name inferred; see PlayerShadowWeapon.h). */
ControlWeaponBase *CreateControlCannon(ShadowWeapon *owner,
                                       const boost::shared_ptr<Weapon::WeaponBase> &weapon) {
    return new ControlCannon(owner, weapon);
}

} // namespace Shadow
} // namespace Player
