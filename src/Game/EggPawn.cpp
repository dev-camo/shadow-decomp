/* EggPawn, the EGG_PAWN enemy, and its base EggPawnBase (class names from RTTI); original filename
 * unknown. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
/* The unit's .rodata starts with the zero templates of ToRwV3d.h and of EffectLauncher.h, which
 * includes it (0x28 bytes at USA (GUPE8P) 0x804C60A0), and the type names that
 * CharaColliBaseCharInfo.h and TNumEdit.h produce, in that order (0x804C60C8-0x804C616C); its
 * .data starts with their RTTI base lists (0x8052BF00-0x8052BF30) and its .sdata with the RTTI
 * records of CharaColliBase and TNumEdit. Matching workaround: nothing in this file uses the three
 * headers; their stand-in inline functions (see TNumEdit.h) emit that data. Revisit when the
 * original inline functions or their real callers are recovered. */
#include "Game/EffectLauncher.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/EggPawn.h"
#include "Game/EnemyRender.h"
#include "Game/CharaColliAttack.h"
#include "Game/EnemyShield.h"
#include "Game/EnemyWeapon.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/SharedConstants.h"
#include "Game/fn_80169BB0.h"
#include "Game/ResourceManager.h"
#include "Game/EnemyManager.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include <cmath>
#include <cstdio>
#include <cstring>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). */
const UnkEnemyParaEntry_800C9178 lbl_805F4ED8[1] = {
    {8, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4EE0[1] = {
    {9, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4EE8[1] = {
    {11, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4EF0[1] = {
    {10, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4EF8[1] = {
    {23, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804C616C[2] = {
    {3, -1, -1, 30, 2},
    {13, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F00[1] = {
    {14, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F08[1] = {
    {15, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F10[1] = {
    {17, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F18[1] = {
    {16, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804C617C[2] = {
    {4, 60, 60, 10, 0},
    {4, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C618C[2] = {
    {5, 60, 60, 10, 0},
    {5, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F20[1] = {
    {18, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F28[1] = {
    {19, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F30[1] = {
    {24, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C619C[2] = {
    {21, -1, -1, 10, 0},
    {21, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F38[1] = {
    {14, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804C61AC[4] = {
    {1, -1, 14, 0, 0},
    {1, 14, 15, 0, 2},
    {1, 15, -1, 0, 0},
    {6, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C61CC[4] = {
    {2, -1, 14, 0, 0},
    {2, 14, 15, 0, 2},
    {2, 15, -1, 0, 0},
    {7, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C61EC[3] = {
    {1, -1, 14, 0, 0},
    {1, 14, 15, 0, 2},
    {1, 15, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C6204[3] = {
    {2, -1, 14, 0, 0},
    {2, 14, 15, 0, 2},
    {2, 15, -1, 0, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804C621C[21] = {
    {lbl_805F4ED8, 1, -3}, {lbl_805F4EE0, 1, -3}, {lbl_805F4EE8, 1, -3}, {lbl_805F4EF0, 1, -3},
    {lbl_805F4EF8, 1, -3}, {lbl_804C616C, 2, -3}, {lbl_805F4F00, 1, -3}, {lbl_805F4F08, 1, -3},
    {lbl_805F4F10, 1, -3}, {lbl_805F4F18, 1, -3}, {lbl_804C617C, 2, -3}, {lbl_804C618C, 2, -3},
    {lbl_805F4F20, 1, -3}, {lbl_805F4F28, 1, -3}, {lbl_805F4F30, 1, -3}, {lbl_804C619C, 2, -3},
    {lbl_805F4F38, 1, -3}, {lbl_804C61AC, 4, -3}, {lbl_804C61CC, 4, -3}, {lbl_804C61EC, 3, -3},
    {lbl_804C6204, 3, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F4F40 = {lbl_804C621C, 21};

/* The model part of the enemy (fn_801919C0) and of its shield (fn_8017D22C). */
const Unk801A35ACEntry lbl_805F4F48[1] = {
    {4, -1},
};
const Unk801A35ACEntry lbl_805F4F4C[1] = {
    {3, -1},
};

/* The weapon kind passed to EnemyWeapon's constructor for each weapon type. */
const Weapon::Kind::Id lbl_804C62C4[4] = {Weapon::Kind::None, Weapon::Kind::EggGun,
                                          Weapon::Kind::EggBazooka, Weapon::Kind::EggSpear};

const char *EggPawn::s_name = "EggPawn";

EggPawnBase::EggPawnBase() : EnemyWalker(ENEMY_EGG_PAWN), field_0x2E0(0) {
    SetEnemy(this);
    fn_8019B4BC(&lbl_805F4F40);
    field_0x270 = false;
    field_0x2EC = 0.0f;
    field_0x2F0 = false;
    field_0x2F1 = false;
}

EggPawnBase::~EggPawnBase() {
    if (!field_0x2E4.expired()) {
        field_0x2E4.lock()->fn_801A7478();
        field_0x2E4.reset();
    }
    if (field_0x2E0 != 0) {
        delete field_0x2E0;
        field_0x2E0 = 0;
    }
}

ScoreId EggPawnBase::GetScoreId() {
    if (IsEggSpecificStage()) {
        return m_setData.haveShield != 0 ? SCORE_EGG_PAWN_SHIELD_SPECIFIC : SCORE_EGG_PAWN_SPECIFIC;
    }
    return m_setData.haveShield != 0 ? SCORE_EGG_PAWN_SHIELD : SCORE_EGG_PAWN;
}

void EggPawnBase::fn_8019B360(SetAdapter *owner) {
    TEnemySetBase::fn_8019B360(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    if (m_setData.appearType != 0) {
        fn_8017C690(this)->x += m_setData.offsetPosX;
        fn_8017C690(this)->y += m_setData.offsetPosY;
        fn_8017C690(this)->z += m_setData.offsetPosZ;
    }
    if (m_setData.haveShield != 0) {
        field_0x270 = true;
    }
    if (m_setData.appearType == 2) {
        field_0x2EC = 1.0f;
    }
}

void EggPawnBase::fn_801919C0() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, 5);
    u32 motionId = resources->GetMotionId(key, 7);
    EnemyDispCommon::field_0x14 =
        EnemyRender::Create(key, Unk801A35ACDescriptor(lbl_805F4F48, 1), boneId, motionId);
}

boost::weak_ptr<EnemyShield> EggPawnBase::fn_8017D22C() {
    boost::weak_ptr<EnemyShield> shield =
        fn_801A752C(this, Unk801A35ACDescriptor(lbl_805F4F4C, 1), 0xD4A);
    return shield;
}

void EggPawnBase::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    if (!field_0x2E4.expired()) {
        field_0x2E4.lock()->fn_801A74C4();
        field_0x2E4.reset();
    }
    if (field_0x2E0 != 0) {
        float yaw = fn_8017C684(this)->y;
        if (m_enemy->m_status->GetDamageDirection() == DAMAGE_BACK) {
            yaw = -yaw;
        }
        Vector3 offset = RotateY(Vector3(0.0f, 20.0f, 10.0f), yaw);
        field_0x2E0->fn_801AA8A0(offset);
        delete field_0x2E0;
        field_0x2E0 = 0;
        m_setData.weaponType = 0;
    }
}

void EggPawnBase::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    if (field_0x2E4.expired() && field_0x270) {
        field_0x2E4 = fn_8017D22C();
    }
    if (field_0x2E0 == 0 && fn_8017C8BC() != 0) {
        field_0x2E0 = new EnemyWeapon(boost::weak_ptr<CharInfo>(fn_8017D014(this)),
                                      lbl_804C62C4[fn_8017C8BC()]);
    }
    m_control->fn_8017C680();
}

void EggPawnBase::fn_8019B3A8(float dt) {
    EnemyWalkerCommon::fn_8019B3A8(dt);
    if (field_0x2E0 != 0) {
        field_0x2E0->fn_801AB650(m_enemy->m_display->fn_8017CC74()->fn_801A46E4(0xD49));
        field_0x2E0->fn_801AA8E4(field_0xEC);
        field_0x2E0->fn_801AB4F4(dt);
    }
    if (field_0x2F1) {
        if (!fn_8017CC40()) {
            fn_8019AA40(this, 0x601A, true);
        }
        fn_8017CBAC();
    }
    field_0x2F1 = false;
}

bool EggPawnBase::fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {
    if (EnemyDispCommon::fn_8019B40C(event)) {
        return true;
    }
    switch (event->field_0x0) {
    case 12:
        fn_8034DE08(10, fn_8017C690(this), -2);
        fn_8019AA40(this, 0x6017, true);
        return true;
    case 11:
        fn_8019A9DC(this, 0x6018, true);
        fn_8017CA2C();
        return true;
    case 34:
        field_0x2F1 = true;
        break;
    case 35:
        fn_8019AA40(this, 0x601B, true);
        break;
    }
    return false;
}

void EggPawnBase::fn_8019B408(EnemyMotionEventArg &event) {
    EnemyDispCommon::fn_8019B408(event);
    EnemyWeapon *weapon = field_0x2E0;
    if (weapon != 0 && event.field_0x0 == 0x5000 &&
        static_cast<const int *>(event.field_0x4)[0] == 2) {
        weapon->field_0x0 = 0;
        weapon->fn_801AB3F0();
    }
}

int EggPawnBase::fn_8017C8C4() {
    return m_setData.appearType;
}

int EggPawnBase::fn_8017C8BC() {
    return m_setData.weaponType;
}

bool EggPawnBase::fn_8017C8B4() {
    return field_0x270;
}

int EggPawnBase::fn_8017E14C() const {
    if (m_setData.weaponType == 1 || m_setData.weaponType == 2) {
        if (field_0x270) {
            return 9;
        }
        return 7;
    }
    return field_0x270 ? 8 : 6;
}

int EggPawnBase::fn_8017EE98() {
    if (m_setData.weaponType == 1 || m_setData.weaponType == 2) {
        if (field_0x270) {
            return 3;
        }
        return 1;
    }
    return field_0x270 ? 2 : 0;
}

int EggPawnBase::fn_8019B4C8() {
    return 5;
}

int EggPawnBase::fn_8018019C() const {
    return fn_8017E14C();
}

int EggPawnBase::fn_8017FA78() {
    if (m_setData.weaponType == 1 || m_setData.weaponType == 2) {
        if (field_0x270) {
            return 11;
        }
        return 10;
    }
    if (m_setData.weaponType == 3) {
        return field_0x270 ? 13 : 12;
    }
    return 6;
}

int EggPawnBase::fn_8019B4D0() const {
    return m_status->GetDamageDirection() == DAMAGE_FRONT ? 17 : 18;
}

int EggPawnBase::fn_80180C58() const {
    return m_status->GetDamageDirection() == DAMAGE_FRONT ? 19 : 20;
}

int EggPawnBase::fn_8019B4D8() {
    return 15;
}

int EggPawnBase::GetDashMotion() const {
    return 4;
}

float EggPawnBase::fn_80181F04() const {
    if (fn_8017B6F8() == GetDashMotion()) {
        return 2.0f * EnemyParamCommon::fn_80181F04();
    }
    return EnemyParamCommon::fn_80181F04();
}

Vector3 *fn_8017C690(Enemy *enemy) {
    return &enemy->m_charInfo->m_position;
}

Angle3 *fn_8017C684(Enemy *enemy) {
    return &enemy->m_charInfo->m_rotation;
}

void EggPawnBase::fn_8019B35C(SetAdapter *owner) {
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
}

float EggPawnBase::GetWaitActMoveSpeedRatio(WaitActPointIndex index) {
    return WaitActParam<UnkEggPawnSetData_8017D620>::GetMoveSpeedRatio(m_setData, index);
}

int EggPawnBase::GetWaitActType(WaitActPointIndex index) {
    return WaitActParam<UnkEggPawnSetData_8017D620>::GetActionType(m_setData, index);
}

float EggPawnBase::GetWaitActTime(WaitActPointIndex index) {
    return WaitActParam<UnkEggPawnSetData_8017D620>::GetActionTime(m_setData, index);
}

Vector3 EggPawnBase::GetWaitActPosition(WaitActPointIndex index) const {
    Vector3 position;
    switch (index) {
    case WAIT_ACT_POS0:
        position = GetHomePosition();
        break;
    case WAIT_ACT_POS1:
        position = GetHomePosition();
        position.x += m_setData.pos1.x;
        position.z += m_setData.pos1.z;
        break;
    case WAIT_ACT_POS2:
        position = GetHomePosition();
        position.x += m_setData.pos2.x;
        position.z += m_setData.pos2.z;
        break;
    case WAIT_ACT_RANDOM_POS:
        fn_8019B000(this, &position, GetRandomMoveRange());
        break;
    }
    return position;
}

float EggPawnBase::GetRandomMoveRange() const {
    return m_setData.pos1.actionTime;
}

int EggPawnBase::GetWaitActMotion(WaitActPointIndex index) {
    switch (GetWaitActType(index)) {
    case 0:
        return fn_8017E14C();
    case 1:
        return fn_8017FA78();
    case 2:
        return fn_8017E14C();
    }
    return fn_8017E14C();
}

WaitActMoveType EggPawnBase::GetWaitActMoveType() {
    return static_cast<WaitActMoveType>(m_setData.waitActMoveType);
}

void EggPawnBase::fn_801A7FA0() {
    if (m_setData.appearType != 0 || m_setData.appearType == 2) {
        if (!m_enemy->IsInBoundary(*m_control->fn_8017C3C8())) {
            if (field_0x2E0 != 0) {
                field_0x2E0->fn_801AA830();
            }
            m_enemy->m_status->fn_8017B710(0);
            m_enemy->m_status->fn_8017B718(1);
            return;
        }
        if ((field_0x2EC -= fn_8017C3B0(this)) >= 0.0f) {
            if (!field_0x2F0) {
                field_0x2F0 = true;
                fn_801812C8();
            }
            if (field_0x2E0 != 0) {
                field_0x2E0->fn_801AA830();
            }
            m_enemy->m_status->fn_8017B710(0);
            m_enemy->m_status->fn_8017B718(1);
            return;
        }
    }
    if (field_0x2E0 != 0) {
        field_0x2E0->fn_801AA868();
    }
    m_status->fn_8017B718(0);
    m_status->fn_8017B710(1);
}

void EggPawnBase::fn_801A8020(AttackCallbackParam *param) {
    boost::shared_ptr<CharaColliAttack> attack(param->m_attacker);
    if (!field_0x2E4.expired() && attack) {
        if (attack->m_kindFlags & ATTACK_KIND_BULLET) {
            if (std::fabs(fn_8019B184(m_enemy, &param->m_direction)) < 0.5f * g_pi) {
                param->m_result = ATTACK_RESULT_BLOCKED;
                fn_8017B83C()->Set(5);
                fn_8019AA40(this, 0x6074, true);
                return;
            }
        }
        if (!(attack->m_kindFlags & ATTACK_KIND_DASH)) {
            field_0x2E4.lock()->fn_801A7508(param);
            param->m_result = ATTACK_RESULT_DAMAGED;
            if (field_0x2E4.lock()->fn_801A74E8()) {
                fn_8019AA40(this, 0x6075, true);
                m_knockbackPending = true;
                field_0x2E4.reset();
                field_0x270 = false;
            } else {
                fn_8019AA40(this, 0x6074, true);
                fn_8017B83C()->Set(5);
            }
        }
    }
    EnemyStatusCommon::fn_801A8020(param);
}

EggPawn::EggPawn(Task *parent, SetAdapter *owner)
    : EnemyTemplate<EggPawnBase, EggPawnAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

EggPawn::~EggPawn() {}

extern "C" void fn_8017BA5C() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_EGG_PAWN, new ResourceOneFile("enemy/EggPawnData.one", false));
}

extern "C" void fn_8017BA34() {
    ResourceManager::Instance()->Remove(RESOURCE_EGG_PAWN);
}

void EggPawn::Create(SetAdapter *owner) {
    new EggPawn(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

static const char *s_appearTypeLabels[4] = {
    "AppearType : WAIT_ACT",
    "AppearType : OFFSET",
    "AppearType : WARP",
    "AppearType : DASH",
};

static const char *s_weaponLabels[4] = {
    "Weapon : NONE",
    "Weapon : AUTORIFLE",
    "Weapon : BAZOOKA",
    "Weapon : LANCE",
};

static const char *s_actionTypeLabels[3] = {
    "ActionType : NONE",
    "ActionType : ATTACK",
    "ActionType : HIDE",
};

/* The label that GetEggPawnParamLabel returns for the entries it does not name itself. */
static char s_label[0x80];

/* Label callback of the WeaponType to Pos2_MoveSpeedRatio entries (name inferred): labels for the
 * WeaponType and AppearType values (recording the appear type), the entry names of the OffsetPos
 * entries unless the appear type is WAIT_ACT, and otherwise WaitActParam's label for the entry. */
const char *GetEggPawnParamLabel(GadgetParamCursor *cursor) {
    static int s_appearType = 0;
    strcpy(s_label, WaitActParam<UnkEggPawnSetData_8017D620>::GetLabel(cursor, s_actionTypeLabels));
    switch (cursor->m_index) {
    case 9:
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 8:
        return s_weaponLabels[cursor->m_value];
    case 10:
    case 11:
    case 12:
        if (s_appearType != 0) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    }
    return s_label;
}

GadgetParamInfo lbl_8052BF5C[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "HaveShield", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "WeaponType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINT32, "WaitActMoveType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos0_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINT32, "Pos0_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos0_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos1_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos1_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos1_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINT32, "Pos1_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos1_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos2_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos2_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos2_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINT32, "Pos2_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos2_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_8052C3BC = {
    "EGG_PAWN", fn_8017BA5C, fn_8017BA34, EggPawn::Create, 0, 0, 0x79, 2, 0, 5, lbl_8052BF5C,
};
