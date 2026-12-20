#include "Game/PlayerShadowWeapon.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkResult_80051B58.h"
#include "Game/WeaponCannonBase.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace {

/* ControlCannon (class name from RTTI, @unnamed@PlayerShadowWeaponCannon_cpp@::ControlCannon):
 * the control object of a held cannon (kind 2). It also keeps an aiming effect that follows the
 * point the cannon would hit. Member and method names are inferred. */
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
    /* 0x10 */ float m_cooldown; /* seconds before the next shot, from fn_8005E07C */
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
    //! class only the burst start sets flag 2, and the test has no effect without that flag.
#ifndef SHADOW_MATCHING
    m_shots = 0;
#endif
}

/* Releases the trigger state and stops the aiming effect. */
ControlCannon::~ControlCannon() {
    m_owner->fn_8023AC40();
    m_owner->m_flags.Reset(2);
    if (!m_aimEffect.expired()) {
        m_aimEffect.lock()->RequestStop();
    }
}

/* Counts down the cooldown and fires while flag 2 of the owner is set, the player's motion allows
 * it and bits 0x11 and 0x12 of the player's bit set are clear. Flag 0 (the trigger) starts a
 * burst, flag 1 or a fired shot ends it; each shot sets flag 3 and costs ammunition. Flag 7 of
 * the player's word at 0xA0 selects which of the owner's two helpers runs first. */
void ControlCannon::Update(float dt) {
    if (m_owner->m_owner->field_0xA0.Test(7)) {
        m_owner->fn_8023ACA4();
    } else {
        m_owner->fn_8023AC40();
    }

    if (m_cooldown > 0.0f) {
        m_cooldown -= dt;
        if (m_cooldown <= 0.0f) {
            m_cooldown = 0.0f;
        }
    }

    if (m_owner->m_flags.Test(0) && !m_owner->m_flags.Test(2) && m_cooldown == 0.0f) {
        m_shots = 0;
        m_owner->m_flags.Set(2);
    }

    if (m_owner->m_flags.Test(2) && m_owner->m_owner->field_0x230->fn_800AA640() &&
        m_cooldown == 0.0f && !fn_8006CD78(m_owner->m_owner->field_0xA8.field_0x0, 0x11) &&
        !fn_8006CD78(m_owner->m_owner->field_0xA8.field_0x0, 0x12)) {
        m_cooldown = m_weapon->fn_8005E07C();
    }

    if (m_weapon->GetField0x38()) {
        m_shots++;
        m_owner->m_flags.Set(3);
    }

    if ((m_owner->m_flags.Test(1) || m_shots > 0) && m_owner->m_flags.Test(2)) {
        if (m_cooldown < 0.0f) {
            m_cooldown = 0.0f;
        }
        m_owner->m_flags.Reset(2);
        m_owner->m_flags.Reset(0);
    }

    m_owner->AddAmmo(-m_weapon->field_0x38);
    if (!m_owner->fn_8023AAB4()) {
        m_owner->UnkSlot11();
    } else {
        UpdateAimEffect();
    }
}

/* Creates the aiming effect (0x17B for weapon types 15 and 16, 0x177 otherwise) for the
 * character info at lbl_805EF980 and hides it (flag 8). */
void ControlCannon::CreateAimEffect() {
    if (m_aimEffect.expired()) {
        int id;
        switch (m_weapon->GetField0x14()) {
        case 15:
        case 16:
            id = 0x17B;
            break;
        default:
            id = 0x177;
            break;
        }
        m_aimEffect = fn_8005E3D0(id, boost::weak_ptr<CharInfo>(lbl_805EF980));
        if (!m_aimEffect.expired()) {
            m_aimEffect.lock()->SetFlags(Effect::System::ELEMENT_FLAG_8);
        }
    }
}

/* Hides the aiming effect, and shows it at the point the cannon would hit, turned along the
 * shot, unless the player rides a vehicle whose fn_801B624C is true or the player's fn_80073A20
 * is true. */
void ControlCannon::UpdateAimEffect() {
    if (m_aimEffect.expired()) {
        CreateAimEffect();
    }
    if (m_aimEffect.expired()) {
        return;
    }

    boost::shared_ptr<Effect::System::EffectElement> effect = m_aimEffect.lock();
    effect->SetFlags(Effect::System::ELEMENT_FLAG_8);

    if (fn_8006CD78(m_owner->m_owner->field_0xA8.field_0x0, 0x10)) {
        boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_owner->m_owner->field_0x258.lock();
        if (vehicle && vehicle->fn_801B624C()) {
            return;
        }
    }
    if (m_owner->m_owner->fn_80073A20()) {
        return;
    }

    if (m_owner->m_owner->field_0x230->fn_800AA640()) {
        UnkResult_80051B58 hit = m_weapon->fn_8005E014();
        if (hit.field_0x34) {
            Fn8040Vector2 angles = fn_8040F760(fn_8040CEE8(hit.field_0x18));
            Fn8040Vector3 rotation(angles.x, angles.y, 0.0f);
            fn_80425E4C(effect.get(), hit.field_0x0);
            fn_80425D94(effect.get(), rotation);
            effect->ClearFlags(Effect::System::ELEMENT_FLAG_8);
        }
    }
}

} // namespace

/* Makes the control object of a cannon (placeholder name, see PlayerShadowWeapon.h). */
Player::Shadow::ControlWeaponBase *
fn_8023B734(Player::Shadow::ShadowWeapon *owner,
            const boost::shared_ptr<Weapon::WeaponBase> &weapon) {
    return new ControlCannon(owner, weapon);
}
