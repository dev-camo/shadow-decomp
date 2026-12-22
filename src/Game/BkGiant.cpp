/* BkGiant, the BK_GIANT enemy: the enemy part and its gadget task (class names from RTTI);
 * original filename unknown. Functions are defined in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/BkGiant.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/EffectElement.h"
#include "Game/EnemyCharInfo.h"
#include "Game/EnemyWeapon.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/SharedConstants.h"
#include "Game/EnemyRender.h"
#include "Game/UnkEnemyParaData_8017B8E4.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

extern "C" {
const char *fn_80288618(UnkParamCursor_800CBC20 *cursor);
void fn_802885B8();
void fn_80288590();
}

namespace BkGiant {

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). */
const UnkEnemyParaEntry_800C9178 lbl_805F8358[1] = {
    {7, -1, -1, 20, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8360[1] = {
    {1, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804F89E0[2] = {
    {5, -1, -1, 30, 2},
    {6, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804F89F0[2] = {
    {10, -1, -1, 10, 0},
    {10, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8368[1] = {
    {3, -1, -1, 20, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8370[1] = {
    {2, -1, -1, 20, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804F8A00[2] = {
    {12, -1, -1, 20, 0},
    {11, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8378[1] = {
    {4, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8380[1] = {
    {8, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8388[1] = {
    {9, -1, -1, 30, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804F8A10[10] = {
    {lbl_805F8358, 1, -3}, {lbl_805F8360, 1, -3}, {lbl_804F89E0, 2, -3}, {lbl_804F89F0, 2, -3},
    {lbl_805F8368, 1, -3}, {lbl_805F8370, 1, -3}, {lbl_804F8A00, 2, -3}, {lbl_805F8378, 1, -3},
    {lbl_805F8380, 1, -3}, {lbl_805F8388, 1, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F8390 = {lbl_804F8A10, 10};

/* The weapon kind of each weapon type (BLACK_SWORD, DARK_HAMMER, BIG_BARREL), passed to
 * EnemyWeapon's constructor. */
static const int s_weaponKinds[3] = {0x1F, 0x20, 0x10};

/* The display model's single part. */
static const Unk801A35ACEntry s_modelParts[1] = {
    {3, -1},
};

const char *BkGiantTask::s_name = "BkGiant";

static const char *s_weaponTypeLabels[3] = {
    "Weapon : BLACK_SWORD",
    "Weapon : DARK_HAMMER",
    "Weapon : BIG_BARREL",
};

static const char *s_appearTypeLabels[2] = {
    "AppearType : WAIT",
    "AppearType : DROP",
};

static GadgetParamInfo s_paramInfo[] = {
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_80288618, 0},
    {1, "WeaponType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_80288618, 0},
    {4, "OffsetPos_Y", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_80288618, 0},
    // The original spells this entry's name "Gurad"; its label callback shows it for 1.
    {1, "Gurad : ON", 1, 0, 1, 0.0f, 0.0f, 0.0f, fn_80288618, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

GadgetTypeInfo lbl_8054F7E4 = {
    "BK_GIANT", fn_802885B8, fn_80288590, BkGiantTask::Create, 0, 0, 0x8C, 2, 0, 5, s_paramInfo,
};

BkGiant::BkGiant()
    : EnemyWalkerCommon(ENEMY_BK_GIANT), m_weapon(NULL), field_0x2A8(fn_8040EC80(8.0f, 12.0f)) {
    m_enemy = this;
    fn_8019B4BC(&lbl_805F8390);
    field_0x2A0 = 0;
    field_0x2A4 = 0.0f;
}

BkGiant::~BkGiant() {
    if (m_weapon != NULL) {
        delete m_weapon;
        m_weapon = NULL;
    }
}

void BkGiant::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
}

void BkGiant::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &m_setData, sizeof(m_setData));
    if (m_setData.appearType == 1) {
        fn_8017C690(this)->y += m_setData.offsetY;
    }
}

void BkGiant::fn_801A7FA0() {
    if (m_setData.appearType == 1 && !m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
        m_status->fn_8017B718(1);
        m_status->fn_8017B710(0);
        if (m_weapon != NULL) {
            m_weapon->fn_801AA830();
        }
    } else {
        if (m_weapon != NULL) {
            m_weapon->fn_801AA868();
        }
        m_status->fn_8017B718(0);
        m_status->fn_8017B710(1);
    }
}

void BkGiant::fn_801919C0() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = m_resourceKey;
    unsigned int packId = resources->GetPackId(key, 4);
    unsigned int motionId = resources->GetMotionId(key, 6);
    EnemyDispCommon::field_0x14 =
        fn_802CDB08(key, Unk801A35ACDescriptor(s_modelParts, 1), packId, motionId);
}

/* Not matching: the original loads m_setData.weaponType once operator new has returned, into the
 * register it later reuses for the second constructed-temporary flag; this build loads it after
 * the owner conversion, and the three saved registers trade places (22 of 49 words differ, the
 * length is the same). An inline getter for the weapon type gives the original order, but nothing
 * else shows that BkGiant has one; EggPawn's fn_8019B3A0 reads its type through a getter that the
 * original also calls out of line. */
void BkGiant::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    if (m_weapon == NULL) {
        m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(fn_8017D014(this)),
                                   s_weaponKinds[m_setData.weaponType]);
    }
}

void BkGiant::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    fn_8019A954(this, 0x6035, true);
    if (m_weapon != NULL) {
        float yaw = fn_8017C684(this)->y;
        if (m_enemy->m_status->fn_8017B780() == 1) {
            yaw = -yaw;
        }
        Fn8040Vector3 offset = fn_8040D0AC(Fn8040Vector3(0.0f, 20.0f, 10.0f), yaw);
        m_weapon->fn_801AA8A0(offset);
        delete m_weapon;
        m_weapon = NULL;
    }
}

void BkGiant::fn_8019B3A8(float dt) {
    EnemyWalkerCommon::fn_8019B3A8(dt);
    float sinceHit = field_0x2A4 + dt;
    field_0x2A4 = sinceHit;
    if (sinceHit > 10.0f) {
        field_0x2A0 = 0;
    }
    if (fn_8017B738() && !fn_8017B760()) {
        fn_8019A954(this, 0x6034, true);
    }
    float timer = field_0x2A8 - dt;
    field_0x2A8 = timer;
    if (timer < 0.0f) {
        field_0x2A8 = fn_8040EC80(8.0f, 12.0f);
        if (m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
            fn_8019AA40(this, 0x6033, true);
        } else {
            fn_8019AA40(this, 0x6032, true);
        }
    }
    if (m_weapon != NULL) {
        Fn8040Matrix34 *matrix = m_display->fn_8017CC74()->fn_801A46E4(0x1C);
        m_weapon->fn_801AB590(matrix);
        m_weapon->fn_801AA8E4(field_0xEC);
        m_weapon->fn_801AB4F4(dt);
    }
}

void BkGiant::fn_8019B408(EnemyMotionEventArg &event) {
    EnemyDispCommon::fn_8019B408(event);
    EnemyWeapon *weapon = m_weapon;
    if (weapon != NULL && event.field_0x0 == 0x5000 &&
        static_cast<const int *>(event.field_0x4)[0] == 2) {
        weapon->field_0x0 = 0;
        weapon->fn_801AB3F0();
    }
}

bool BkGiant::fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {
    if (EnemyDispCommon::fn_8019B40C(event)) {
        return true;
    }
    switch (event->field_0x0) {
    case 0x15:
        fn_8000D8EC(UnkManager_80009548::Instance(), 0.5f, 0, 0);
        fn_8034DE08(8, fn_8017C690(this), -2);
        fn_8019AA40(this, 0x602C, true);
        break;
    case 0x16:
        fn_8019AA40(this, 0x602D, true);
        fn_8017CA2C();
        break;
    case 0x17:
        fn_8019AA40(this, 0x6030, true);
        break;
    case 0x18:
        fn_8019AA40(this, 0x6031, true);
        break;
    }
    return true;
}

float BkGiant::fn_8019B4E8() const {
    return m_setData.weaponType >= 1 ? 32.0f : 24.0f;
}

int BkGiant::fn_8017E14C() const {
    return fn_8018019C();
}

int BkGiant::fn_8017EE98() {
    return 1;
}

int BkGiant::fn_8019B4C8() {
    return 2;
}

int BkGiant::fn_8018019C() const {
    return 0;
}

int BkGiant::fn_8017FA78() {
    switch (m_setData.weaponType) {
    case 0:
        return 4;
    case 1:
        return 5;
    case 2:
        return 6;
    }
    return fn_8017E14C();
}

int BkGiant::fn_8019B4D0() const {
    return 8;
}

int BkGiant::fn_80180C58() const {
    return 9;
}

int BkGiant::fn_8019B4D8() {
    return 3;
}

/* With the guard set, an attack with bit 6 of its flags that comes from within 135 degrees of
 * the front turns the enemy towards the attacker and is blocked (result 5 at 0x54 of the
 * parameter). Otherwise attacks with bit 3 restart the hit counter's timer and count. */
void BkGiant::fn_801A8020(AttackCallbackParam *param) {
    boost::shared_ptr<CharaColliAttack> attack(param->field_0x0);
    if (attack) {
        if (m_setData.guard != 0 && (attack->field_0x40 & 0x40) &&
            fn_8000A980(fn_8019B184(m_enemy, &param->field_0x34)) < 0.75f * lbl_805FAD38) {
            fn_8017C684(this)->y = fn_8019B1D8(this, param->field_0x34);
            fn_8017B83C()->Set(5);
            fn_8019AA40(this, 0x602F, true);
            param->field_0x54 = 5;
            return;
        }
        if (attack->field_0x40 & 0x8) {
            field_0x2A4 = 0.0f;
            field_0x2A0++;
        }
    }
    EnemyStatusCommon::fn_801A8020(param);
}

int BkGiant::fn_80191A58() {
    int id = 0x5D;
    if (m_setData.weaponType >= 1) {
        id = 0x5E;
    }
    return id;
}

void BkGiant::fn_801834D4() {
    Fn8040Matrix34 *matrix = fn_8019448C(m_enemy->m_parameter->fn_80192B58());
    if (matrix != 0) {
        fn_8019AA40(this, 0x600A, true);
        fn_801A1ED8(matrix, 0x23D);
    }
}

void BkGiant::fn_801812C8() {
    EnemyDispCommon::fn_801812C8();
    fn_8019AA40(this, 0x602E, true);
}

BkGiantTask::BkGiantTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : EnemyTemplate<BkGiant, BkGiantAI>(parent, owner) {
    m_enemy = this;
    m_name = s_name;
}

/* Not matching: the original calls the EnemyTemplate destructor; ours expands it (61 words
 * against 36). Turning auto_inline on around ~BkGiant, as GunBigfoot.cpp does for ~GunBigfoot,
 * would fix this one, but EnemyTemplate's destructor would then expand ~BkGiant, which the
 * original calls. */
BkGiantTask::~BkGiantTask() {}

} // namespace BkGiant

/* Label callback of the AppearType, WeaponType, OffsetPos_Y and guard entries: the labels of
 * the two types (recording the appear type), the entry's own name for OffsetPos_Y with the DROP
 * appear type, and "Guard : OFF" or the entry's own name for the guard. */
extern "C" const char *fn_80288618(UnkParamCursor_800CBC20 *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 7:
        // m_value indexes the labels unchecked: it assumes the editor keeps the value in range.
        s_appearType = cursor->m_value;
        return BkGiant::s_appearTypeLabels[cursor->m_value];
    case 8:
        return BkGiant::s_weaponTypeLabels[cursor->m_value];
    case 9:
        if (s_appearType == 1) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 10:
        if (cursor->m_value == 0) {
            return "Guard : OFF";
        }
        return cursor->m_params[cursor->m_index].name;
    }
    return "";
}

extern "C" void fn_802885B8() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(RESOURCE_BK_GIANT, new ResourceOneFile("enemy/BkGiantData.one", false));
}

extern "C" void fn_80288590() {
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_BK_GIANT);
}

void BkGiant::BkGiantTask::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new BkGiantTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), owner);
}

bool BkGiant::BkGiant::fn_801A84AC() {
    return false;
}
