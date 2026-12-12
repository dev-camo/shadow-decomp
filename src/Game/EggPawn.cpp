/* EggPawn, the EGG_PAWN enemy, and its base EggPawnBase (class names from RTTI); original filename
 * unknown. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
/* The unit's .rodata has the type names that CharaColliBaseCharInfo.h and TNumEdit.h produce, in
 * that order, after 0x28 zero bytes at its start (USA 0x804C60C8-0x804C616C); its .data starts
 * with their RTTI base lists (0x8052BF00-0x8052BF30) and its .sdata with the RTTI records of
 * CharaColliBase and TNumEdit. Matching workaround: the headers' stand-in inline functions (see
 * TNumEdit.h) emit that data; nothing else in this file uses the two headers. Revisit when the
 * original inline functions or their real callers are recovered. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/TNumEdit.h"
#include "Game/EggPawn.h"
#include "Game/CharaColliAttack.h"
#include "Game/EnemyShield.h"
#include "Game/EnemyWeapon.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/SharedConstants.h"
#include "Game/UnkObject_80169BB0.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_801A1FA0.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8040_vector_types.h"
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
const int lbl_804C62C4[4] = {0, 7, 17, 33};

const char *EggPawn::s_name = "EggPawn";

/* The labels of the WaitActMoveType entry's values. */
static const char *s_waitActMoveTypeLabels[4] = {
    "WaitActMoveType : STAND",
    "WaitActMoveType : LINEAR",
    "WaitActMoveType : TRIANGLE",
    "WaitActMoveType : RANDOM",
};
/* The label fn_8017D810 builds from an action type label. */
static char s_waitActLabel[0x80];

/* Label callback helper for the wait action entries, WaitActMoveType (13) to Pos2_MoveSpeedRatio
 * (26). WaitActMoveType's own label records its value; the other entries get labels for that
 * move type: RANDOM renames the position 0 entries and position 1's action time (Rand_...,
 * RandomMoveRange), LINEAR and TRIANGLE keep the names of the entries they use (position 2's only
 * for TRIANGLE), STAND names position 0's action time and type Stnd_..., and the entries a move
 * type does not use get an empty label. The action type entries' labels are built from
 * actionTypeLabels and the entry's value. */
extern "C" const char *fn_8017D810(UnkParamCursor_800CBC20 *cursor,
                                   const char *const *actionTypeLabels) {
    static int s_waitActMoveType = 0;
    switch (cursor->m_index) {
    case 13:
        s_waitActMoveType = cursor->m_value;
        return s_waitActMoveTypeLabels[cursor->m_value];
    case 14:
        if (s_waitActMoveType == 3) {
            return "Rand_ActionTime";
        }
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        return "Stnd_ActionTime";
    case 15:
        if (s_waitActMoveType == 3) {
            sprintf(s_waitActLabel, "Rand_%s", actionTypeLabels[cursor->m_value]);
        } else if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            sprintf(s_waitActLabel, "Pos0_%s", actionTypeLabels[cursor->m_value]);
        } else {
            sprintf(s_waitActLabel, "Stnd_%s", actionTypeLabels[cursor->m_value]);
        }
        return s_waitActLabel;
    case 16:
        if (s_waitActMoveType == 3) {
            return "Rand_MoveSpeedRatio";
        }
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return "Pos0_MoveSpeedRatio";
        }
        break;
    case 17:
    case 18:
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 19:
        if (s_waitActMoveType == 3) {
            return "RandomMoveRange";
        }
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 20:
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            sprintf(s_waitActLabel, "Pos1_%s", actionTypeLabels[cursor->m_value]);
            return s_waitActLabel;
        }
        break;
    case 21:
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 22:
    case 23:
    case 24:
    case 26:
        if (s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 25:
        if (s_waitActMoveType == 2) {
            sprintf(s_waitActLabel, "Pos2_%s", actionTypeLabels[cursor->m_value]);
            return s_waitActLabel;
        }
        break;
    }
    return "";
}

float UnkEggPawnSetData_8017D620::GetMoveSpeedRatio(int index) const {
    if (index == 1) {
        return pos1MoveSpeedRatio;
    }
    if (index == 2) {
        return pos2MoveSpeedRatio;
    }
    return pos0MoveSpeedRatio;
}

int UnkEggPawnSetData_8017D620::GetActionType(int index) const {
    if (index == 1) {
        return pos1ActionType;
    }
    if (index == 2) {
        return pos2ActionType;
    }
    return pos0ActionType;
}

