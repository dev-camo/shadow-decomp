/* GunBeetle, the GUN_BEETLE enemy (class names from RTTI); file name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 * Work in progress: only part of the file is decompiled. */
#include "Game/GunBeetle.h"
#include "Game/EnemyCtrlFunc.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/fn_801A35AC.h"
#include "Game/CharaColliAttack.h"
#include "Game/EffectElement.h"
#include "Game/fn_80209B58.h"
#include "Game/UnkSoundManager_80053164.h"

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;

/* Muzzle offsets and EnemyWeapon types, indexed by the WeaponType parameter (0 = no EnemyWeapon). */
const float GunBeetleGunMuzzleParams[5][3] = {
    {0.0f, -3.0f, 0.15f}, {0.6f, -2.3f, 1.5f}, {0.0f, 0.0f, 5.0f},
    {0.0f, 0.0f, 0.15f},  {0.0f, 0.0f, 0.0f},
};
const int GunBeetleGunWeaponIds[5] = {3, 19, 0, 2, 0};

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

/* Model frames per BodyType. */
const Unk801A35ACEntry lbl_804C9CE8[2][2] = {
    {{3, -1}, {4, 2000}},
    {{5, -1}, {6, 2000}},
};

UnkGunBeetleGun_80194C84 *fn_80194C84(const boost::weak_ptr<CharInfo> &owner, int weaponType) {
    return new UnkGunBeetleGun_80194C84(owner, weaponType);
}

UnkParams_80145B58::UnkParams_80145B58(const Fn8040Vector3 &vector0, const Fn8040Vector3 &vector1,
                                       float arg2, bool arg3)
    : field_0x0(vector0), field_0xC(vector1), field_0x18(arg2), field_0x1C(4.0f), field_0x20(arg3) {
}

void UnkGunBeetleGun_80194C84::fn_80194A08(float dt) {
    static Fn8040Matrix34 matrix;
    if (m_muzzleFrame != NULL) {
        fn_8040B6F8(&matrix);
        fn_8040B52C(&matrix, m_muzzleOffset[0], m_muzzleOffset[1], 0.0f);
        fn_8040BAC4(&matrix, *m_muzzleFrame);
        if (m_weapon != NULL) {
            m_weapon->fn_801AB710(&matrix);
            m_weapon->fn_801AB4F4(dt);
        }
    }
    switch (m_state) {
    case 0:
        if (m_enabled) {
            m_timer = 0.5f;
            m_state = 1;
        }
        break;
    case 1:
        if (!m_enabled) {
            m_state = 0;
        }
        if ((m_timer -= dt) < 0.0f) {
            m_timer = 0.0f;
            m_state = 2;
        }
        break;
    case 2:
        if (!m_enabled) {
            m_state = 0;
        }
        if ((m_timer -= dt) < 0.0f) {
            m_timer = m_muzzleOffset[2];
            EnemyWeapon *weapon = m_weapon;
            if (weapon != NULL) {
                weapon->field_0x0 = 0;
                weapon->fn_801AB3F0();
            } else {
                UnkParams_80145B58 params(fn_800496F8(&matrix), lbl_805E07A0, field_0x18, false);
                params.field_0x0 = fn_800496F8(&matrix);
                fn_80209B58(fn_801EB304(fn_8001C4F8(), 14), 0, &params);
                fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6037,
                            &params.field_0x0, 0, 1);
            }
        }
        break;
    }
}

UnkGunBeetleSetData_801949C0::UnkGunBeetleSetData_801949C0()
    : bodyType(0), weaponType(0), sparkDischarge(2.0f), sparkWait(2.0f) {}

GunBeetleBase::GunBeetleBase() : FlyerCommonBase(1), m_gun(NULL) {
    m_enemy = this;
    fn_8019B4BC(&lbl_805F5470);
    m_status->fn_8017B788(0);
    m_sparkState = 0;
    m_sparkTimer = 0.0f;
}

GunBeetleBase::~GunBeetleBase() {
    if (m_gun != NULL) {
        delete m_gun;
        m_gun = NULL;
    }
    boost::shared_ptr<EffectElement> effect(field_0x35C.lock());
    if (effect) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
    if (field_0x36C.field_0x0 != 0) {
        field_0x36C.fn_801D455C();
    }
    if (m_sparkSound.field_0x0 != 0) {
        m_sparkSound.fn_801D455C();
    }
}

void GunBeetleBase::fn_801A8020(AttackCallbackParam *param) {
    if (m_sparkState == 2 && !param->field_0x0.expired()) {
        u32 flag = param->field_0x0.lock()->field_0x40 & 0x10;
        if (flag == 0) {
            return;
        }
    }
    EnemyStatusCommon::fn_801A8020(param);
}

