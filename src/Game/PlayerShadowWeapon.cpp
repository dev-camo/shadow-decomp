/* Player::Shadow::ShadowWeapon (file name inferred from the RTTI strings of its neighbours,
 * @unnamed@PlayerShadowWeaponGun_cpp@ and the like).
 *
 * The held weapon's type and kind are read three ways, each as the original does: through
 * GetField0x14/GetField0x18 where the original calls the smart pointer's operator-> out of line
 * and reads the word in place, through GetType where it calls that out-of-line accessor, and as
 * plain members where it reads them without a call. */
#include "Game/PlayerShadowWeapon.h"
#include "Game/PlayerShadow.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/PlayerTargetBase.h"
#include "Game/SharedConstants.h"
#include "Game/fn_804157E8_motion_control.h"
#include "boost/bind.hpp"
#include "Game/PlayerOption.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkManager_80079808.h"
#include "Game/WeaponBase.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponItem.h"
#include "Game/fn_80221BA8.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8040_random.h"

/* The largest recoil offset of the held weapon, along the player's facing direction (name
 * inferred). */
static Fn8040Vector3 s_maxRecoil(0.0f, 0.0f, 3.0f);

namespace Player {
namespace Shadow {

ShadowWeapon::ShadowWeapon(Task *parent, const boost::shared_ptr<PlayerBase> &owner)
    : WeaponBase(parent, owner) {
    m_name = "ShadowWeapon";
    m_control = 0;
    m_flags.Clear();
    fn_8040CE60(&m_recoil);
    m_gripAngle = 0.0f;
}

ShadowWeapon::~ShadowWeapon() {
    ReleaseWeapon();
}

} // namespace Shadow
} // namespace Player

int Weapon::WeaponBase::GetType() const {
    return field_0x14;
}

namespace Player {
namespace Shadow {

void ShadowWeapon::Update(float) {
    float dt = *m_owner->field_0x60;

    m_flags.Reset(3);
    m_flags.Reset(4);
    if (m_weapon) {
        fn_8023AA28();
        m_weapon->Update(dt);
        if (m_control) {
            m_control->Update(dt);
        }
    }

    if (m_weapon && UnkSlot17()) {
        Fn8040Vector3 kick(fn_8040D0AC(s_maxRecoil, m_owner->field_0x24C->fn_80206AD4()));
        AddVector(&m_recoil, kick * m_weapon->fn_8005CED4());
        AddVector(&m_recoil, kick * fn_8005B904(m_weapon->GetType()));

        int vibration = fn_8005B834(UnkSlot5());
        if (vibration != -1 && m_owner->field_0x54 != -1) {
            fn_8034DF48(vibration, m_owner->field_0x54);
        }

        float maxLength = fn_8040CF2C(s_maxRecoil);
        if (fn_8040CF2C(m_recoil) > maxLength) {
            float length = fn_8040CF50(s_maxRecoil);
            m_recoil = fn_8040CEE8(m_recoil) * length;
        }
    }
    fn_8040CE38(&m_recoil, 0.859375f);
}

void ShadowWeapon::UnkSlot2(int type, int ammo) {
    const unsigned short sound = fn_8005B954(type);
    if (sound != 0xFFFF) {
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), sound, 0, 0);
    }

    if (m_weapon) {
        if (type == m_weapon->field_0x14) {
            if (ammo < 0) {
                ammo = fn_8005B9AC(type);
            }
            AddAmmo(ammo);
            return;
        }
        ReleaseWeapon();
    }
    fn_8023A248(type, ammo);
}

/* Not matching: in all three regions the original keeps the type of the new weapon in r0 and that
 * of the held one in r4 (USA (GUPE8P) 0x8023B23C-0x8023B25C); this source swaps the two, which
 * is the unit's only difference (6 bytes in four words). Spellings of the comparison, const and
 * unsigned types for type, and a by-value parameter do not change it; revisit with the callers'
 * parameter form. */
void ShadowWeapon::fn_800ADDD8(const boost::shared_ptr<Weapon::WeaponBase> &weapon, int ammo) {
    int type = weapon->field_0x14;
    if (m_weapon) {
        if (type == m_weapon->field_0x14) {
            if (ammo < 0) {
                ammo = fn_8005B9AC(type);
            }
            AddAmmo(ammo);
            return;
        }
        ReleaseWeapon();
    }
    SetWeapon(weapon, ammo);
}

boost::shared_ptr<Weapon::WeaponBase> ShadowWeapon::fn_800813B8() {
    return m_weapon;
}