float UnkEggPawnSetData_8017D620::GetActionTime(int index) const {
    if (index == 1) {
        return pos1ActionTime;
    }
    if (index == 2) {
        return pos2ActionTime;
    }
    return pos0ActionTime;
}

EggPawnBase::EggPawnBase() : EnemyWalker(12), field_0x2E0(0) {
    m_enemy = this;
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

int EggPawnBase::fn_80191A58() {
    int value;
    if (fn_801A2030()) {
        value = 0x69;
        if (m_setData.haveShield != 0) {
            value = 0x6A;
        }
    } else {
        value = 0x63;
        if (m_setData.haveShield != 0) {
            value = 0x64;
        }
    }
    return value;
}

void EggPawnBase::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &m_setData, sizeof(m_setData));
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
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = Enemy::field_0x24;
    unsigned int resourceId = resources->GetPackId(key, 5);
    u32 resourceValue = resources->GetMotionId(key, 7);
    Unk801A35ACDescriptor parts;
    parts.m_entries = lbl_805F4F48;
    parts.m_count = 1;
    EnemyDispCommon::field_0x14 = fn_802CDB08(key, &parts, resourceId, resourceValue);
}

boost::weak_ptr<EnemyShield> EggPawnBase::fn_8017D22C() {
    Unk801A35ACDescriptor parts;
    parts.m_entries = lbl_805F4F4C;
    parts.m_count = 1;
    boost::weak_ptr<EnemyShield> shield = fn_801A752C(this, &parts, 0xD4A);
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
        if (m_enemy->m_status->fn_8017B780() == 1) {
            yaw = -yaw;
        }
        Fn8040Vector3 offset = fn_8040D0AC(Fn8040Vector3(0.0f, 20.0f, 10.0f), yaw);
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
    if (field_0x2E0 == 0 && m_setData.weaponType != 0) {
        field_0x2E0 = new EnemyWeapon(boost::weak_ptr<CharInfo>(fn_8017D014(this)),
                                      lbl_804C62C4[m_setData.weaponType]);
    }
    m_control->fn_8017C680();
}

