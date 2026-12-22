/* BkSoldier, the BK_SOLDIER enemy, and its base BkSoldierBase (class names from RTTI); original
 * filename unknown. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
/* The unit's .rodata starts with the type names that TNumEdit.h and CharaColliBaseCharInfo.h
 * produce, in that order, followed by FrameRotationAxes.h's three axes (see those headers).
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/FrameRotationAxes.h"
#include "Game/BkSoldier.h"

#include <cstdio>
#include "Game/EnemyWeapon.h"
#include "Game/AngleConversion.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharInfo.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/EnemyCharInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/ResourceOneFile.h"
#include "Game/Singleton.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_801A1FA0.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/TVehicleBase.h"
#include "Game/VehicleTask.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/EnemyRender.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8040_random.h"
#include "Game/EnemyDestructor.h"
#include "Game/EnemyShield.h"
#include "Game/fn_801A4430.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* Five bytes of .sdata (0x805E76E8-0x805E76EC, USA) that EnemyStatusCommon's constructor copies
 * into both bytes of each of its five flag pairs (field_0x88-field_0x91). They are zero and no
 * code here writes them; names are placeholders. */
static bool s_statusFlag0 = false;
static bool s_statusFlag1 = false;
static bool s_statusFlag2 = false;
static bool s_statusFlag3 = false;
static bool s_statusFlag4 = false;

const char *BkSoldier::s_name = "BkSoldier";