int ShadowWeapon::UnkSlot5() {
    if (m_weapon) {
        return m_weapon->GetField0x14();
    }
    return 0;
}

int ShadowWeapon::UnkSlot6() {
    if (m_weapon) {
        return m_weapon->GetField0x18();
    }
    return 0;
}

float ShadowWeapon::UnkSlot7() {
    if (m_weapon) {
        return m_weapon->fn_8005CF14();
    }
    return 0.0f;
}

void ShadowWeapon::UnkSlot8() {
    m_flags.Set(0);
    m_flags.Reset(1);
    m_owner->field_0xA8.Set(0x19);
}

void ShadowWeapon::UnkSlot9() {
    m_flags.Set(1);
    m_flags.Reset(0);
    m_owner->field_0xA8.Reset(0x19);
}

void ShadowWeapon::UnkSlot10() {
    m_flags.Reset(0);
    m_owner->field_0xA8.Reset(0x19);
}

void ShadowWeapon::UnkSlot11() {
    if (!fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x33)) {
        m_flags.Reset(0);
        m_owner->field_0xA8.Reset(0x19);
        DropWeapon();
    }
}

void ShadowWeapon::UnkSlot12() {
    m_flags.Reset(0);
    m_owner->field_0xA8.Reset(0x19);
    ReleaseWeapon();
}

void ShadowWeapon::UnkSlot13() {
    if (m_weapon) {
        m_weapon->fn_8005CF38();
    }
}

void ShadowWeapon::UnkSlot14() {
    if (m_weapon) {
        m_weapon->fn_8005CF64();
    }
}

bool ShadowWeapon::UnkSlot15() {
    return true;
}

bool ShadowWeapon::UnkSlot16() {
    return m_flags.Test(2);
}

bool ShadowWeapon::UnkSlot17() {
    return m_flags.Test(3);
}

bool ShadowWeapon::UnkSlot18() {
    return m_flags.Test(4);
}

void ShadowWeapon::DropWeapon() {
    if (m_weapon) {
        Fn8040Vector3 position;
        Fn8040Vector3 velocity;
        UnkRotation3 rotation;
        rotation.x = 0.0f;
        rotation.y = 0.0f;
        rotation.z = 0.0f;
        m_weapon->fn_8005CF90(&position, &rotation);

        if (fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x10)) {
            velocity = Fn8040Vector3(-8.0f, 20.0f, 15.0f);
        } else {
            velocity = Fn8040Vector3(0.0f, 20.0f, 10.0f);
        }
        velocity = fn_80079628(m_owner.get(), velocity);

        Fn8040Vector3 forward(fn_80079698(m_owner.get()));
        Fn8040Vector3 origin(m_owner->m_position);
        Fn8040Vector3 toWeapon(fn_8040CD74(&position, &origin));
        AddVector(&origin, fn_80093230(&forward, Dot(toWeapon, forward)));
        fn_80221B08(origin, position, rotation, velocity, m_weapon->GetField0x14(), GetAmmo());

        if (GetAmmo() == 0 && fn_8040EE90() <= 0.2f) {
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x3025, 0, 0);
        }
        m_owner->field_0x98 = 0.5f;
        ReleaseWeapon();
    }
}

void ShadowWeapon::fn_8023ACA4() {
    if (!m_weapon || !m_weapon->fn_8005C0DC()) {
        if (m_owner->field_0x230) {
            m_owner->field_0x230->fn_800AA6C0(true);
        }
    }
}

void ShadowWeapon::fn_8023AC40() {
    if (!m_weapon || !m_weapon->fn_8005C0DC()) {
        if (m_owner->field_0x230) {
            m_owner->field_0x230->fn_800AA6C0(false);
        }
    }
}

int ShadowWeapon::GetAmmo() {
    UnkEntry_80178B5C *entry = fn_80178B5C(UnkManager_80079808::Instance(), m_owner->field_0x54);
    if (entry) {
        return fn_8016EF30(&entry->field_0x1C);
    }
    return 0;
}

void ShadowWeapon::SetAmmo(int ammo) {
    UnkEntry_80178B5C *entry = fn_80178B5C(UnkManager_80079808::Instance(), m_owner->field_0x54);
    if (entry) {
        fn_8016EF74(&entry->field_0x1C, ammo);
    }
}

void ShadowWeapon::AddAmmo(int amount) {
    UnkEntry_80178B5C *entry = fn_80178B5C(UnkManager_80079808::Instance(), m_owner->field_0x54);
    if (entry && (amount > 0 || !fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x3F))) {
        fn_8016EF38(&entry->field_0x1C, amount);
    }
}

