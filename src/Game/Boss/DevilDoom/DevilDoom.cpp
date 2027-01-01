/* DevilDoom (class name from RTTI; the gadget's descriptor is "DEVIL_DOOM"): the boss task of the
 * DEVIL_DOOM gadget. Its Init sets up the variables and hands eighteen control units to them. The
 * descriptor's first hook registers the boss resource file "enemy/boss/DevilDoomOne.one" under key
 * 0x16 and fetches the launcher, the second releases both (behaviour inferred). The linker keeps
 * this file's copies of the inline constructors and destructor of the variables and of their
 * parameter block and array entries, of the inline DevilDoomModeCtrlUnit constructor, and of the
 * inline constructors of four of the units Init creates and of their base
 * DevilDoomCtrlUnit_AttackCallbackEye. File name inferred from the class. Method names marked
 * "(name inferred)" are not original. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Boss/BossCtrl.h"
#include "Game/Common/AttackKind.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/DevilDoom/DevilDoom.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/DevilDoom/DevilDoomCtrlUnit.h"
#include "Game/Boss/DevilDoom/DevilDoomVarParam.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Effect/EffectLauncherPJS.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Collision/RangeSphereShape.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/Target.h"
#include "boost/shared_ptr.hpp"

using SonicteamUSA::System::Range::RangeDesc;
using SonicteamUSA::System::Range::RangeSphereShape;

void DevilDoom::Initialize() {
    ResourceManager::Instance()->Register(
        RESOURCE_BOSS, new ResourceOneFile("enemy/boss/DevilDoomOne.one", false));
    g_bossEffectLaunchInfo = GetEffectLauncher(EFFECT_LAUNCHER_BOSS);
}

void DevilDoom::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BOSS);
    g_bossEffectLaunchInfo.reset();
}

DevilDoom::DevilDoom(Task *parent, SetAdapter *owner, bool startInWait)
    : BossRootTask(parent, owner, startInWait, &m_varParam) {}

void DevilDoom::Create(SetAdapter *owner) {
    new DevilDoom(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner, false);
}

extern "C" void fn_8030C568(void) {}

/* In the original's .bss, the records for the destructors of the resource manager's and the task
 * manager's static objects come before the spheres. A file gets a record where it first calls the
 * manager's accessor, so these objects are defined after the hooks and Create. */
static RangeSphereShape s_sphere0(Vector3(0.0f, 0.0f, 0.0f), 10.0f);
static RangeSphereShape s_sphere1(Vector3(0.0f, 0.0f, 0.0f), 35.0f);
static Vector3 s_vector0(0.0f, 0.0f, 0.0f);

/* The boss parameter tables that Init hands to the variables (see BossVarParam.h). */
static const RangeDesc s_recordData0[] = {
    {{RANGE_SPHERE, &s_sphere0}, 0x100000, 1027},
    {{0, 0}, 0, 0},
};

static const RangeDesc s_recordData1[] = {
    {{RANGE_SPHERE, &s_sphere0}, 0x100000, 1017},
    {{0, 0}, 0, 0},
};

static const RangeDesc s_recordData2[] = {
    {{RANGE_SPHERE, &s_sphere1}, 0x80, 1001},
    {{0, 0}, 0, 0},
};

static BossCollisionDesc s_records[] = {
    {s_recordData0, -1, CULLING_GROUP_BOSS, 1.0f, ATTACK_LEVEL_1, ATTACK_KIND_BODY, false,
     ATTACK_LEVEL_1, true},
    {s_recordData1, -1, CULLING_GROUP_BOSS, 1.0f, ATTACK_LEVEL_1, ATTACK_KIND_BODY, false,
     ATTACK_LEVEL_1, true},
    {s_recordData2, -1, CULLING_GROUP_BOSS, 1.0f, ATTACK_LEVEL_1, ATTACK_KIND_BODY, false,
     ATTACK_LEVEL_1, true},
    {0, -1, 0, 1.0f, ATTACK_LEVEL_6, 0, false, ATTACK_LEVEL_6, false},
};

static BossTargetDesc s_record2[] = {
    {Target::Status::Homing | Target::Status::Weapon | Target::Status::LookAt, 1027, &s_vector0},
    {Target::Status::Homing | Target::Status::Weapon | Target::Status::LookAt, 1017, &s_vector0},
    {0, 0, 0},
};

static BossParamTable s_paramTable = {DevilDoomFile::DEVILDOOM_DFF,
                                      DevilDoomFile::DEVILDOOM_BON,
                                      DevilDoomFile::DEVILDOOMMTN_MTP,
                                      1,
                                      2,
                                      s_records,
                                      s_record2,
                                      0};

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_END},
};

void DevilDoom::Init() {
    ReadOwner();
    m_varParam.m_paramTable = &s_paramTable;
    new BossCtrl(this, &m_varParam);

    /* Two statements: the original stores m_fullHp and loads it back for m_hp, which a
     * chained assignment does not do. */
    m_varParam.m_fullHp = 200.0f;
    m_varParam.m_hp = m_varParam.m_fullHp;
    m_varParam.m_effectLaunchInfo = g_bossEffectLaunchInfo;
    m_varParam.field_0x1BC = g_zeroVector;

    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_AttackCallbackEyeR(&m_varParam, 0));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_AttackCallbackEyeL(&m_varParam, 1));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_AttackCallbackChest(&m_varParam, 2));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_GetStatus(&m_varParam));
    m_varParam.AddCtrlUnit(new DevilDoomModeCtrlUnit(&m_varParam));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_Move(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_DispGauge(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckEvent(&m_varParam));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_FixLookCharCamera(&m_varParam));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_AdjustEye(&m_varParam));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_AdjustNeck(&m_varParam));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_CheckInterrupt(&m_varParam));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_BallControl(&m_varParam));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_WingControl(&m_varParam));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_Cloud(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckFirstDamage(&m_varParam, 421, 0));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_CheckMotionAttribute(&m_varParam));
    m_varParam.AddCtrlUnit(new DevilDoomCtrlUnit_AdjustTarget(&m_varParam));

    if (m_startInWait) {
        m_varParam.m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
    } else {
        m_varParam.m_nextMode = DevilDoomModeCtrlUnit::MODE_START;
    }
}

DevilDoom::~DevilDoom() {}

GadgetTypeInfo g_devilDoomGadgetTypeInfo = {
    "DEVIL_DOOM",
    DevilDoom::Initialize,
    DevilDoom::Finalize,
    DevilDoom::Create,
    fn_8030C568,
    0,
    0xBE,
    2,
    0,
    10,
    s_paramInfo,
};
