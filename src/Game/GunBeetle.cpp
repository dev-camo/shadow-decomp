/* GunBeetle, the GUN_BEETLE enemy, and its base GunBeetleBase (class names from RTTI); original
 * filename unknown. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/GunBeetle.h"
#include "Game/EnemyWeapon.h"
#include "Game/CharaColliAttack.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_80209B58.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkTaskManager_8001C4F8.h"

/* Weapon mounts and firing intervals, and the EnemyWeapon kind, by WeaponType (0-4). A kind of 0
 * means no weapon object. Type 2 is the spark type: its record holds the spark time. Type 4 gets
 * no weapon record at all (setup and reset skip it). */
static const UnkGunBeetleWeaponType_804C9C70 s_weaponTypes[5] = {
    {0.0f, -3.0f, 0.15f}, {0.6f, -2.3f, 1.5f}, {0.0f, 0.0f, 5.0f},
    {0.0f, 0.0f, 0.15f},  {0.0f, 0.0f, 0.0f},
};
static const int s_weaponKinds[5] = {3, 19, 0, 2, 0};

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). */
const UnkEnemyParaEntry_800C9178 lbl_804C9CC0[2] = {
    {2, -1, -1, 30, 0},
    {2, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5460[1] = {
    {2, -1, -1, 90, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5468[1] = {
    {1, -1, -1, 0, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804C9CD0[3] = {
    {lbl_804C9CC0, 2, -3},
    {lbl_805F5460, 1, -3},
    {lbl_805F5468, 1, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F5470 = {lbl_804C9CD0, 3};

/* Display parts by BodyType (TYPE_A, TYPE_B). */
const Unk801A35ACEntry lbl_804C9CE8[2][2] = {
    {{3, -1}, {4, 2000}},
    {{5, -1}, {6, 2000}},
};

extern "C" const char *fn_80193DF8(UnkParamCursor_800CBC20 *cursor);
extern "C" void fn_80193AA0();
extern "C" void fn_80193A78();

GadgetParamInfo lbl_80535D58[] = {
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_80193DF8, 0},
    {1, "ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_80193DF8, 0},
    {1, "", 0, 0, 8, 0.0f, 0.0f, 0.0f, fn_80193DF8, 0},
    {4, "FloatWidth", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_80193DF8, 0},
    {4, "AttackStart", 0, 0, 0, 0.4f, 0.0f, 1.0f, fn_80193DF8, 0},
    {4, "AttackEnd", 0, 0, 0, 0.6f, 0.0f, 1.0f, fn_80193DF8, 0},
    {1, "PathMirror", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "BodyType", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "WeaponType", 0, 0, 4, 0.0f, 0.0f, 0.0f, fn_80193DF8, 0},
    {4, "SparkDischarge", 0, 0, 0, 2.0f, 0.0f, 65536.0f, fn_80193DF8, 0},
    {4, "SparkWait", 0, 0, 0, 2.0f, 0.0f, 65536.0f, fn_80193DF8, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

GadgetTypeInfo lbl_80536050 = {
    "GUN_BEETLE", fn_80193AA0, fn_80193A78, GunBeetle::Create, 0, 0, 0x65, 2, 0, 5, lbl_80535D58,
};

const char *GunBeetle::s_name = "GunBeetle";

UnkGunBeetleWeapon_80194C84 *
UnkGunBeetleWeapon_80194C84::Create(const boost::weak_ptr<CharInfo> &owner, int weaponType) {
    UnkGunBeetleWeapon_80194C84 *record = new UnkGunBeetleWeapon_80194C84;
    if (record != 0) {
        record->m_type = &s_weaponTypes[weaponType];
        record->m_state = 0;
        if (s_weaponKinds[weaponType] != 0) {
            record->m_weapon = new EnemyWeapon(owner, s_weaponKinds[weaponType]);
        } else {
            record->m_weapon = 0;
        }
        record->m_frame = 0;
        record->m_firing = false;
        record->m_timer = 0.0f;
        record->m_sparkTime = 0.0f;
    }
    return record;
}

UnkParams_80145B58::UnkParams_80145B58(const Fn8040Vector3 &vector0, const Fn8040Vector3 &vector1,
                                       float arg2, bool arg3)
    : field_0x0(vector0), field_0xC(vector1), field_0x18(arg2), field_0x1C(4.0f), field_0x20(arg3) {
}

void UnkGunBeetleWeapon_80194C84::Update(float dt) {
    static Fn8040Matrix34 s_matrix;
    if (m_frame != 0) {
        fn_8040B6F8(&s_matrix);
        fn_8040B52C(&s_matrix, m_type->offsetX, m_type->offsetY, 0.0f);
        fn_8040BAC4(&s_matrix, *m_frame);
        if (m_weapon != 0) {
            m_weapon->fn_801AB710(&s_matrix);
            m_weapon->fn_801AB4F4(dt);
        }
    }
    switch (m_state) {
    case 0:
        if (m_firing) {
            m_timer = 0.5f;
            m_state = 1;
        }
        break;
    case 1:
        if (!m_firing) {
            m_state = 0;
        }
        if ((m_timer -= dt) < 0.0f) {
            m_timer = 0.0f;
            m_state = 2;
        }
        break;
    case 2:
        if (!m_firing) {
            m_state = 0;
        }
        if ((m_timer -= dt) < 0.0f) {
            m_timer = m_type->interval;
            EnemyWeapon *weapon = m_weapon;
            if (weapon != 0) {
                weapon->field_0x0 = 0;
                weapon->fn_801AB3F0();
            } else {
                UnkParams_80145B58 params(fn_800496F8(s_matrix), lbl_805E07A0, m_sparkTime, false);
                params.field_0x0 = fn_800496F8(s_matrix);
                fn_80209B58(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), 0, &params);
                fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6037,
                            &params.field_0x0, 0, 1);
            }
        }
        break;
    }
}

UnkGunBeetleSetData_801949C0::UnkGunBeetleSetData_801949C0()
    : bodyType(0), weaponType(0), sparkDischarge(2.0f), sparkWait(2.0f) {}

GunBeetleBase::GunBeetleBase() : FlyerCommonBase(ENEMY_GUN_BEETLE), m_weapon(0) {
    m_enemy = this;
    fn_8019B4BC(&lbl_805F5470);
    m_status->fn_8017B788(0);
    m_sparkState = 0;
    m_sparkTimer = 0.0f;
}

GunBeetleBase::~GunBeetleBase() {
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
    boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
    if (m_flySound.field_0x0 != 0) {
        m_flySound.fn_801D455C();
    }
    if (m_sparkSound.field_0x0 != 0) {
        m_sparkSound.fn_801D455C();
    }
}

/* While discharging, attacks without bit 4 of their flags are ignored. */
void GunBeetleBase::fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param) {
    if (m_sparkState == 2 && !param->field_0x0.expired()) {
        u32 bit4 = param->field_0x0.lock()->field_0x40 & 0x10;
        if (bit4 == 0) {
            return;
        }
    }
    EnemyStatusCommon::fn_801A8020(param);
}

int GunBeetleBase::fn_80191A58() {
    int kind = 0x52;
    if (m_setData.bodyType == 0) {
        kind = 0x51;
    }
    return kind;
}

/* Drops the weapon (with a push forward when the type has a weapon object) when the enemy is
 * destroyed. */
void GunBeetleBase::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    if (m_weapon != 0) {
        if (s_weaponKinds[m_setData.weaponType] != 0) {
            Fn8040Vector3 offset =
                fn_8040D0AC(Fn8040Vector3(0.0f, 0.0f, 5.0f), fn_8017C684(this)->y);
            if (m_weapon->m_weapon != 0) {
                m_weapon->m_weapon->fn_801AA8A0(offset);
            }
        }
        delete m_weapon;
        m_weapon = 0;
    }
}

void GunBeetleBase::fn_801919C0() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = m_resourceKey;
    unsigned int resourceId = resources->GetPackId(key, 9);
    u32 resourceValue = resources->GetMotionId(key, 12);
    EnemyDispCommon::field_0x14 = fn_802CDB08(
        key, Unk801A35ACDescriptor(lbl_804C9CE8[m_setData.bodyType], 2), resourceId, resourceValue);
}

/* Creates the weapon record as the reset does, for every WeaponType except 4. For the spark type
 * (2), Create's result is dereferenced without a null check, here and in the reset, as in the
 * original (an allocation failure would crash in both places). */
void GunBeetleBase::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    if (m_setData.weaponType != 4) {
        m_weapon = UnkGunBeetleWeapon_80194C84::Create(boost::weak_ptr<CharInfo>(fn_8017D014(this)),
                                                       m_setData.weaponType);
        if (m_setData.weaponType == 2) {
            m_weapon->m_sparkTime = m_setData.sparkDischarge;
        }
    }
}

/* Aims and runs the weapon, keeps the flying sound playing and, for ActionType 1, alternates
 * between waiting SparkWait seconds and discharging (effect 0x7E at frame 1000, sound 0x603A) for
 * SparkDischarge seconds. */
void GunBeetleBase::fn_8019B3A8(float dt) {
    EnemyDispCommon::fn_8019B3A8(dt);
    if (m_weapon != 0) {
        m_weapon->m_frame = m_enemy->m_display->fn_8019448C(0xBB8);
        m_weapon->SetAlpha(fn_80194484());
        m_weapon->Update(dt);
    }
    if (m_flySound.field_0x0 == 0) {
        m_flySound = fn_8019A908(this, 0x6036, true);
    }
    if (m_setData.actionType != 1) {
        return;
    }
    switch (m_sparkState) {
    case 0:
        m_sparkTimer = m_setData.sparkWait;
        m_sparkState = 1;
        // fall through: the first wait starts counting in the same frame
    case 1:
        if ((m_sparkTimer -= dt) < 0.0f) {
            m_sparkState = 2;
            m_sparkTimer = m_setData.sparkDischarge;
            m_enemy->m_status->fn_8017B790(4);
            Fn8040Matrix34 *frame = fn_8019448C(1000);
            m_effect = fn_801A1E48(frame, 0x7E);
            if (boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock()) {
                effect->ClearFlags(Effect::System::ELEMENT_FLAG_4);
            }
            if (m_sparkSound.field_0x0 == 0) {
                m_sparkSound = fn_8019A908(this, 0x603A, true);
            }
        }
        break;
    case 2:
        if ((m_sparkTimer -= dt) < 0.0f) {
            m_sparkState = 1;
            m_sparkTimer = m_setData.sparkWait;
            m_enemy->m_status->fn_8017B790(1);
            // The original clears the matrix source before RequestStop clears it again.
            if (boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock()) {
                effect->SetMatrixSource(0);
                effect->RequestStop();
            }
            m_effect.reset();
            if (m_sparkSound.field_0x0 != 0) {
                m_sparkSound.fn_801D455C();
            }
        }
        break;
    }
}

/* Rereads the placement, then recreates the weapon for the WeaponType and the display parts when
 * the BodyType changed. */
void GunBeetleBase::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    int previousBodyType = m_setData.bodyType;
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
    if (m_setData.weaponType != 4) {
        m_weapon = UnkGunBeetleWeapon_80194C84::Create(boost::weak_ptr<CharInfo>(fn_8017D014(this)),
                                                       m_setData.weaponType);
        if (m_setData.weaponType == 2) {
            m_weapon->m_sparkTime = m_setData.sparkDischarge;
        }
    }
    if (m_setData.bodyType != previousBodyType) {
        fn_801919C0();
    }
}

void GunBeetleBase::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &m_setData, sizeof(m_setData));
    fn_80193790(&m_setData);
}

void GunBeetleBase::fn_801A7FA0() {
    FlyerCommonBase::fn_801A7FA0();
    if (!fn_8017B720()) {
        if (m_weapon != 0 && m_weapon->m_weapon != 0) {
            m_weapon->m_weapon->fn_801AA830();
        }
    } else {
        if (m_weapon != 0 && m_weapon->m_weapon != 0) {
            m_weapon->m_weapon->fn_801AA868();
        }
    }
}

void GunBeetleBase::fn_80183AD4() {
    if (m_weapon != 0) {
        m_weapon->m_firing = true;
    }
}

void GunBeetleBase::fn_80183A58() {
    if (m_weapon != 0) {
        m_weapon->m_firing = false;
    }
}

float GunBeetleBase::fn_8019B4E8() const {
    if (m_setData.bodyType == 0) {
        return 2.0f;
    }
    return 4.0f;
}

int GunBeetleBase::fn_8017E14C() const {
    return 0;
}

int GunBeetleBase::fn_8017EE98() {
    return fn_8017E14C();
}

int GunBeetleBase::fn_8019B4C8() {
    return fn_8017E14C();
}

int GunBeetleBase::fn_8018019C() const {
    return 1;
}

int GunBeetleBase::fn_8017FA78() {
    return fn_8017E14C();
}

int GunBeetleBase::fn_8019B4D0() const {
    return 2;
}

int GunBeetleBase::fn_80180C58() const {
    return 2;
}

/* Label callback of the table's AppearType to AttackEnd, WeaponType, SparkDischarge and
 * SparkWait entries: returns an empty label. */
extern "C" const char *fn_80193DF8(UnkParamCursor_800CBC20 *cursor) {
    return "";
}

GunBeetle::GunBeetle(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : EnemyTemplate<GunBeetleBase, GunBeetleAI>(parent, owner) {
    m_enemy = this;
    m_name = s_name;
}

GunBeetle::~GunBeetle() {}

extern "C" void fn_80193AA0() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(RESOURCE_GUN_BEETLE, new ResourceOneFile("enemy/GunBeetleData.one", false));
}

extern "C" void fn_80193A78() {
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_GUN_BEETLE);
}

void GunBeetle::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new GunBeetle(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), owner);
}

bool GunBeetleBase::fn_80183AC4() {
    return m_setData.actionType == 2;
}
