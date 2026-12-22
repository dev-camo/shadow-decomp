/* BlackBull0210 (class name from RTTI; the gadget's descriptor is "BLACK_BULL_0210"): the boss
 * task of a Black Bull battle. The descriptor's first hook registers the boss resource file
 * "enemy/boss/BlackBull0210One.one" under key 0x16 and fetches the launcher, the second releases
 * both (behaviour inferred). The file also defines the constructor of the variables that both
 * Black Bull bosses share (BlackBullVarParam). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/BlackBull0210.h"
#include "Game/BossCtrl.h"
#include "Game/BossCtrlUnit.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PJSLauncher.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManagerUser.h"
#include "Game/UnkSphere_80035CEC.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/shared_ptr.hpp"

extern "C" void fn_802333DC(void) {
    UnkResourceManager_800122D4::Instance()->Register(
        RESOURCE_BOSS, new ResourceOneFile("enemy/boss/BlackBull0210One.one", false));
    lbl_805F0240 = fn_801D2CA4(3);
}

extern "C" void fn_802333AC(void) {
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_BOSS);
    lbl_805F0240.reset();
}

BlackBullVarParam::BlackBullVarParam() {
    field_0x74 = 0.55f;
    field_0x78 = 1.2f;
    field_0x7C = 20.0f;
    field_0x80 = 1.5f;
    field_0x84 = 1.5f;
    field_0x88 = 10.0f;
    field_0x8C = 5.0f;
    field_0x90 = 0.5f;
    field_0x94 = 500;
    field_0x98 = 3;
    field_0x9C = 3.0f;
    field_0xA0 = 2.0f;
    field_0xA4 = 200.0f;
    field_0xA8 = 10.0f;
    field_0xAC = 0.0f;
    field_0xB0 = 80.0f;
    field_0xB4 = 300.0f;
    field_0xB8 = 200.0f;
    field_0xBC = 15.0f;
    field_0xC0 = 40.0f;
    field_0xC4 = 3;
    field_0xC8 = 80.0f;
    field_0xCC = 20.0f;
    field_0xD0 = 180.0f;
    field_0xD4 = 700.0f;
    field_0xD8 = 50.0f;
    field_0xDC = 280.0f;
    field_0xE0 = 30.0f;
    field_0xE4 = 40.0f;
    field_0xE8 = 10.0f;
    field_0xEC = 5.0f;
    field_0xF0 = 30.0f;
    field_0xF4 = 100.0f;
    field_0xF8 = 500.0f;
    m_charInfo = boost::shared_ptr<BossCharInfo>(new BossCharInfo(0xA8));
    field_0x16C = -31.0f;
    field_0x170 = 1;
    field_0x171 = 1;
    field_0x168 = 0;
    field_0x169 = 0;
    field_0x120 = 0;
    field_0x121 = 0;
    field_0x122 = 0;
    field_0x123 = 1;
    field_0x172 = 0;
    field_0x125 = 0;
    field_0x124 = 0;
    field_0x17C = 0;
    field_0x174 = 0.0f;
    field_0x178 = 0.0f;
    field_0x180 = -1;
    field_0x184 = 0;
}

BlackBull0210VarParam::BlackBull0210VarParam() {
    field_0x18C = -1;
}

BlackBull0210::BlackBull0210(Task *parent, UnkGadgetOwner_800C9CD0 *owner, bool flag)
    : BossRootTask(parent, owner, flag, &m_varParam) {}

void BlackBull0210::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new BlackBull0210(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), owner, false);
}

extern "C" void fn_80232CA8(void) {}

/* In the original's .bss, the records for the destructors of the resource manager's and the task
 * manager's static objects come before the spheres. A file gets a record where it first calls the
 * manager's accessor, so these objects are defined after the hooks and Create. */
static UnkSphere_80035CEC s_sphere0(Fn8040Vector3(0.0f, -10.0f, 0.0f), 45.0f);
static UnkSphere_80035CEC s_sphere1(Fn8040Vector3(0.0f, 0.0f, 0.0f), 25.0f);
static UnkSphere_80035CEC s_sphere2(Fn8040Vector3(0.0f, 0.0f, 0.0f), 15.0f);
static Fn8040Vector3 s_vector0(0.0f, 0.0f, 0.0f);
static Fn8040Vector3 s_vector1(0.0f, 0.0f, 0.0f);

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

static UnkBossParamRecord3 s_record3 = {&s_vector1, 50.0f};

static UnkBossParamTable s_paramTable = {3, 4, 5, 1, 2, s_records, s_record2, &s_record3};

static GadgetParamInfo s_paramInfo[] = {
    {0},
};

void BlackBull0210::Init() {
    ReadOwner();
    m_varParam.field_0x4 = &s_paramTable;
    new BossCtrl(this, &m_varParam);

    m_varParam.field_0x8 = 80.0f;
    if (lbl_8057D6A0.field_0x38.rom == 5) {
        m_varParam.field_0x8 = 40.0f;
    }
    m_varParam.field_0xD8 = m_varParam.field_0xCC;
    m_varParam.field_0xAC = 45.0f;
    m_varParam.field_0x24 = m_varParam.field_0x8;
    m_varParam.field_0x6C = lbl_805F0240;
    m_varParam.field_0xFC = m_varParam.field_0x108 = m_varParam.m_charInfo->m_position;
    m_varParam.field_0x123 = 1;

    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_AttackCallbackBody(&m_varParam, 0));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_AttackCallbackEye(&m_varParam, 1));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_AttackCallbackOther(&m_varParam, 2));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_GetStatus(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBull0210ModeCtrlUnit(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_Move(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_AdjustEye(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_AdjustNeck(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBull0210CtrlUnit_MoveMotion(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackBull0210CtrlUnit_FixLookCharCamera(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckFirstDamage(&m_varParam, 165, 2));
    m_varParam.AddCtrlUnit(new BlackBullCtrlUnit_CheckMotionAttribute(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_DispGauge(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckEvent(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_Shadow(&m_varParam, m_varParam.field_0xE4));

    if (field_0x31) {
        m_varParam.field_0x14 = 2;
    } else {
        m_varParam.field_0x14 = 14;
    }
}

BlackBull0210::~BlackBull0210() {}

GadgetTypeInfo lbl_80547374 = {
    "BLACK_BULL_0210",
    fn_802333DC,
    fn_802333AC,
    BlackBull0210::Create,
    fn_80232CA8,
    0,
    0xB4,
    2,
    0,
    10,
    s_paramInfo,
};