int GunBeetleBase::fn_80191A58() {
    int motion = 0x52;
    if (m_setData.bodyType == 0) {
        motion = 0x51;
    }
    return motion;
}

void GunBeetleBase::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    if (m_gun != NULL) {
        if (GunBeetleGunWeaponIds[m_setData.weaponType] != 0) {
            Fn8040Vector3 offset(0.0f, 0.0f, 5.0f);
            Fn8040Vector3 direction(fn_8040D0AC(offset, fn_8017C684(this)->y));
            if (m_gun->m_weapon != NULL) {
                m_gun->m_weapon->fn_801AA8A0(direction);
            }
        }
        delete m_gun;
        m_gun = NULL;
    }
}

void GunBeetleBase::fn_801919C0() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = Enemy::field_0x24;
    unsigned int resourceId = resources->GetPackId(key, 9);
    u32 resourceValue = resources->GetMotionId(key, 12);
    EnemyDispCommon::field_0x14 = fn_802CDB08(
        key, Unk801A35ACDescriptor(lbl_804C9CE8[m_setData.bodyType], 2), resourceId, resourceValue);
}

void GunBeetleBase::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    if (m_setData.weaponType != 4) {
        m_gun = fn_80194C84(boost::weak_ptr<CharInfo>(fn_8017D014(this)), m_setData.weaponType);
        if (m_setData.weaponType == 2) {
            m_gun->field_0x18 = m_setData.sparkDischarge;
        }
    }
}

float GunBeetleBase::fn_80194484() {
    return field_0xEC;
}

void GunBeetleBase::fn_8019B3A8(float dt) {
    EnemyDispCommon::fn_8019B3A8(dt);
    if (m_gun != NULL) {
        m_gun->m_muzzleFrame = m_enemy->m_display->fn_8019448C(3000);
        float scale = fn_80194484();
        if (m_gun->m_weapon != NULL) {
            m_gun->m_weapon->fn_801AA8E4(scale);
        }
        m_gun->fn_80194A08(dt);
    }
    if (field_0x36C.field_0x0 == 0) {
        field_0x36C = fn_8019A908(this, 0x6036, true);
    }
    if (m_setData.actionType == 1) {
        switch (m_sparkState) {
        case 0:
            m_sparkTimer = m_setData.sparkWait;
            m_sparkState = 1;
        case 1:
            if ((m_sparkTimer -= dt) < 0.0f) {
                m_sparkState = 2;
                m_sparkTimer = m_setData.sparkDischarge;
                m_enemy->m_status->fn_8017B790(4);
                Fn8040Matrix34 *frame = fn_8019448C(1000);
                field_0x35C = fn_801A1E48(frame, 0x7E);
                if (boost::shared_ptr<EffectElement> effect = field_0x35C.lock()) {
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
                if (boost::shared_ptr<EffectElement> effect = field_0x35C.lock()) {
                    effect->SetMatrixSource(NULL);
                    effect->RequestStop();
                }
                field_0x35C.reset();
                if (m_sparkSound.field_0x0 != 0) {
                    m_sparkSound.fn_801D455C();
                }
            }
            break;
        }
    }
}

void GunBeetleBase::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    int bodyType = m_setData.bodyType;
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
    if (m_gun != NULL) {
        delete m_gun;
        m_gun = NULL;
    }
    if (m_setData.weaponType != 4) {
        m_gun = fn_80194C84(boost::weak_ptr<CharInfo>(fn_8017D014(this)), m_setData.weaponType);
        if (m_setData.weaponType == 2) {
            m_gun->field_0x18 = m_setData.sparkDischarge;
        }
    }
    if (m_setData.bodyType != bodyType) {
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
        if (m_gun != NULL && m_gun->m_weapon != NULL) {
            m_gun->m_weapon->fn_801AA830();
        }
    } else {
        if (m_gun != NULL && m_gun->m_weapon != NULL) {
            m_gun->m_weapon->fn_801AA868();
        }
    }
}

void GunBeetleBase::fn_80183AD4() {
    if (m_gun != NULL) {
        m_gun->m_enabled = true;
    }
}

void GunBeetleBase::fn_80183A58() {
    if (m_gun != NULL) {
        m_gun->m_enabled = false;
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

int GunBeetleBase::fn_8019B4D0() {
    return 2;
}

int GunBeetleBase::fn_80180C58() {
    return 2;
}

/* Label callback of the parameter table's entries: returns an empty label. */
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
    resources->Register(8, new ResourceOneFile("enemy/GunBeetleData.one", false));
}

extern "C" void fn_80193A78() {
    UnkResourceManager_800122D4::Instance()->Remove(8);
}

void GunBeetle::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new GunBeetle(fn_801EB304(fn_8001C4F8(), 14), owner);
}

bool GunBeetleBase::fn_80183AC4() {
    return m_setData.actionType == 2;
}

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
