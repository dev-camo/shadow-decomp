/* BlackDoom (class name from RTTI; the gadget's descriptor is "BLACK_DOOM"): the boss task of the
 * Black Doom battles. Its Init sets up the variables and hands the control units to them; the
 * stage decides the arena's stage objects and the damage threshold of the first-damage check. The
 * descriptor's first hook registers the boss resource file "enemy/boss/BlackDoomOne.one" under key
 * 0x16 and fetches the launcher, the second releases both (behaviour inferred). The linker keeps
 * this file's copies of the inline constructor and destructor of the variables and of the inline
 * constructors of two of the units Init creates. File name inferred from the class. Method names
 * marked "(name inferred)" are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Boss/BlackDoom/BlackDoom.h"
#include "Game/Common/AttackKind.h"
#include "Game/Boss/BlackDoom/BlackDoomCtrlUnit.h"
#include "Game/Boss/BlackDoom/BlackDoomModeCtrlUnit.h"
#include "Game/Boss/BlackDoom/BlackDoomVarParam.h"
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

static RangeSphereShape s_sphere(Vector3(0.0f, 0.0f, 0.0f), 10.0f);
static Vector3 s_vector(0.0f, 0.0f, 0.0f);

/* The boss parameter tables that Init hands to the variables (see BossVarParam.h). */
static const RangeDesc s_recordData[] = {
    {{RANGE_SPHERE, &s_sphere}, 0x80, 30},
    {{0, 0}, 0, 0},
};

static BossCollisionDesc s_records[] = {
    {s_recordData, -1, CULLING_GROUP_BOSS, 1.0f, ATTACK_LEVEL_1, ATTACK_KIND_BODY, false,
     ATTACK_LEVEL_1, true},
    {0, -1, 0, 1.0f, ATTACK_LEVEL_6, 0, false, ATTACK_LEVEL_6, false},
};

static BossTargetDesc s_record2[] = {
    {Target::Status::Homing | Target::Status::Weapon | Target::Status::LookAt, 30, &s_vector},
    {0, 0, 0},
};

static BossParamTable s_paramTable = {BlackDoomFile::BLACKDOOM_DFF,
                                      BlackDoomFile::BLACKDOOM_BON,
                                      BlackDoomFile::BLACKDOOMMTN_MTP,
                                      1,
                                      2,
                                      s_records,
                                      s_record2,
                                      0};

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_END},
};

void BlackDoom::Initialize() {
    ResourceManager::Instance()->Register(
        RESOURCE_BOSS, new ResourceOneFile("enemy/boss/BlackDoomOne.one", false));
    g_bossEffectLaunchInfo = GetEffectLauncher(EFFECT_LAUNCHER_BOSS);
}

void BlackDoom::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BOSS);
    g_bossEffectLaunchInfo.reset();
}

BlackDoom::BlackDoom(Task *parent, SetAdapter *owner, bool startInWait)
    : BossRootTask(parent, owner, startInWait, &m_varParam) {}

void BlackDoom::Create(SetAdapter *owner) {
    new BlackDoom(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner, false);
}

extern "C" void fn_80283514(void) {}

void BlackDoom::Init() {
    ReadOwner();
    m_varParam.m_paramTable = &s_paramTable;
    new BossCtrl(this, &m_varParam);

    /* Two statements: the original stores m_fullHp and loads it back for m_hp, which a
     * chained assignment does not do. */
    m_varParam.m_fullHp = 100.0f;
    m_varParam.m_hp = m_varParam.m_fullHp;
    m_varParam.m_effectLaunchInfo = g_bossEffectLaunchInfo;
    m_varParam.m_homePosition = m_varParam.m_charInfo->m_position;

    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_AttackCallback(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_GetStatus(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackDoomModeCtrlUnit(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_Move(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_DispGauge(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckEvent(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_FixLookCharCamera(&m_varParam));
    for (int i = 0; i < m_varParam.kAlterEgoLimit; i++) {
        m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_AlterEgo(&m_varParam));
    }

    Vector3 positions[4] = {
        Vector3(176.7f, 0.0f, 176.7f),
        Vector3(-176.7f, 0.0f, 176.7f),
        Vector3(-176.7f, 0.0f, -176.7f),
        Vector3(176.7f, 0.0f, -176.7f),
    };
    /* The stage number selects the arena: its first-damage threshold and its stage objects. */
    switch (g_gameState.currentStage.stageNumber) {
    case 610:
        m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckFirstDamage(&m_varParam, 252, 0));
        for (int i = 0; i < 4; i++) {
            m_varParam.AddCtrlUnit(new BossCtrlUnit_StageObject(
                &m_varParam, &positions[i], &g_zeroVector, 70.0f, BlackDoomFile::STG0610_STEP_DFF,
                -1, "S0610_ZN036.ADB"));
        }
        break;
    case 616:
        m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckFirstDamage(&m_varParam, 370, 0));
        for (int i = 0; i < 4; i++) {
            m_varParam.AddCtrlUnit(new BossCtrlUnit_StageObject(
                &m_varParam, &positions[i], &g_zeroVector, 70.0f,
                BlackDoomFile::STG0616_01_STEP_DFF, BlackDoomFile::STG0616_STEP_A_DFF, 0));
        }
        break;
    case 617:
        m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckFirstDamage(&m_varParam, 384, 0));
        for (int i = 0; i < 4; i++) {
            m_varParam.AddCtrlUnit(new BossCtrlUnit_StageObject(
                &m_varParam, &positions[i], &g_zeroVector, 70.0f, BlackDoomFile::STG0617_STEP_DFF,
                -1, "S0617_ZN061.ADB"));
        }
        break;
    }

    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_CheckMotionAttribute(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_DispEye(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_DispAura(&m_varParam));

    if (m_startInWait) {
        m_varParam.m_nextMode = BlackDoomCtrlUnit::MODE_WAIT;
    } else {
        m_varParam.m_nextMode = BlackDoomCtrlUnit::MODE_START;
    }
}

BlackDoom::~BlackDoom() {}

GadgetTypeInfo g_blackDoomGadgetTypeInfo = {
    "BLACK_DOOM",
    BlackDoom::Initialize,
    BlackDoom::Finalize,
    BlackDoom::Create,
    fn_80283514,
    0,
    0xB8,
    2,
    0,
    10,
    s_paramInfo,
};
