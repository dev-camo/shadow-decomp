/* EggShadowAndroid, the EGG_SHADOWANDROID enemy: the enemy part, its belt task and its gadget task
 * (class names from RTTI); original filename unknown. Functions are defined in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/EggShadowAndroid.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/EffectElement.h"
#include "Game/EnemyCharInfo.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/LockonTarget.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerManage.h"
#include "Game/ResourceOneFile.h"
#include "Game/TestEffBelt.h"
#include "Game/UnkEnemyParaData_8017B8E4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80078C88.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_801A1FA0.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkTaskManager_8001C4F8.h"

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

extern "C" {
const char *fn_8029C2D4(UnkParamCursor_800CBC20 *cursor);
void fn_8029C274();
void fn_8029C24C();
}

namespace EggShadowAndroid {

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). The two
 * groups in .sdata are written: the constructor stores motion ids from the pack in their first
 * entries. */
const UnkEnemyParaEntry_800C9178 lbl_805F8628[1] = {
    {103, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8630[1] = {
    {106, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8638[1] = {
    {104, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8640[1] = {
    {136, -1, -1, 5, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804FB9C0[2] = {
    {108, -1, -1, 20, 2},
    {109, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804FB9D0[2] = {
    {110, -1, -1, 10, 0},
    {111, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8648[1] = {
    {113, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8650[1] = {
    {127, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8658[1] = {
    {128, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8660[1] = {
    {129, -1, -1, 10, 0},
};
UnkEnemyParaEntry_800C9178 lbl_805EB588[1] = {
    {3, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804FB9E0[3] = {
    {67, -1, -1, 0, 0},
    {68, -1, -1, 0, 2},
    {69, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804FB9F8[3] = {
    {70, -1, -1, 0, 0},
    {71, -1, -1, 0, 2},
    {72, -1, -1, 0, 0},
};
UnkEnemyParaEntry_800C9178 lbl_805EB590[1] = {
    {2, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8668[1] = {
    {130, -1, -1, 0, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804FBA10[15] = {
    {lbl_805F8628, 1, -3}, {lbl_805F8630, 1, -3}, {lbl_805F8638, 1, -3}, {lbl_805F8640, 1, -3},
    {lbl_804FB9C0, 2, -3}, {lbl_804FB9D0, 2, -3}, {lbl_805F8648, 1, -3}, {lbl_805F8650, 1, -3},
    {lbl_805F8658, 1, -3}, {lbl_805F8660, 1, -3}, {lbl_805EB588, 1, -3}, {lbl_804FB9E0, 3, -3},
    {lbl_804FB9F8, 3, -3}, {lbl_805EB590, 1, -3}, {lbl_805F8668, 1, -3},
};
UnkEnemyParaData_8017B8E4 lbl_805EB598 = {lbl_804FBA10, 15};

const char *EggShadowAndroidTask::s_name = "EggShadowAndroid";

static const char *s_appearTypeLabels[2] = {
    "AppearType : STAND",
    "AppearType : OFFSET",
};

static GadgetParamInfo s_paramInfo[] = {
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_8029C2D4, 0},
    {4, "OffsetPos_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8029C2D4, 0},
    {4, "OffsetPos_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8029C2D4, 0},
    {4, "OffsetPos_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_8029C2D4, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

GadgetTypeInfo lbl_80552BB0 = {
    "EGG_SHADOWANDROID",
    fn_8029C274,
    fn_8029C24C,
    EggShadowAndroidTask::Create,
    0,
    0,
    0x7A,
    2,
    0,
    5,
    s_paramInfo,
};

/* The model part and the model resource index of the display model. */
const Unk801A35ACEntry lbl_805F8670[1] = {
    {3, -1},
};

/* The colour of the belt (constructed at startup). */
static UnkDebugColor_802E0E84 s_beltColor = UnkDebugColor_802E0E84(0x7F, 0x40, 0);

Belt::Belt(Task *parent, EggShadowAndroid *owner, float width) : Task(parent), m_owner(owner) {
    m_name = "Android Belt";
    m_belt = new Test::EffBelt(60, s_beltColor, width);
    if (m_owner != NULL) {
        m_owner->fn_8029C7D0();
    }
}

Belt::~Belt() {
    if (m_belt != NULL) {
        m_belt->Finish();
    }
    if (m_owner != NULL) {
        m_owner->fn_8029C764();
    }
}

/* Drops the belt once fn_8004EAC0 reports it gone and finishes the task without one; otherwise
 * adds the position of the owner's model frame 1 as the next point. The owner is not tested here,
 * unlike in the constructor and destructor: the owner's destructor clears the belt through
 * fn_8029D83C, so this path only runs while the owner exists. The original tests the belt a second
 * time on the else path. */
void Belt::Update(float dt) {
    if (m_belt != NULL && !fn_8004EAC0(m_belt)) {
        m_belt = NULL;
    }
    if (m_belt == NULL) {
        Finish();
    } else if (m_belt != NULL) {
        m_belt->AddPoint(fn_8040FB08(m_owner->fn_8019448C(1)));
    }
}

/* Leaves m_owner set, so ~Belt calls fn_8029C764 on the owner once more when the task is
 * destroyed. The owner's destructor reaches this through fn_8029C97C, so that later call can
 * reach an owner that has already been destroyed (original behaviour, read from the code). */
void Belt::fn_8029D83C() {
    if (m_belt != NULL) {
        m_belt->Stop();
        m_belt = NULL;
    }
    if (m_owner != NULL) {
        m_owner->fn_8029C764();
    }
}

EggShadowAndroid::EggShadowAndroid()
    : EnemyWalkerCommon(ENEMY_EGG_SHADOW_ANDROID), field_0x2A4(NULL), field_0x2A8(false),
      field_0x324(false) {
    m_enemy = this;
    field_0x29C = 0;
    field_0x2A0 = fn_8040EA90(5) + 2;
    unsigned int motion =
        UnkResourceManager_800122D4::Instance()->GetMotionId(RESOURCE_EGG_SHADOW_ANDROID, 7);
    lbl_805EB588[0].field_0x0 = motion + 2;
    lbl_805EB590[0].field_0x0 = motion + 1;
    fn_8019B4BC(&lbl_805EB598);
    fn_8040B6F8(&field_0x2C4);
    fn_8040B6F8(&field_0x2F4);
}

/* Matching workaround: auto_inline around this destructor. The original's EggShadowAndroidTask
 * destructor calls EnemyTemplate's, which calls this one. With the stock GC/2.7 compiler and
 * -inline noauto, EggShadowAndroidTask's expands EnemyTemplate's (61 words against 36) unless
 * auto_inline is on here. Defining this destructor inline gives the same code but moves it out of
 * the original's function order. A tooling constraint, not a claim about the original source;
 * revisit if the original's inline settings for this file are established. */
#pragma auto_inline on
EggShadowAndroid::~EggShadowAndroid() {
    fn_8029C97C();
}
#pragma auto_inline reset

void EggShadowAndroid::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
}

void EggShadowAndroid::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &m_setData, sizeof(m_setData));
    if (m_setData.appearType == 1) {
        fn_8017C690(this)->x += m_setData.offsetX;
        fn_8017C690(this)->y += m_setData.offsetY;
        fn_8017C690(this)->z += m_setData.offsetZ;
    }
}

void EggShadowAndroid::fn_801A7FA0() {
    if (m_setData.appearType == 1 && !m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
        m_status->fn_8017B718(1);
        m_status->fn_8017B710(0);
    } else {
        m_status->fn_8017B718(0);
        m_status->fn_8017B710(1);
    }
}

void EggShadowAndroid::fn_801919C0() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    /* Matching workaround: the first call takes the key from a local. Reading the member in both
     * calls gives this, resources and packId each other's registers (eight words). A getter that
     * returns the enum gives the original's code at both uses, but no copy of one is known. Revisit
     * if one is found. */
    const UnkResourceKey key = m_enemy->m_resourceKey;
    unsigned int packId = resources->GetPackId(key, 5);
    int shadowKey = UnkManager_80078C88Singleton::Instance()->GetResourceKey(12);
    unsigned int motionId = resources->GetMotionId(shadowKey, "SHADOW.MTP");
    EnemyDispCommon::field_0x14 = fn_802CDB08(
        m_enemy->m_resourceKey, Unk801A35ACDescriptor(lbl_805F8670, 1), packId, motionId);
}

void EggShadowAndroid::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
}

void EggShadowAndroid::fn_8019B3A8(float dt) {
    EnemyWalkerCommon::fn_8019B3A8(dt);
    if (fn_8017B6F8() == 5 || fn_8017B6F8() == 6 || fn_8017B6F8() == 7 || fn_8017B6F8() == 8 ||
        fn_8017B6F8() == 9) {
        field_0x324 = true;
    } else {
        field_0x324 = false;
    }
    if (!field_0x2B4.expired()) {
        fn_8040C148(&field_0x2C4, fn_8019448C(1));
        // The head offset (1.2 and -1.6 one unit low in the last place), as in PlayerShadowMotion.
        fn_8040B59C(&field_0x2C4, Fn8040Vector3(0.0f, 1.1999999f, -1.5999999f));
    }
    if (!field_0x2BC.expired()) {
        Fn8040Vector3 direction(fn_8040CEE8(*fn_8028F324(this)));
        Fn8040Vector2 angles = fn_8040F760(direction);
        fn_8040B6F8(&field_0x2F4);
        fn_8040B59C(&field_0x2F4, fn_8040FB08(fn_8019448C(1)));
        fn_8040B59C(&field_0x2F4, fn_8040CDA8(&direction, 5.0f));
        fn_8040B848(&field_0x2F4, angles.y);
        fn_8040B884(&field_0x2F4, angles.x);
    }
}

void EggShadowAndroid::fn_801A833C(float dt) {
    EnemyStatusCommon::fn_801A833C(dt);
    field_0x2A8 = false;
}

void EggShadowAndroid::fn_8019B408(EnemyMotionEventArg &event) {
    EnemyDispCommon::fn_8019B408(event);
    if (event.field_0x0 == 0x5000) {
        // Unlike EggLastMech's handler, this one does not test the payload for null: it assumes
        // that the model's 0x5000 events carry one.
        const int *data = static_cast<const int *>(event.field_0x4);
        if (data[0] == 2) {
            if (data[1] == 100) {
                fn_8029CE00();
                if (++field_0x29C > 7) {
                    field_0x29C = 0;
                }
            } else if (data[1] == 101) {
                fn_8029CC48();
            }
        }
    }
}

/* Both paths return true, as in the original. */
bool EggShadowAndroid::fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {
    if (EnemyDispCommon::fn_8019B40C(event)) {
        return true;
    }
    return true;
}

void EggShadowAndroid::fn_8029CE00() {
    field_0x328 = boost::shared_ptr<Weapon::LockonTarget>(new Weapon::LockonTarget());
    if (field_0x328) {
        boost::weak_ptr<CharInfo> target =
            fn_800A8A7C(UnkManager_80074194::Instance(), fn_8017C690(this));
        if (!target.expired()) {
            boost::shared_ptr<CharInfo> character = target.lock();
            boost::shared_ptr<Player::PlayerBase> player =
                boost::dynamic_pointer_cast<Player::PlayerBase>(character);
            if (player && player->field_0x24C != 0) {
                field_0x328->fn_80061054(player->field_0x24C->fn_80206574());
                field_0x328->fn_80060F70();
                fn_8019AA40(this, 0x605D, true);
            }
        }
    }
}

void EggShadowAndroid::fn_8029CDD0() {
    if (field_0x328) {
        field_0x328.reset();
    }
}

void EggShadowAndroid::fn_8029CC48() {
    if (field_0x328) {
        Fn8040Matrix34 *frame = fn_8019448C(field_0x29C * 1000 + 1000);
        if (frame) {
            Fn8040Vector3 position;
            fn_8040FAA0(&position, frame);
            Fn8040Vector3 direction(0.0f, 0.0f, -1.0f);
            direction = fn_8040B618(*frame, direction);
            UnkParams_80051D10 params(boost::weak_ptr<CharInfo>(fn_8017D014(m_enemy)), field_0x328,
                                      1, position, direction, lbl_805E07A0);
            lbl_8051DDA0.create(&params);
            fn_8019AA40(this, 0x605E, true);
        }
        field_0x328.reset();
    }
}

float EggShadowAndroid::fn_8019B4E8() const {
    return 8.0f;
}

int EggShadowAndroid::fn_8017E14C() const {
    if (--field_0x2A0 < 0) {
        field_0x2A0 = fn_8040EA90(5) + 2;
        return (fn_8040EA90(255) & 1) ? 1 : 2;
    }
    return 0;
}

int EggShadowAndroid::fn_8017EE98() {
    return 3;
}

int EggShadowAndroid::fn_8019B4C8() {
    return 4;
}

int EggShadowAndroid::fn_8018019C() const {
    return 0;
}

int EggShadowAndroid::fn_8017FA78() {
    return 10;
}

int EggShadowAndroid::fn_8019B4D0() const {
    return fn_8017B780() == 0 ? 11 : 12;
}

int EggShadowAndroid::fn_80180C58() const {
    return 14;
}

float EggShadowAndroid::fn_8019B4E0() const {
    if (field_0x324) {
        return 0.0f;
    }
    return EnemyParamCommon::fn_8019B4E0();
}

void EggShadowAndroid::fn_801A8020(AttackCallbackParam *param) {
    boost::shared_ptr<CharaColliAttack> attack(param->field_0x0);
    if (attack->field_0x40 & 8) {
        field_0x2A8 = true;
    }
    u32 mask = 0xBF4;
    if (!field_0x2B0.Test(0)) {
        mask |= 8;
    }
    if (mask & attack->field_0x40) {
        EnemyStatusCommon::fn_801A8020(param);
        return;
    }
    param->field_0x54 = 5;
}

int EggShadowAndroid::fn_80191A58() {
    return fn_801A2030() ? 0x6D : 0x67;
}

void EggShadowAndroid::fn_8029C9BC() {
    if (field_0x2A4 == NULL) {
        field_0x2A4 = new Belt(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), this, 5.0f);
    }
}

void EggShadowAndroid::fn_8029C97C() {
    if (field_0x2A4 != NULL) {
        field_0x2A4->fn_8029D83C();
        field_0x2A4 = NULL;
    }
}

/* fn_8029C8DC and fn_8029C7D0 start effects 0x23 and 0x24 on the matrices at 0x2C4 and 0x2F4
 * unless they are already running. They dereference the locked character info without testing
 * it, assuming the enemy's own character info is alive while the enemy is. */
void EggShadowAndroid::fn_8029C8DC() {
    if (field_0x2B4.expired()) {
        field_0x2B4 = fn_801D2C28(0, &field_0x2C4, 0x23, fn_8017D014(this).lock()->field_0x60 + 1);
    }
}

void EggShadowAndroid::fn_8029C870() {
    if (!field_0x2B4.expired()) {
        field_0x2B4.lock()->SetFlags(Effect::System::ELEMENT_STOP_REQUESTED);
        field_0x2B4.reset();
    }
}

void EggShadowAndroid::fn_8029C7D0() {
    if (field_0x2BC.expired()) {
        field_0x2BC = fn_801D2C28(0, &field_0x2F4, 0x24, fn_8017D014(this).lock()->field_0x60 + 1);
    }
}

void EggShadowAndroid::fn_8029C764() {
    if (!field_0x2BC.expired()) {
        field_0x2BC.lock()->SetFlags(Effect::System::ELEMENT_STOP_REQUESTED);
        field_0x2BC.reset();
    }
}

bool EggShadowAndroid::fn_8029C75C() {
    return field_0x2A8;
}

} // namespace EggShadowAndroid

extern "C" Fn8040Vector3 *fn_8029C750(Enemy *enemy) {
    return &enemy->m_charInfo->field_0x24;
}

namespace EggShadowAndroid {

void EggShadowAndroid::fn_8029C648() {
    UnkBitFlagArray<3> flags;
    if (field_0x2AC.Test(0)) {
        flags.Set(2);
    }
    if (field_0x2AC.Test(1)) {
        flags.Set(0x1D);
    }
    AddVector(fn_8029C750(this), Fn8040Vector3(0.0f, -320.0f, 0.0f));
    fn_80093728(fn_8017C690(this), fn_8028F324(this), fn_8029C750(this),
                Fn8040Vector3(0.0f, 1.0f, 0.0f), &flags, fn_8017C3B0(this));
    fn_8040CE60(fn_8029C750(this));
}

EggShadowAndroidTask::EggShadowAndroidTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : EnemyTemplate<EggShadowAndroid, EggShadowAndroidAI>(parent, owner) {
    m_enemy = this;
    m_name = s_name;
}

EggShadowAndroidTask::~EggShadowAndroidTask() {}

} // namespace EggShadowAndroid

/* Label callback of the AppearType and OffsetPos entries: the label of the AppearType value
 * (recording it), and the entry names of the OffsetPos entries for the OFFSET appear type. */
extern "C" const char *fn_8029C2D4(UnkParamCursor_800CBC20 *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 7:
        // m_value indexes the two labels unchecked: it assumes the editor keeps AppearType at 0
        // or 1.
        s_appearType = cursor->m_value;
        return EggShadowAndroid::s_appearTypeLabels[cursor->m_value];
    case 8:
    case 9:
    case 10:
        if (s_appearType == 1) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    }
    return "";
}

extern "C" void fn_8029C274() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(RESOURCE_EGG_SHADOW_ANDROID,
                        new ResourceOneFile("enemy/EggShadowAndroidData.one", false));
}

extern "C" void fn_8029C24C() {
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_EGG_SHADOW_ANDROID);
}

void EggShadowAndroid::EggShadowAndroidTask::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new EggShadowAndroidTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), owner);
}