void EnemyWalkerCommon::fn_8019B3A8(float dt) {
    EnemyDispCommon::fn_8019B3A8(dt);
    if (!fn_8017B728() && field_0x268) {
        field_0x268->fn_80344528(dt);
    }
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

void EnemyWalkerCommon::fn_8017CA2C() {
    if (field_0x268) {
        field_0x268->fn_80344504(fn_8017C690(this), m_enemy->m_movement->fn_8017CAC8(), 0,
                                 m_enemy->m_movement->fn_8017CAC0());
    }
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

int EggPawnBase::fn_8018019C() {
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

int EggPawnBase::fn_8019B4D0() {
    return m_status->fn_8017B780() == 0 ? 17 : 18;
}

int EggPawnBase::fn_80180C58() {
    return m_status->fn_8017B780() == 0 ? 19 : 20;
}

int EggPawnBase::fn_8019B4D8() {
    return 15;
}

int EggPawnBase::fn_8017C70C() const {
    return 4;
}

float EggPawnBase::fn_80181F04() const {
    if (fn_8017B6F8() == fn_8017C70C()) {
        return 2.0f * EnemyParamCommon::fn_80181F04();
    }
    return EnemyParamCommon::fn_80181F04();
}

Fn8040Vector3 *fn_8017C690(Enemy *enemy) {
    return &enemy->m_charInfo->m_position;
}

UnkRotation3 *fn_8017C684(Enemy *enemy) {
    return &enemy->m_charInfo->m_rotation;
}

void EggPawnBase::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
}

float EggPawnBase::fn_8017C5CC(int index) {
    return m_setData.GetMoveSpeedRatio(index);
}

int EggPawnBase::fn_8017C5A8(int index) {
    return m_setData.GetActionType(index);
}

float EggPawnBase::fn_8017C584(int index) {
    return m_setData.GetActionTime(index);
}

Fn8040Vector3 EggPawnBase::fn_8017C494(int index) const {
    Fn8040Vector3 position;
    switch (index) {
    case 0:
        position = field_0x48;
        break;
    case 1:
        position = field_0x48;
        position.x += m_setData.pos1X;
        position.z += m_setData.pos1Z;
        break;
    case 2:
        position = field_0x48;
        position.x += m_setData.pos2X;
        position.z += m_setData.pos2Z;
        break;
    case 3:
        fn_8019B000(this, &position, fn_8017C48C());
        break;
    }
    return position;
}

float EggPawnBase::fn_8017C48C() const {
    return m_setData.pos1ActionTime;
}

int EggPawnBase::fn_8017C3D4(int index) {
    switch (fn_8017C5A8(index)) {
    case 0:
        return fn_8017E14C();
    case 1:
        return fn_8017FA78();
    case 2:
        return fn_8017E14C();
    }
    return fn_8017E14C();
}

int EggPawnBase::fn_8017C3CC() {
    return m_setData.waitActMoveType;
}

void EggPawnBase::fn_801A7FA0() {
    if (m_setData.appearType != 0 || m_setData.appearType == 2) {
        const Fn8040Vector3 *position = m_control->fn_8017C3C8();
        if (!m_enemy->m_boundary.fn_801A68C0(*position)) {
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
    boost::shared_ptr<CharaColliAttack> attack(param->field_0x0);
    if (!field_0x2E4.expired() && attack) {
        if (attack->field_0x40 & 0x40) {
            if (fn_8000A980(fn_8019B184(m_enemy, &param->field_0x34)) < 0.5f * lbl_805FAD38) {
                param->field_0x54 = 5;
                fn_8017B83C()->Set(5);
                fn_8019AA40(this, 0x6074, true);
                return;
            }
        }
        if (!(attack->field_0x40 & 0x4)) {
            field_0x2E4.lock()->fn_801A7508(param);
            param->field_0x54 = 1;
            if (field_0x2E4.lock()->fn_801A74E8()) {
                fn_8019AA40(this, 0x6075, true);
                field_0x75 = 1;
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

EggPawn::EggPawn(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : EnemyTemplate<EggPawnBase, EggPawnAI>(parent, owner) {
    m_enemy = this;
    m_name = s_name;
}

EggPawn::~EggPawn() {}

extern "C" void fn_8017BA5C() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(19, new ResourceOneFile("enemy/EggPawnData.one", false));
}

extern "C" void fn_8017BA34() {
    UnkResourceManager_800122D4::Instance()->Remove(19);
}

void EggPawn::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new EggPawn(fn_801EB304(fn_8001C4F8(), 14), owner);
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

/* The label that fn_8017B8F4 returns for the entries it does not name itself. */
static char s_label[0x80];

/* Label callback of the WeaponType to Pos2_MoveSpeedRatio entries: labels for the WeaponType and
 * AppearType values (recording the appear type), the entry names of the OffsetPos entries unless
 * the appear type is WAIT_ACT, and otherwise fn_8017D810's label for the entry. */
extern "C" const char *fn_8017B8F4(UnkParamCursor_800CBC20 *cursor) {
    static int s_appearType = 0;
    strcpy(s_label, fn_8017D810(cursor, s_actionTypeLabels));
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
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "HaveShield", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "WeaponType", 0, 0, 3, 0.0f, 0.0f, 0.0f, fn_8017B8F4, 0},
    {1, "AppearType", 0, 0, 3, 0.0f, 0.0f, 0.0f, fn_8017B8F4, 0},
    {4, "OffsetPos_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8017B8F4, 0},
    {4, "OffsetPos_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8017B8F4, 0},
    {4, "OffsetPos_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8017B8F4, 0},
    {1, "WaitActMoveType", 0, 0, 3, 0.0f, 0.0f, 0.0f, fn_8017B8F4, 0},
    {4, "Pos0_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, fn_8017B8F4, 0},
    {1, "Pos0_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_8017B8F4, 0},
    {4, "Pos0_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_8017B8F4, 0},
    {4, "Pos1_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8017B8F4, 0},
    {4, "Pos1_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8017B8F4, 0},
    {4, "Pos1_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, fn_8017B8F4, 0},
    {1, "Pos1_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_8017B8F4, 0},
    {4, "Pos1_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_8017B8F4, 0},
    {4, "Pos2_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8017B8F4, 0},
    {4, "Pos2_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8017B8F4, 0},
    {4, "Pos2_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, fn_8017B8F4, 0},
    {1, "Pos2_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_8017B8F4, 0},
    {4, "Pos2_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_8017B8F4, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

GadgetTypeInfo lbl_8052C3BC = {
    "EGG_PAWN", fn_8017BA5C, fn_8017BA34, EggPawn::Create, 0, 0, 0x79, 2, 0, 5, lbl_8052BF5C,
};
