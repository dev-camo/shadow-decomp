/* BlackBull0210 (class name from RTTI; the gadget's descriptor is "BLACK_BULL_0210"): the boss task
 * of a Black Bull battle. The descriptor's first hook registers the boss resource file
 * "enemy/boss/BlackBull0210One.one" under key RESOURCE_BOSS and fetches the launcher, the second
 * releases both (behaviour inferred). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Boss/BlackBull/BlackBull0210.h"
#include "Game/Common/AttackKind.h"
#include "Game/Boss/BossCtrl.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossFile.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Effect/EffectLauncherPJS.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/GameState/GameState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Collision/RangeSphereShape.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/Target.h"
#include "boost/shared_ptr.hpp"

using SonicteamUSA::System::Range::RangeDesc;
using SonicteamUSA::System::Range::RangeSphereShape;

void BlackBull0210::Initialize() {
    ResourceManager::Instance()->Register(
        RESOURCE_BOSS, new ResourceOneFile("enemy/boss/BlackBull0210One.one", false));
    g_bossEffectLaunchInfo = GetEffectLauncher(EFFECT_LAUNCHER_BOSS);
}

void BlackBull0210::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BOSS);
    g_bossEffectLaunchInfo.reset();
}

void BlackBull0210::Create(SetAdapter *owner) {
    new BlackBull0210(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner, false);
}

extern "C" void fn_80232CA8(void) {}

/* In the original's .bss, the records for the destructors of the resource manager's and the task
 * manager's static objects come before the spheres. A file gets a record where it first calls the
 * manager's accessor, so these objects are defined after the hooks and Create. */
static RangeSphereShape s_sphere0(Vector3(0.0f, -10.0f, 0.0f), 45.0f);
static RangeSphereShape s_sphere1(Vector3(0.0f, 0.0f, 0.0f), 25.0f);
static RangeSphereShape s_sphere2(Vector3(0.0f, 0.0f, 0.0f), 15.0f);
static Vector3 s_vector0(0.0f, 0.0f, 0.0f);
static Vector3 s_vector1(0.0f, 0.0f, 0.0f);

/* The boss parameter tables that Init hands to the variables (see BossVarParam.h). */
static const RangeDesc s_recordData0[] = {
    {{RANGE_SPHERE, &s_sphere0}, 0x80, 5100},
    {{0, 0}, 0, 0},
};

static const RangeDesc s_recordData1[] = {
    {{RANGE_SPHERE, &s_sphere1}, 0x80, 5011},
    {{0, 0}, 0, 0},
};

static const RangeDesc s_recordData2[] = {
    {{RANGE_SPHERE, &s_sphere2}, 0, 5042},
    {{RANGE_SPHERE, &s_sphere2}, 0, 5045},
    {{0, 0}, 0, 0},
};

static BossCollisionDesc s_records[] = {
    {s_recordData0, -1, CULLING_GROUP_BOSS, 1.0f, ATTACK_LEVEL_1, ATTACK_KIND_BODY, true,
     ATTACK_LEVEL_1, true},
    {s_recordData1, -1, CULLING_GROUP_BOSS, 1.0f, ATTACK_LEVEL_1, ATTACK_KIND_BODY, true,
     ATTACK_LEVEL_1, true},
    {s_recordData2, -1, CULLING_GROUP_BOSS, 1.0f, ATTACK_LEVEL_1, ATTACK_KIND_BODY, false,
     ATTACK_LEVEL_1, true},
    {0, -1, 0, 1.0f, ATTACK_LEVEL_6, 0, false, ATTACK_LEVEL_6, false},
};

static BossTargetDesc s_record2[] = {
    {Target::Status::Weapon, 5100, &s_vector0},
    {Target::Status::Homing | Target::Status::Weapon | Target::Status::LookAt, 5012, &s_vector0},
    {Target::Status::Weapon, 5042, &s_vector0},
    {Target::Status::Weapon, 5045, &s_vector0},
    {0, 0, 0},
};

static BossPushSphereDesc s_record3 = {&s_vector1, 50.0f};

static BossParamTable s_paramTable = {BlackBull0210File::BKBOSS2C_DFF,
                                      BlackBull0210File::BKBOSS2C_BON,
                                      BlackBull0210File::BLACKBULL0210MTN_MTP,
                                      1,
                                      2,
                                      s_records,
                                      s_record2,
                                      &s_record3};

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_END},
};

void BlackBull0210::Init() {
    ReadOwner();
    m_varParam.m_paramTable = &s_paramTable;
    new BossCtrl(this, &m_varParam);

    m_varParam.m_fullHp = 80.0f;
    if (g_gameState.buildSettings.rom == ROM_TGS) {
        m_varParam.m_fullHp = 40.0f;
    }
    m_varParam.m_params.fireExplosionRadius = m_varParam.m_params.fireBallRadius;
    m_varParam.m_params.knockOffDeflectAngle = 45.0f;
    m_varParam.m_hp = m_varParam.m_fullHp;
    m_varParam.m_effectLaunchInfo = g_bossEffectLaunchInfo;
    m_varParam.m_goalPosition = m_varParam.m_homePosition = m_varParam.m_charInfo->m_position;
    m_varParam.m_faceVelocity = 1;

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
    m_varParam.AddCtrlUnit(new BossCtrlUnit_Shadow(&m_varParam, m_varParam.m_params.shadowSize));

    if (m_startInWait) {
        m_varParam.m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
    } else {
        m_varParam.m_nextMode = BlackBullCtrlUnit::MODE_START;
    }
}

BlackBull0210::~BlackBull0210() {}

GadgetTypeInfo g_blackBull0210GadgetTypeInfo = {
    "BLACK_BULL_0210",
    BlackBull0210::Initialize,
    BlackBull0210::Finalize,
    BlackBull0210::Create,
    fn_80232CA8,
    0,
    0xB4,
    2,
    0,
    10,
    s_paramInfo,
};
