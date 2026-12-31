/* EggMeca511 (class name from RTTI; the gadget's descriptor is "EGG_MECA_0511"): the boss task of
 * an Egg Mecha battle. Its Init sets up the variables and hands seventeen control units to them
 * (those of EggMeca411 without EggMecaCtrlUnit_DispAura, plus two EggMecaCtrlUnit_Laser units). The
 * descriptor's first hook registers the boss resource file "enemy/boss/EggMecaOne.one" under key
 * 0x16 and fetches the launcher, the second releases both (behaviour inferred). Of the three Egg
 * Mecha tasks' files this one is linked first, so it keeps the copies of EggMecaVarParam's inline
 * functions and vtable. File name inferred from the class. Method names marked "(name inferred)"
 * are not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Boss/BossCtrl.h"
#include "Game/Common/AttackKind.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Boss/EggMeca/EggMeca511.h"
#include "Game/Boss/EggMeca/EggMecaCtrlUnit.h"
#include "Game/Boss/EggMeca/EggMecaVarParam.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Effect/PJSLauncher.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Collision/RangeSphereShape.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/MessageManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/Target.h"
#include "boost/shared_ptr.hpp"

using SonicteamUSA::System::Range::RangeDesc;
using SonicteamUSA::System::Range::RangeSphereShape;

static RangeSphereShape s_sphere(Vector3(0.0f, 0.0f, 0.0f), 25.0f);
static Vector3 s_unitY(0.0f, 1.0f, 0.0f);

/* The boss parameter tables that Init hands to the variables (see BossVarParam.h). */
static const RangeDesc s_recordData[] = {
    {{RANGE_SPHERE, &s_sphere}, 0x80, 30},
    {{0, 0}, 0, 0},
};

static BossCollisionDesc s_records[] = {
    {s_recordData, -1, CULLING_GROUP_BOSS, 1.0f, ATTACK_LEVEL_1, ATTACK_KIND_BODY, false,
     ATTACK_LEVEL_1, true},
    {0, EggMecaFile::EGGBOSS_CCL, CULLING_GROUP_BOSS, 1.0f, ATTACK_LEVEL_1, ATTACK_KIND_BODY, true,
     ATTACK_LEVEL_1, false},
    {0, -1, 0, 1.0f, ATTACK_LEVEL_6, 0, false, ATTACK_LEVEL_6, false},
};

static BossTargetDesc s_record2[] = {
    {Target::Status::Homing | Target::Status::Weapon | Target::Status::LookAt, 30, &s_unitY},
    {0, 0, 0},
};

static BossParamTable s_paramTable = {EggMecaFile::EGGBOSS_DFF,
                                      EggMecaFile::EGGBOSS_BON,
                                      EggMecaFile::EGGMECAMTN_MTP,
                                      1,
                                      2,
                                      s_records,
                                      s_record2,
                                      0};

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_END},
};

void EggMeca511::Initialize() {
    ResourceManager::Instance()->Register(RESOURCE_BOSS,
                                          new ResourceOneFile("enemy/boss/EggMecaOne.one", false));
    g_bossEffectLaunchInfo = GetEffectLauncher(EFFECT_LAUNCHER_BOSS);
}

void EggMeca511::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BOSS);
    g_bossEffectLaunchInfo.reset();
}

EggMeca511::EggMeca511(Task *parent, SetAdapter *owner, bool startInWait)
    : BossRootTask(parent, owner, startInWait, &m_varParam) {}

void EggMeca511::Create(SetAdapter *owner) {
    new EggMeca511(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner, false);
}

extern "C" void fn_802E9D60(void) {}

void EggMeca511::Init() {
    ReadOwner();
    m_varParam.m_paramTable = &s_paramTable;
    new BossCtrl(this, &m_varParam);

    m_varParam.m_fullHp = 200.0f;
    m_varParam.m_params.dashDistance = 200.0f;
    m_varParam.m_hp = m_varParam.m_fullHp;
    m_varParam.m_effectLaunchInfo = g_bossEffectLaunchInfo;
    m_varParam.m_destination = m_varParam.m_homePosition = m_varParam.m_charInfo->m_position;

    m_varParam.AddCtrlUnit(new EggMecaCtrlUnit_AttackCallback(&m_varParam));
    m_varParam.AddCtrlUnit(new EggMecaCtrlUnit_GetStatus(&m_varParam));
    m_varParam.AddCtrlUnit(new EggMecaModeCtrlUnit(&m_varParam));
    m_varParam.AddCtrlUnit(new EggMecaCtrlUnit_Move(&m_varParam));
    m_varParam.AddCtrlUnit(new EggMecaCtrlUnit_CheckMotionAttribute(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_DispGauge(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckEvent(&m_varParam));
    m_varParam.AddCtrlUnit(new EggMecaCtrlUnit_FixLookCharCamera(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckFirstDamage(&m_varParam, 212, 0));
    m_varParam.AddCtrlUnit(
        new EggMecaCtrlUnit_DispCanopy(&m_varParam, EggMecaFile::EGGBOSSWSHIELD_DFF));
    m_varParam.AddCtrlUnit(
        new EggMecaCtrlUnit_DispEggman(&m_varParam, EggMecaFile::EGGBOSSEGGMAN_DFF));
    m_varParam.AddCtrlUnit(new EggMecaCtrlUnit_DispEye(&m_varParam));
    m_varParam.AddCtrlUnit(new EggMecaCtrlUnit_IronBall(&m_varParam));
    m_varParam.AddCtrlUnit(new EggMecaCtrlUnit_Laser(&m_varParam, 0));
    m_varParam.AddCtrlUnit(new EggMecaCtrlUnit_Laser(&m_varParam, 1));
    m_varParam.AddCtrlUnit(new EggMecaCtrlUnit_RollUpper(&m_varParam));
    m_varParam.AddCtrlUnit(new EggMecaCtrlUnit_AdjustCircleArea(&m_varParam));

    if (m_startInWait) {
        m_varParam.m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
        m_varParam.m_battleActive = 1;
    } else {
        m_varParam.m_nextMode = EggMecaModeCtrlUnit::MODE_START;
    }

    MessageManager::Instance()->EntryMessage(211, 0, 0, 0);
    m_varParam.m_params.belowHalfCameraMotion = EggMecaFile::CAM_EGGBOSS_0511DAMAGE_CAMERA1_SNB;
    m_varParam.m_params.belowHalfMotion = EggMecaMotion::EGGBOSS_0511DAMAGE;
}

EggMeca511::~EggMeca511() {}

GadgetTypeInfo g_eggMeca511GadgetTypeInfo = {
    "EGG_MECA_0511",
    EggMeca511::Initialize,
    EggMeca511::Finalize,
    EggMeca511::Create,
    fn_802E9D60,
    0,
    0xBB,
    2,
    0,
    10,
    s_paramInfo,
};