/* The parameter-motion tables passed to fn_8019B4BC by the constructor. */
const UnkEnemyParaEntry_800C9178 lbl_805F5210[1] = {
    {1, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5218[1] = {
    {2, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5220[1] = {
    {3, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5228[1] = {
    {8, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5230[1] = {
    {9, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5238[1] = {
    {10, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804C88E8[4] = {
    {4, -1, 14, 0, 0},
    {4, 14, 15, 0, 2},
    {4, 15, -1, 0, 0},
    {14, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C8908[4] = {
    {5, -1, 14, 0, 0},
    {5, 14, 15, 0, 2},
    {5, 15, -1, 0, 0},
    {15, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C8928[2] = {
    {6, -1, -1, 30, 2},
    {7, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C8938[2] = {
    {17, -1, -1, 30, 0},
    {11, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C8948[2] = {
    {18, -1, -1, 30, 0},
    {12, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C8958[2] = {
    {20, -1, -1, 10, 0},
    {16, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C8968[4] = {
    {19, 10, -1, 20, 0},
    {19, 10, -1, 30, 0},
    {13, -1, -1, 0, 0},
    {-1, -1, -1, 20, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C8988[2] = {
    {19, -1, -1, 10, 0},
    {19, 10, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804C8998[2] = {
    {21, -1, -1, 10, 0},
    {21, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5240[1] = {
    {1, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C89A8[3] = {
    {4, -1, 14, 0, 0},
    {4, 14, 15, 0, 2},
    {4, 15, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C89C0[3] = {
    {5, -1, 14, 0, 0},
    {5, 14, 15, 0, 2},
    {5, 15, -1, 0, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804C89D8[18] = {
    {lbl_805F5210, 1, -3}, {lbl_805F5218, 1, -3}, {lbl_805F5220, 1, -3}, {lbl_805F5228, 1, -3},
    {lbl_805F5230, 1, -3}, {lbl_805F5238, 1, -3}, {lbl_804C88E8, 4, -3}, {lbl_804C8908, 4, -3},
    {lbl_804C8928, 2, -3}, {lbl_804C8938, 2, -3}, {lbl_804C8948, 2, -3}, {lbl_804C8958, 2, -3},
    {lbl_804C8968, 4, -3}, {lbl_804C8988, 2, -3}, {lbl_804C8998, 2, -3}, {lbl_805F5240, 1, -3},
    {lbl_804C89A8, 3, -3}, {lbl_804C89C0, 3, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F5248 = {lbl_804C89D8, 18};

/* The model entry (0x805F5250, USA). */
const Unk801A35ACEntry lbl_805F5250[1] = {
    {5, -1},
};

/* The shield's model entries (0x805F5254, USA). */
const Unk801A35ACEntry lbl_805F5254[2] = {
    {3, -1},
    {4, 0x2345},
};

/* EnemyWeapon kinds by field_0x278 (0x804C8A68, USA). */
const int lbl_804C8A68[9] = {0, 31, 8, 9, 15, 26, 24, 11, 10};

Fn8040Matrix34 fn_8018F870(const UnkRotation3 *rotation, int order) {
    Fn8040Matrix34 matrix;
    fn_800193B8(&matrix, rotation, order);
    return matrix;
}

inline EnemyMotionSequenceModule::EnemyMotionSequenceModule() {
    field_0x40 = false;
}

inline EnemyStatusCommon::EnemyStatusCommon() {
    field_0x8.m_enemy = m_enemy;
    m_motionSequence.m_enemy = m_enemy;
    field_0x6C = 0;
    field_0x6D = 1;
    field_0x70 = -1;
    field_0x74 = 0;
    field_0x75 = 0;
    field_0x76 = 0;
    field_0x77 = 1;
    field_0x78 = 0.0f;
    field_0x7C = 0.0f;
    field_0x88.m_current = field_0x88.m_previous = s_statusFlag0;
    field_0x8A.m_current = field_0x8A.m_previous = s_statusFlag1;
    field_0x8C.m_current = field_0x8C.m_previous = s_statusFlag2;
    field_0x8E.m_current = field_0x8E.m_previous = s_statusFlag3;
    field_0x90.m_current = field_0x90.m_previous = s_statusFlag4;
    field_0x94 = 0.0f;
}

inline EnemyMoveWalker::EnemyMoveWalker() {}

inline Enemy::Enemy(UnkEnemyKind kind)
    : EnemyParamObjBase(&lbl_805EF6E8), EnemyStatusObjBase(&lbl_805EF6EC),
      EnemyDispObjBase(&lbl_80580F78), EnemyMoveObjBase(&lbl_805EF6F0),
      EnemyCtrlObjBase(&lbl_80580F88), EnemySetObjBase(&lbl_805EF6F4), field_0x1C(kind + 0x99),
      m_kind(kind), m_resourceKey(static_cast<UnkResourceKey>(RESOURCE_GUN_SOLDIER + kind)),
      field_0x2C(lbl_8057D6A0.field_0x88.field_0x8), field_0x60(0.0f, 0.0f, 0.0f),
      field_0x84(0.0f, 0.0f, 0.0f), field_0x9C(0.0f, 0.0f, 0.0f) {
    field_0x28 =
        Sonicteam::System::Singleton<Unk801A2AF4,
                                     Sonicteam::System::CreateStatic<Unk801A2AF4> >::Instance()
            ->fn_801A29B0(this);
    m_charInfo = fn_801A0030(field_0x1C);
    m_charInfo->fn_801DC984(fn_8019A8F4(kind));
    field_0x38 = m_charInfo;
    fn_8040CE60(&field_0x48);
    fn_8040E970(&field_0x60);
    fn_8040CE60(&field_0x54);
    fn_8040CE60(&field_0x6C);
    fn_8040E970(&field_0x84);
    fn_8040CE60(&field_0x78);
    field_0xEC = 0.0f;
    field_0xF0 = 1.0f;
    field_0xF4 = 0;
    field_0xF8 = 0;
    field_0xFC = 0;
}

inline EnemyRefBase::EnemyRefBase(UnkEnemyKind kind) : Enemy(kind) {
    m_enemy = this;
}

inline EnemyRefBase::~EnemyRefBase() {}

inline TEnemyCommonBase::TEnemyCommonBase(UnkEnemyKind kind) : EnemyRefBase(kind) {
    m_enemy = this;
    m_parameter = this;
    m_status = this;
}

inline TEnemyCommonBase::~TEnemyCommonBase() {}

inline EnemyWalkerCommon::EnemyWalkerCommon(UnkEnemyKind kind) : TEnemyCommonBase(kind) {
    m_enemy = this;
    m_display = this;
    m_movement = this;
    m_set = this;
    field_0x268 = boost::shared_ptr<CollisionEffect>(new CollisionEffect);
}

inline EnemyWalkerCommon::~EnemyWalkerCommon() {}

float fn_8018F860(Enemy *enemy) {
    return enemy->m_charInfo.get()->field_0x60[1];
}

/* Motion node callback for node 21 (the head, name inferred): while field_0x359 is set and
 * fn_8018D120 holds, turns the node towards Enemy::field_0x6C by at most 30 degrees about y and 10
 * degrees about x, easing the stored angles with 0.1 of the frame time. */
static void fn_8018F630(_stMtnCallbackParam *data) {
    BkSoldierBase *soldier = static_cast<BkSoldierBase *>(data->argument);
    Fn8040Matrix34 node;
    fn_80016370(&node, data->matrix);
    Fn8040Vector3 position(fn_8040FB08(&node));
    Fn8040Vector2 angles(0.0f, 0.0f);
    Fn8040Matrix34 body;
    body = fn_8018F870(fn_8017C684(soldier), 0);
    if (soldier->field_0x359 && soldier->fn_8018D120()) {
        fn_8040FA20(&body, position);
        Fn8040Vector3 local(fn_8040B67C(fn_8040BEF8(&body), soldier->Enemy::field_0x6C));
        Fn8040Vector3 direction(fn_8040CEE8(local));
        angles = fn_8040F760(direction);
        float limit = 30.0f * (lbl_805FAD38 / 180.0f);
        if (angles.x > limit) {
            angles.x = limit;
        } else if (angles.x < -limit) {
            angles.x = -limit;
        }
        limit = 10.0f * (lbl_805FAD38 / 180.0f);
        if (angles.y > limit) {
            angles.y = limit;
        } else if (angles.y < -limit) {
            angles.y = -limit;
        }
    }
    soldier->field_0x370.x =
        fn_8040F314(soldier->field_0x370.x, angles.x, 0.1f * fn_8018F860(soldier));
    soldier->field_0x370.y =
        fn_8040F314(soldier->field_0x370.y, angles.y, 0.1f * fn_8018F860(soldier));
    Fn8040Matrix34 turn;
    fn_8040B6F8(&turn);
    fn_8040B848(&turn, soldier->field_0x370.y + fn_8017C684(soldier)->y);
    fn_8040B884(&turn, soldier->field_0x370.x);
    fn_8040BAC4(&turn, fn_8040BEF8(&body));
    node = fn_8001E044(turn, node);
    fn_8040FA20(&node, position);
    fn_800163F4(data->matrix, &node);
}
#include "Game/UnkResource_80012700.h"
#include "Game/UnkTaskManager_8001C4F8.h"

inline UnkSoldierEntry_8018EE4C::UnkSoldierEntry_8018EE4C() {
    fn_8040CE60(&field_0x0);
    field_0xC = 0.0f;
    field_0x10 = 0.0f;
    field_0x14 = 0;
}

SoldierCommonBase::SoldierCommonBase(UnkEnemyKind kind) : EnemyWalkerCommon(kind) {
    field_0x270 = false;
    field_0x274 = 0;
    field_0x278 = 0;
    field_0x27C = 0;
    field_0x280 = 0;
    field_0x284 = 0.0f;
}

UnkParameters_8018ED00::UnkParameters_8018ED00()
    : field_0x0(200.0f), field_0x4(0.0f), field_0x8(0.0f), field_0xC(100.0f), field_0x10(100.0f),
      field_0x14(0.0f), field_0x18(1.0f), field_0x1C(0), field_0x20(0), field_0x24(0),
      field_0x28(0), field_0x2C(1.0f), field_0x30(1.0f), field_0x34(0.0f), field_0x38(0.0f),
      field_0x3C(0), field_0x40(0.0f), field_0x44(1.0f), field_0x48(0.0f), field_0x4C(0.0f),
      field_0x50(0), field_0x54(0.0f), field_0x58(1.0f) {}

UnkBkSoldierSetData_8018E264::UnkBkSoldierSetData_8018E264() : rideAirSaucer(0) {}

BkSoldierBase::BkSoldierBase()
    : SoldierCommonBase(ENEMY_BK_SOLDIER), field_0x354(0), field_0x35C(fn_8040EC80(8.0f, 12.0f)),
      field_0x370(0.0f, 0.0f, 0.0f) {
    m_enemy = this;
    fn_8019B4BC(&lbl_805F5248);
    field_0x348 = 0;
    field_0x360 = 0.0f;
    field_0x364 = false;
    field_0x365 = false;
    fn_8040E970(&field_0x370);
}

inline SoldierCommonBase::~SoldierCommonBase() {}

BkSoldierBase::~BkSoldierBase() {
    if (!m_enemy->m_set->fn_8018EBA0()) {
        fn_8018D2D0();
    }
    if (!field_0x34C.expired()) {
        field_0x34C.lock()->fn_801A7478();
        field_0x34C.reset();
    }
    if (field_0x354 != 0) {
        delete field_0x354;
        field_0x354 = 0;
    }
    if (EnemyDispCommon::field_0x14) {
        _stMtnPlayWork *motion = EnemyDispCommon::field_0x14->fn_802CD420();
        if (motion != 0) {
            fn_80415808(motion, 21, 0, 0);
        }
    }
}

/* The labels of the WeaponType, AppearType and wait type entries' values. */
static const char *s_weaponTypeLabels[9] = {
    "Weapon : NONE",       "Weapon : BLACK_SWORD",  "Weapon : LIGHT_SHOT",
    "Weapon : FLASH_SHOT", "Weapon : BLACK_BARREL", "Weapon : SPLITTER",
    "Weapon : VACUUM_POD", "Weapon : HEAVY_SHOT",   "Weapon : RING_SHOT",
};
static const char *s_appearTypeLabels[6] = {
    "AppearType : STAND",       "AppearType : LINEAR_MOVE", "AppearType : TRIANGLE_MOVE",
    "AppearType : RANDOM_MOVE", "AppearType : OFFSETPOS",   "AppearType : WARP",
};
static const char *s_waitTypeLabels[3] = {
    "WaitType : ATTACK",
    "WaitType : HIDE",
    "WaitType : KAMAE",
};
/* The label fn_8018CAF4 builds for the wait entries. */
static char s_label[0x80];

int BkSoldierBase::fn_80191A58() {
    int value = 0x58;
    if (m_setData.field_0x1C != 0) {
        value = 0x59;
    }
    return value;
}

void BkSoldierBase::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
}

void BkSoldierBase::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &m_setData, sizeof(m_setData));
    // Keep each parameter inside its table range.
    if (m_setData.field_0x1C < 0) {
        m_setData.field_0x1C = 0;
    }
    if (m_setData.field_0x1C > 1) {
        m_setData.field_0x1C = 1;
    }
    if (m_setData.field_0x20 < 0) {
        m_setData.field_0x20 = 0;
    }
    if (m_setData.field_0x20 > 8) {
        m_setData.field_0x20 = 8;
    }
    if (m_setData.field_0x24 < 0) {
        m_setData.field_0x24 = 0;
    }
    if (m_setData.field_0x24 > 5) {
        m_setData.field_0x24 = 5;
    }
    if (m_setData.field_0x2C < 0.0f) {
        m_setData.field_0x2C = 0.0f;
    }
    if (m_setData.field_0x2C > 65536.0f) {
        m_setData.field_0x2C = 65536.0f;
    }
    if (m_setData.field_0x30 < 0.0f) {
        m_setData.field_0x30 = 0.0f;
    }
    if (m_setData.field_0x30 > 65536.0f) {
        m_setData.field_0x30 = 65536.0f;
    }
    if (m_setData.field_0x28 < 0) {
        m_setData.field_0x28 = 0;
    }
    if (m_setData.field_0x28 > 2) {
        m_setData.field_0x28 = 2;
    }
    if (m_setData.field_0x34 < -65536.0f) {
        m_setData.field_0x34 = -65536.0f;
    }
    if (m_setData.field_0x34 > 65536.0f) {
        m_setData.field_0x34 = 65536.0f;
    }
    if (m_setData.field_0x38 < -65536.0f) {
        m_setData.field_0x38 = -65536.0f;
    }
    if (m_setData.field_0x38 > 65536.0f) {
        m_setData.field_0x38 = 65536.0f;
    }
    if (m_setData.field_0x40 < 0.0f) {
        m_setData.field_0x40 = 0.0f;
    }
    if (m_setData.field_0x40 > 65536.0f) {
        m_setData.field_0x40 = 65536.0f;
    }
    if (m_setData.field_0x44 < 0.0f) {
        m_setData.field_0x44 = 0.0f;
    }
    if (m_setData.field_0x44 > 65536.0f) {
        m_setData.field_0x44 = 65536.0f;
    }
    if (m_setData.field_0x3C < 0) {
        m_setData.field_0x3C = 0;
    }
    if (m_setData.field_0x3C > 2) {
        m_setData.field_0x3C = 2;
    }
    if (m_setData.field_0x48 < -65536.0f) {
        m_setData.field_0x48 = -65536.0f;
    }
    if (m_setData.field_0x48 > 65536.0f) {
        m_setData.field_0x48 = 65536.0f;
    }
    if (m_setData.field_0x4C < -65536.0f) {
        m_setData.field_0x4C = -65536.0f;
    }
    if (m_setData.field_0x4C > 65536.0f) {
        m_setData.field_0x4C = 65536.0f;
    }
    if (m_setData.field_0x54 < 0.0f) {
        m_setData.field_0x54 = 0.0f;
    }
    if (m_setData.field_0x54 > 65536.0f) {
        m_setData.field_0x54 = 65536.0f;
    }
    if (m_setData.field_0x58 < 0.0f) {
        m_setData.field_0x58 = 0.0f;
    }
    if (m_setData.field_0x58 > 65536.0f) {
        m_setData.field_0x58 = 65536.0f;
    }
    if (m_setData.field_0x50 < 0) {
        m_setData.field_0x50 = 0;
    }
    if (m_setData.field_0x50 > 2) {
        m_setData.field_0x50 = 2;
    }
    fn_801989D4(m_setData, m_enemy->field_0x48);
    if (field_0x274 == 4 || field_0x274 == 5) {
        fn_8017C690(this)->x += m_setData.field_0x34;
        fn_8017C690(this)->y += m_setData.field_0x40;
        fn_8017C690(this)->z += m_setData.field_0x38;
    }
    if (field_0x274 == 5) {
        field_0x360 = 1.0f;
    }
}

void BkSoldierBase::fn_801A7FA0() {
    if (field_0x274 == 4 || field_0x274 == 5) {
        const Fn8040Vector3 *position = m_control->fn_8017C3C8();
        if (!m_enemy->m_boundary.fn_801A68C0(*position)) {
            m_enemy->m_status->fn_8017B710(0);
            m_enemy->m_status->fn_8017B718(1);
            if (field_0x354 != 0) {
                field_0x354->fn_801AA830();
            }
            return;
        }
        if ((field_0x360 -= fn_8017C3B0(this)) >= 0.0f) {
            if (!field_0x364) {
                field_0x364 = true;
                fn_801812C8();
            }
            m_enemy->m_status->fn_8017B710(0);
            m_enemy->m_status->fn_8017B718(1);
            return;
        }
    }
    if (field_0x354 != 0) {
        field_0x354->fn_801AA868();
    }
    m_enemy->m_status->fn_8017B718(0);
    m_enemy->m_status->fn_8017B710(1);
}

void BkSoldierBase::fn_801919C0() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = m_resourceKey;
    unsigned int resourceId = resources->GetPackId(key, 6);
    u32 resourceValue = resources->GetMotionId(key, 8);
    EnemyDispCommon::field_0x14 =
        fn_802CDB08(key, Unk801A35ACDescriptor(lbl_805F5250, 1), resourceId, resourceValue);
    _stMtnPlayWork *motion = EnemyDispCommon::field_0x14->fn_802CD420();
    if (motion != 0) {
        fn_80415808(motion, 21, fn_8018F630, this);
    }
}

boost::weak_ptr<EnemyShield> BkSoldierBase::fn_8018DF90() {
    boost::weak_ptr<EnemyShield> shield =
        fn_801A752C(this, Unk801A35ACDescriptor(lbl_805F5254, 2), 0x1C);
    return shield;
}

void BkSoldierBase::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    if (field_0x34C.expired() && field_0x270) {
        field_0x34C = fn_8018DF90();
    }
    if (field_0x354 == 0 && field_0x278 != 0) {
        field_0x354 = new EnemyWeapon(boost::weak_ptr<CharInfo>(fn_8017D014(this)),
                                      lbl_804C8A68[field_0x278]);
    }
    if (field_0x368.expired() && m_setData.rideAirSaucer != 0 && fn_801B4B5C(7)) {
        Vehicle::VehicleTask *task = fn_801B48D4(7);
        if (task != 0) {
            task->fn_801B5D1C(fn_800C9938(m_enemy->m_set->fn_8017D788()));
            task->fn_801B5D24(fn_8017C690(m_enemy), fn_8017C684(m_enemy));
            field_0x368 = task->fn_8018DF2C();
            boost::shared_ptr<Vehicle::TVehicleBase> vehicle = field_0x368.lock();
            if (vehicle) {
                vehicle->fn_801B67CC(boost::weak_ptr<CharInfo>(fn_8017D014(this)));
            }
        }
    }
}

void BkSoldierBase::fn_8019B3A8(float dt) {
    EnemyWalkerCommon::fn_8019B3A8(dt);
    if (!field_0x34C.expired()) {
        if (field_0x34C.lock()->fn_801A74E8()) {
            field_0x34C.reset();
            field_0x270 = false;
        }
    } else if (fn_8017B738() && !fn_8017B760()) {
        fn_8019A954(this, 0x6015, true);
    }
    if (field_0x354 != 0) {
        if (field_0x354->fn_801AAC68()) {
            if (field_0x365) {
                if (!field_0x354->fn_801AAA54()) {
                    fn_8018D3B0();
                }
            } else if (field_0x354->fn_801AAA54()) {
                fn_8018D34C();
            }
        }
        field_0x365 = false;
        Fn8040Matrix34 *frame = m_enemy->m_display->fn_8017CC74()->fn_801A46E4(0x18);
        field_0x354->fn_801AB650(frame);
        field_0x354->fn_801AA8E4(field_0xEC);
        field_0x354->fn_801AB4F4(dt);
    }
    const Fn8040Vector3 &target = *m_enemy->m_control->fn_8017C3C8();
    if (m_enemy->m_boundary.fn_801A68C0(target)) {
        float timer = field_0x35C - dt;
        field_0x35C = timer;
        if (timer < 0.0f) {
            field_0x35C = fn_8040EC80(8.0f, 12.0f);
            static bool alternate = false;
            alternate ^= true;
            u16 voice = alternate ? 0x6013 : 0x6014;
            fn_8019A954(this, voice, true);
        }
    }
}

void BkSoldierBase::fn_8019B408(EnemyMotionEventArg &event) {
    EnemyDispCommon::fn_8019B408(event);
    EnemyWeapon *weapon = field_0x354;
    if (weapon != 0 && event.field_0x0 == 0x5000) {
        if (static_cast<const int *>(event.field_0x4)[0] == 2) {
            weapon->field_0x0 = 0;
            weapon->fn_801AB3F0();
        }
    } else if (weapon != 0 && event.field_0x0 == 0xD000) {
        if (static_cast<const int *>(event.field_0x4)[1] == 0) {
            field_0x365 = true;
        }
    }
}

bool BkSoldierBase::fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {
    if (EnemyDispCommon::fn_8019B40C(event)) {
        return true;
    }
    switch (event->field_0x0) {
    case 3:
        fn_8019AA40(this, 0x6011, true);
        fn_8017CA2C();
        break;
    case 4:
        fn_8034DE08(10, fn_8017C690(this), -2);
        fn_8019AA40(this, 0x6010, true);
        break;
    case 7:
        fn_8019AA40(this, 0x2005, true);
        break;
    }
    return true;
}

int BkSoldierBase::fn_8017E14C() const {
    return fn_8018019C();
}

int BkSoldierBase::fn_8017EE98() {
    if (m_setData.rideAirSaucer) {
        return fn_8017E14C();
    }
    switch (field_0x278) {
    case 0:
    case 1:
        return 3;
    default:
        return field_0x270 ? 5 : 4;
    }
}

int BkSoldierBase::fn_8019B4C8() {
    return 8;
}

int BkSoldierBase::fn_8018019C() const {
    switch (field_0x278) {
    case 0:
    case 1:
        return 0;
    default:
        return field_0x270 ? 2 : 1;
    }
}

int BkSoldierBase::fn_8017FA78() {
    switch (field_0x278) {
    case 0:
        return field_0x348 == 0 ? 9 : 10;
    case 1:
        return 11;
    default:
        return 12;
    }
}

int BkSoldierBase::fn_8019B4D0() const {
    return field_0x358 ? 6 : 7;
}

int BkSoldierBase::fn_80180C58() const {
    return field_0x358 ? 16 : 17;
}

int BkSoldierBase::fn_8019B4D8() {
    return 14;
}

int BkSoldierBase::fn_8018D6E4(int index) {
    int result = 0;
    switch (field_0x288[index].field_0x14) {
    case 0:
        if (field_0x278 != 0) {
            result = m_enemy->m_parameter->fn_8017FA78();
        } else {
            result = fn_8017E14C();
        }
        break;
    case 1:
        result = 15;
        break;
    case 2:
        result = fn_8017E14C();
        break;
    }
    return result;
}

int BkSoldierBase::fn_8018D694() {
    int result = 0;
    switch (field_0x274) {
    case 0:
        break;
    case 1:
        result = 1;
        break;
    case 2:
        result = 2;
        break;
    case 3:
        result = 3;
        break;
    case 4:
    case 5:
        break;
    }
    return result;
}

void BkSoldierBase::fn_801A8020(AttackCallbackParam *param) {
    boost::shared_ptr<CharaColliAttack> attack(param->field_0x0);
    if (!field_0x34C.expired() && attack) {
        if (attack->field_0x40 & 0x40) {
            if (fn_8000A980(fn_8019B184(m_enemy, &param->field_0x34)) < 0.5f * lbl_805FAD38) {
                param->field_0x54 = 5;
                fn_8017B83C()->Set(5);
                fn_8019AA40(this, 0x6076, true);
                return;
            }
        }
        if (!(attack->field_0x40 & 0x4)) {
            field_0x34C.lock()->fn_801A7508(param);
            param->field_0x54 = 1;
            if (field_0x34C.lock()->fn_801A74E8()) {
                fn_8019AA40(this, 0x6077, true);
                field_0x75 = 1;
                field_0x34C.reset();
                field_0x270 = false;
            } else {
                fn_8019AA40(this, 0x6076, true);
                fn_8017B83C()->Set(5);
            }
        }
        EnemyStatusCommon::fn_801A8020(param);
    } else {
        EnemyStatusCommon::fn_801A8020(param);
    }
    if (m_enemy->m_status->fn_8017B780() == 0) {
        field_0x358 = true;
    } else {
        field_0x358 = false;
    }
}

void BkSoldierBase::fn_801812C8() {
    EnemyDispCommon::fn_801812C8();
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6012, fn_8017C690(this), 0, 1);
}

/* Matching workaround: the original keeps these two members out of line (BkSoldierAI calls them)
 * and also expands both into fn_8019B3A8 (USA 0x8018DA50), while this file inlines nothing else
 * automatically (fn_8018D468 still calls fn_8018D650). auto_inline around just these two gives
 * both. Revisit if the original's inline settings or the helpers' real form are found. */
#pragma auto_inline on
void BkSoldierBase::fn_8018D3B0() {
    if (field_0x354 != 0) {
        if (field_0x354->fn_801AAC68()) {
            field_0x354->fn_801AABD4();
        } else if (field_0x354->fn_801AAC40()) {
            field_0x354->fn_801AA9E8();
        }
    }
}

void BkSoldierBase::fn_8018D34C() {
    if (field_0x354 != 0) {
        if (field_0x354->fn_801AAC68()) {
            field_0x354->fn_801AAB68();
        } else if (field_0x354->fn_801AAC40()) {
            field_0x354->fn_801AA8EC();
        }
    }
}

void BkSoldierBase::fn_8018D2D0() {
    if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = field_0x368.lock()) {
        vehicle->fn_801B6944();
        field_0x368.reset();
    }
}
#pragma auto_inline reset

void BkSoldierBase::fn_8018D178() {
    m_setData.rideAirSaucer = 0;
    if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = field_0x368.lock()) {
        vehicle->fn_801B6254();
        vehicle->fn_801B6718(boost::weak_ptr<CharInfo>(fn_8017D014(this)));
        field_0x368.reset();
        fn_8017C684(this)->x = 0.0f;
        fn_8017C684(this)->z = 0.0f;
    }
}

bool BkSoldierBase::fn_8018D120() {
    return m_boundary.fn_801A68C0(*m_control->fn_8017C3C8());
}

void BkSoldierBase::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    fn_8019A954(this, 0x6016, true);
    if (!field_0x34C.expired()) {
        field_0x34C.lock()->fn_801A74C4();
        field_0x34C.reset();
    }
    if (field_0x354 != 0) {
        float yaw = fn_8017C684(this)->y;
        if (m_enemy->m_status->fn_8017B780() == 1) {
            yaw = -yaw;
        }
        Fn8040Vector3 offset = fn_8040D0AC(Fn8040Vector3(0.0f, 20.0f, 10.0f), yaw);
        field_0x354->fn_801AA8A0(offset);
        delete field_0x354;
        field_0x354 = 0;
        m_setData.field_0x20 = 0;
    }
}

void BkSoldierBase::fn_801A84D4() {
    if (!field_0x368.expired()) {
        fn_8018D178();
    }
}

void BkSoldierBase::fn_8019B43C(float dt) {
    if (m_setData.rideAirSaucer != 0) {
        if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = field_0x368.lock()) {
            Fn8040Vector3 toTarget = fn_8040CD74(&(Enemy::field_0x6C), fn_8017C690(this));
            vehicle->m_rotation.y = fn_8017C684(this)->y;
            vehicle->fn_801DC980(new AccelerateInputCommand(fn_8040CEE8(toTarget), 4));
            vehicle->GetPosition(fn_8017C690(this), fn_8017C684(this));
            return;
        }
    }
    EnemyMoveCommon::fn_8019B43C(dt);
}

/* Label callback of the WeaponType (8) to Pos2_MoveSpeedRatio (22) entries. AppearType's label
 * records its value; the position entries then get labels for that appear type: RANDOM_MOVE
 * renames position 0's entries (Rand_...) and Pos1_X (RandomMoveRange), OFFSETPOS and WARP use
 * Pos1_X and Pos1_Z as an offset (Pos1_Z is labelled Pos1_Y), LINEAR_MOVE and TRIANGLE_MOVE keep
 * the names of the entries they use (position 2's only for TRIANGLE_MOVE), STAND names position
 * 0's wait type Stnd_..., and the entries an appear type does not use get an empty label. The
 * move speed labels pass the entry's raw integer value to a %f conversion, as the original does. */
extern "C" const char *fn_8018CAF4(UnkParamCursor_800CBC20 *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 8:
        return s_weaponTypeLabels[cursor->m_value];
    case 9:
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 10:
        if (s_appearType == 3) {
            sprintf(s_label, "Rand_%s", s_waitTypeLabels[cursor->m_value]);
        } else if (s_appearType == 1 || s_appearType == 2) {
            sprintf(s_label, "Pos0_%s", s_waitTypeLabels[cursor->m_value]);
        } else {
            sprintf(s_label, "Stnd_%s", s_waitTypeLabels[cursor->m_value]);
        }
        return s_label;
    case 11:
        if (s_appearType == 1 || s_appearType == 2 || s_appearType == 3) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 12:
        if (s_appearType == 3) {
            sprintf(s_label, "Rand_MoveSpeedRatio %f", cursor->m_value);
            return s_label;
        }
        if (s_appearType == 1 || s_appearType == 2) {
            sprintf(s_label, "Pos0_MoveSpeedRatio %f", cursor->m_value);
            return s_label;
        }
        break;
    case 13:
    case 14:
        if (s_appearType == 1 || s_appearType == 2 || s_appearType == 4 || s_appearType == 5) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 15:
        if (s_appearType == 1 || s_appearType == 2) {
            sprintf(s_label, "Pos1_%s", s_waitTypeLabels[cursor->m_value]);
            return s_label;
        }
        break;
    case 16:
        if (s_appearType == 3) {
            return "RandomMoveRange";
        }
        if (s_appearType == 4 || s_appearType == 5) {
            return "Pos1_Y";
        }
        if (s_appearType == 1 || s_appearType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 17:
        if (s_appearType == 1 || s_appearType == 2) {
            sprintf(s_label, "Pos1_MoveSpeedRatio %f", cursor->m_value);
            return s_label;
        }
        break;
    case 18:
    case 19:
    case 21:
        if (s_appearType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 22:
        if (s_appearType == 2) {
            sprintf(s_label, "Pos2_MoveSpeedRatio %f", cursor->m_value);
            return s_label;
        }
        break;
    case 20:
        if (s_appearType == 2) {
            sprintf(s_label, "Pos2_%s", s_waitTypeLabels[cursor->m_value]);
            return s_label;
        }
        break;
    }
    return "";
}

BkSoldier::BkSoldier(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : EnemyTemplate<BkSoldierBase, BkSoldierAI>(parent, owner) {
    m_enemy = this;
    m_name = s_name;
}

BkSoldier::~BkSoldier() {}

extern "C" void fn_8018C79C() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(RESOURCE_BK_SOLDIER, new ResourceOneFile("enemy/BkSoldierData.one", false));
}

extern "C" void fn_8018C774() {
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_BK_SOLDIER);
}

void BkSoldier::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new BkSoldier(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "HaveShield", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "WeaponType", 0, 0, 8, 0.0f, 0.0f, 0.0f, fn_8018CAF4, 0},
    {1, "AppearType", 0, 0, 5, 0.0f, 0.0f, 0.0f, fn_8018CAF4, 0},
    {1, "Pos0_WaitType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_8018CAF4, 0},
    {4, "Pos0_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_8018CAF4, 0},
    {4, "Pos0_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_8018CAF4, 0},
    {4, "Pos1_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8018CAF4, 0},
    {4, "Pos1_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8018CAF4, 0},
    {1, "Pos1_WaitType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_8018CAF4, 0},
    {4, "Pos1_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_8018CAF4, 0},
    {4, "Pos1_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_8018CAF4, 0},
    {4, "Pos2_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8018CAF4, 0},
    {4, "Pos2_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8018CAF4, 0},
    {1, "Pos2_WaitType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_8018CAF4, 0},
    {4, "Pos2_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_8018CAF4, 0},
    {4, "Pos2_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_8018CAF4, 0},
    {1, "RideAirSaucer", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

GadgetTypeInfo lbl_80530D68 = {
    "BK_SOLDIER", fn_8018C79C, fn_8018C774, BkSoldier::Create, 0, 0, 0x8D, 2, 0, 5, s_paramInfo,
};
