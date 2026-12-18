/* BlackBull0412 (class name from RTTI; the gadget's descriptor is "BLACK_BULL_0412"): the boss
 * task of a Black Bull battle. The descriptor's first hook registers the boss resource file
 * "enemy/boss/BlackBull0412One.one" under key 0x16 and fetches the launcher, the second releases
 * both (behaviour inferred). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/BlackBull0412.h"
#include "Game/BossCtrl.h"
#include "Game/BossCtrlUnit.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PJSLauncher.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkBossStatics.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSphere_80035CEC.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"

/* Matching workaround: placeholder storage before the spheres and after the vector, see
 * UnkBossStatics.h. */
static UnkBossStaticHead s_unkHead;
static UnkSphere_80035CEC s_sphere0(Fn8040Vector3(0.0f, -10.0f, 0.0f), 45.0f);
static UnkSphere_80035CEC s_sphere1(Fn8040Vector3(0.0f, 0.0f, 0.0f), 25.0f);
static UnkSphere_80035CEC s_sphere2(Fn8040Vector3(0.0f, 0.0f, 0.0f), 15.0f);
static Fn8040Vector3 s_vector0(0.0f, 0.0f, 0.0f);
static UnkBossStaticTail s_unkTail;

/* The boss parameter tables that Init hands to the variables (placeholder types, see
 * BossVarParam.h). */
static const UnkBossParamRecordData s_recordData0[] = {
    {0, &s_sphere0, 0x80, 5100},
    {0, 0, 0, 0},
};

static const UnkBossParamRecordData s_recordData1[] = {
    {0, &s_sphere1, 0x80, 5011},
    {0, 0, 0, 0},
};

static const UnkBossParamRecordData s_recordData2[] = {
    {0, &s_sphere2, 0, 5042},
    {0, &s_sphere2, 0, 5045},
    {0, 0, 0, 0},
};

static UnkBossParamRecord s_records[] = {
    {s_recordData0, -1, 4, 1.0f, 1, 1, 1, 1, 1},
    {s_recordData1, -1, 4, 1.0f, 1, 1, 1, 1, 1},
    {s_recordData2, -1, 4, 1.0f, 1, 1, 0, 1, 1},
    {0, -1, 0, 1.0f, 6, 0, 0, 6, 0},
};

static UnkBossParamRecord2 s_record2[] = {
    {0x800, 5100, &s_vector0},
    {0x2C00, 5012, &s_vector0},
    {0x800, 5042, &s_vector0},
    {0x800, 5045, &s_vector0},
    {0, 0, 0},
};

static UnkBossParamTable s_paramTable = {3, 4, 6, 1, 2, s_records, s_record2, 0};

static GadgetParamInfo s_paramInfo[] = {
    {0},
};

extern "C" void fn_80243C48(void) {
    UnkResourceManager_800122D4::Instance()->Register(
        0x16, new ResourceOneFile("enemy/boss/BlackBull0412One.one", false));
    lbl_805F0240 = fn_801D2CA4(3);
}

extern "C" void fn_80243C18(void) {
    UnkResourceManager_800122D4::Instance()->Remove(0x16);
    lbl_805F0240.reset();
}

UnkBlackBull0412Params_80243BC4::UnkBlackBull0412Params_80243BC4()
    : field_0x0(40.0f), field_0x4(95.0f), field_0x8(1000.0f), field_0xC(20.0f), field_0x10(-6.0f),
      field_0x14(2.0f), field_0x18(0.0f), field_0x1C(6.0f), field_0x20(2.0f), field_0x24(0.0f),
      field_0x28(15.0f) {}

BlackBull0412VarParam::BlackBull0412VarParam() {}

BlackBull0412::BlackBull0412(Task *parent, UnkGadgetOwner_800C9CD0 *owner, bool flag)
    : BossRootTask(parent, owner, flag, &m_varParam) {}

void BlackBull0412::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new BlackBull0412(fn_801EB304(fn_8001C4F8(), 14), owner, false);
}

extern "C" void fn_80243ADC(void) {}

BlackBull0412CtrlUnit::BlackBull0412CtrlUnit(BlackBull0412VarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param), m_blackBull0412Param(param) {}

/* Inline here only: the original emits this destructor as a copy that is generated with its first
 * use, which also places its vtable before the variables' one. */
inline BlackBull0412CtrlUnit::~BlackBull0412CtrlUnit() {}

void BlackBull0412::Init() {
    ReadOwner();
    m_varParam.field_0x4 = &s_paramTable;
    new BossCtrl(this, &m_varParam);

    m_varParam.field_0x8 = 80.0f;
    m_varParam.field_0xAC = 0.0f;
    m_varParam.field_0xD4 = m_varParam.field_0xB8 = 500.0f;
    m_varParam.field_0x24 = m_varParam.field_0x8;
    m_varParam.field_0x6C = lbl_805F0240;
    m_varParam.field_0xFC = m_varParam.field_0x108 = m_varParam.m_charInfo->m_position;
    m_varParam.field_0x123 = 0;

    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_AttackCallbackBody(&m_varParam, 0));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_AttackCallbackEye(&m_varParam, 1));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_AttackCallbackOther(&m_varParam, 2));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_GetStatus(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBull0412ModeCtrlUnit(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_Move(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_AdjustEye(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_AdjustNeck(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBull0412CtrlUnit_MoveMotion(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_CheckMotionAttribute(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBull0412CtrlUnit_FixLookCharCamera(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckFirstDamage(&m_varParam, 177, 2));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_DispGauge(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckEvent(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_Shadow(&m_varParam, m_varParam.field_0xE4));

    if (field_0x31) {
        m_varParam.field_0x14 = 2;
    } else {
        m_varParam.field_0x14 = 14;
    }
}

BlackBull0412::~BlackBull0412() {}

GadgetTypeInfo lbl_80548404 = {
    "BLACK_BULL_0412",
    fn_80243C48,
    fn_80243C18,
    BlackBull0412::Create,
    fn_80243ADC,
    0,
    0xB5,
    2,
    0,
    10,
    s_paramInfo,
};