bool ShadowWeapon::fn_8023AAB4() {
    if (fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x3F)) {
        return true;
    }
    UnkEntry_80178B5C *entry = fn_80178B5C(UnkManager_80079808::Instance(), m_owner->field_0x54);
    if (entry) {
        return fn_8016EF30(&entry->field_0x1C) > 0;
    }
    return false;
}

void ShadowWeapon::fn_8023AA28() {
    UnkMotionRecord_800AAB74 *record = m_owner->field_0x230->fn_800AA760(5);
    Fn8040Vector3 position(record->field_0x4);
    UnkRotation3 rotation = fn_8040F364(record->field_0x10, record->field_0x1C);
    m_weapon->fn_8005CFF0(&position, &rotation);
}

void ShadowWeapon::SetWeapon(const boost::shared_ptr<Weapon::WeaponBase> &weapon, int ammo) {
    m_weapon = weapon;
    if (m_weapon) {
        if (ammo < 0) {
            ammo = fn_8005B9AC(m_weapon->field_0x14);
        }
        SetAmmo(ammo);
    } else {
        SetAmmo(0);
    }
    m_flags.Reset(0);
    m_flags.Reset(2);

    if (m_weapon) {
        switch (m_weapon->GetField0x18()) {
        case 1:
        case 6:
            m_control = fn_8023BEDC(this, m_weapon);
            break;
        case 2:
            m_control = fn_8023B734(this, m_weapon);
            break;
        case 3:
            m_control = fn_8023D150(this, m_weapon);
            break;
        case 5:
            m_control = fn_8023D560(this, m_weapon);
            break;
        case 4:
            m_control = fn_8023D7D0(this, m_weapon);
            break;
        }

        if (m_weapon->fn_8005C0DC()) {
            m_owner->field_0x230->fn_800AA6C0(true);
        }
        UnkWeaponModel_800631FC *model = m_weapon->field_0x1C;
        if (model && m_owner->field_0x230) {
            fn_8006310C(model, m_owner->field_0x230->fn_800AA584());
        }
        m_owner->field_0x230->fn_8006C090(fn_8005B984(m_weapon->field_0x14));
        m_owner->field_0x230->fn_8006C09C(1, boost::bind(&ShadowWeapon::fn_8023A000, this, _1));
        m_gripOffset = m_weapon->fn_8005CEF8();
        m_gripAngle = 90.0f * fn_8005B92C(m_weapon->field_0x14);

        m_owner->field_0xA8.Set(0x1F);
        if (!fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x24)) {
            UnkEntry_80178B5C *entry =
                fn_80178B5C(UnkManager_80079808::Instance(), m_owner->field_0x54);
            if (entry) {
                fn_8016EEE8(entry, m_weapon->field_0x18);
                fn_8016EEE0(entry, m_weapon->field_0x14);
            }
        }
        if (m_owner->fn_80073A20()) {
            UnkSlot13();
        }
    }
}

void ShadowWeapon::fn_8023A248(int type, int ammo) {
    SetWeapon(fn_8005BBF4(m_owner->field_0x254->fn_800AADA4(1), type), ammo);
}

void ShadowWeapon::ReleaseWeapon() {
    if (m_weapon) {
        m_weapon.reset();
    }
    if (m_control) {
        delete m_control;
    }
    m_control = 0;

    if (m_owner->field_0x230) {
        m_owner->field_0x230->fn_8006C090(0);
        m_owner->field_0x230->fn_8006C098(1);
        m_owner->field_0x230->fn_800AA6C0(false);
    }
    m_owner->field_0xA8.Reset(0x1F);

    UnkEntry_80178B5C *entry = fn_80178B5C(UnkManager_80079808::Instance(), m_owner->field_0x54);
    if (entry) {
        fn_8016EEE8(entry, 0);
        fn_8016EEE0(entry, 0);
    }
}

void ShadowWeapon::fn_8023A000(IKEventArgs &args) {
    Fn8040Matrix34 matrix;
    fn_80016370(&matrix, args.field_0x0->matrix);

    float angle = m_gripAngle * (lbl_805FAD38 / 180.0f);
    Fn8040Vector3 position;
    position = fn_8040D0AC(m_gripOffset, angle + m_owner->field_0x24C->fn_80206AD4());
    position = m_owner->field_0x24C->UnkSlot9(position);
    position += m_owner->field_0x24C->UnkSlot9(m_recoil);
    position += fn_8040FB08(&matrix);
    *args.field_0x4 = position;
}

} // namespace Shadow
} // namespace Player

void *fn_80239FB0(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player) {
    return new Player::Shadow::ShadowWeapon(parent, player);
}
