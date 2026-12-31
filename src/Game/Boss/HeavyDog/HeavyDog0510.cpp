/* HeavyDog0510 (class name from RTTI; the gadget's descriptor is "HEAVY_DOG_0510"): the boss task
 * of a Heavy Dog battle. Its Init sets up the variables and hands twenty-five control units to
 * them. The descriptor's first hook registers the boss resource file
 * "enemy/boss/HeavyDog0510One.one" under key RESOURCE_BOSS and fetches the launcher, the second
 * releases both (behaviour inferred). The linker keeps this file's copies of the inline
 * constructors of the task, the variables and HeavyDog0510ModeCtrlUnit and of the variables' inline
 * destructor. File name inferred from the class. Method names marked "(name inferred)" are not
 * original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Boss/BossCtrl.h"
#include "Game/Common/AttackKind.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossFile.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Boss/HeavyDog/HeavyDog0510.h"
#include "Game/Boss/HeavyDog/HeavyDog0510CtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDog0510VarParam.h"
#include "Game/Boss/HeavyDog/HeavyDogCtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDogVarParam.h"
#include "Game/Effect/PJSLauncher.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Collision/RangeSphereShape.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/Target.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using SonicteamUSA::System::Range::RangeDesc;
using SonicteamUSA::System::Range::RangeSphereShape;

void HeavyDog0510::Initialize() {
    ResourceManager::Instance()->Register(
        RESOURCE_BOSS, new ResourceOneFile("enemy/boss/HeavyDog0510One.one", false));
    g_bossEffectLaunchInfo = GetEffectLauncher(EFFECT_LAUNCHER_BOSS);
}

void HeavyDog0510::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BOSS);
    g_bossEffectLaunchInfo.reset();
}

void HeavyDog0510::Create(SetAdapter *owner) {
    new HeavyDog0510(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner, false);
}

extern "C" void fn_802540F4(void) {}

/* In the original's .bss, the records for the destructors of the resource manager's and the task
 * manager's static objects come before the spheres. A file gets a record where it first calls the
 * manager's accessor, so these objects are defined after the hooks and Create. */
static RangeSphereShape s_sphere0(Vector3(0.0f, 0.0f, 0.0f), 35.0f);
static RangeSphereShape s_sphere1(Vector3(0.0f, 0.0f, 0.0f), 10.0f);
static Vector3 s_vector0(0.0f, 0.0f, 0.0f);

/* The boss parameter tables that Init hands to the variables (see BossVarParam.h). */
static const RangeDesc s_recordData0[] = {
    {{RANGE_SPHERE, &s_sphere0}, 0x80, 4010},
    {{0, 0}, 0, 0},
};

static const RangeDesc s_recordData1[] = {
    {{RANGE_SPHERE, &s_sphere1}, 0x100000, 4900},
    {{0, 0}, 0, 0},
};

static BossCollisionDesc s_records[] = {
    {s_recordData0, -1, CULLING_GROUP_BOSS, 1.0f, ATTACK_LEVEL_1, ATTACK_KIND_BODY, true,
     ATTACK_LEVEL_1, true},
    {s_recordData1, -1, CULLING_GROUP_BOSS, 1.0f, ATTACK_LEVEL_1, ATTACK_KIND_BODY, true,
     ATTACK_LEVEL_1, true},
    {0, -1, 0, 1.0f, ATTACK_LEVEL_6, 0, false, ATTACK_LEVEL_6, false},
};

static BossTargetDesc s_record2[] = {
    {Target::Status::Homing | Target::Status::Weapon | Target::Status::LookAt, 4900, &s_vector0},
    {0, 0, 0},
};

static BossParamTable s_paramTable = {HeavyDog0510File::BOSSHEAVYDOG0510_DFF,
                                      HeavyDog0510File::BOSSHEAVYDOG0510_BON,
                                      HeavyDog0510File::HEAVYDOG0510MTN_MTP,
                                      1,
                                      1,
                                      s_records,
                                      s_record2,
                                      0};

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_END},
};

void HeavyDog0510::Init() {
    ReadOwner();
    m_varParam.m_paramTable = &s_paramTable;
    new BossCtrl(this, &m_varParam);

    /* m_fullHp is stored and loaded back for m_hp, which a chained assignment does not
     * do. */
    m_varParam.m_fullHp = 140.0f;
    m_varParam.m_params.arrivalDistance = 0.5f * m_varParam.m_params.barrierHeight;
    m_varParam.m_hp = m_varParam.m_fullHp;
    m_varParam.m_launcherHealth = m_varParam.m_params.launcherHealth;
    m_varParam.m_effectLaunchInfo = g_bossEffectLaunchInfo;
    m_varParam.m_destination = m_varParam.m_homePosition = m_varParam.m_charInfo->m_position;
    m_varParam.m_faceVelocity = 0;

    Vector3 horizontal(m_varParam.m_homePosition);
    horizontal.y = 0.0f;
    m_varParam.m_homeOrbitRadius = horizontal.Length();
    m_varParam.m_orbitAngle = std::atan2(-horizontal.x, -horizontal.z);
    m_varParam.m_destOrbitAngle = m_varParam.m_orbitAngle;
    m_varParam.m_bossTask = this;

    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_AttackCallbackBody(&m_varParam, 0));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_AttackCallbackCanopy(&m_varParam, 1));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_GetStatus(&m_varParam));
    m_varParam.AddCtrlUnit(new HeavyDog0510ModeCtrlUnit(&m_varParam));
    m_varParam.AddCtrlUnit(new HeavyDog0510CtrlUnit_Move(&m_varParam));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_Rotate(&m_varParam));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_RocketLauncher(&m_varParam, 4400));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_RocketLauncher(&m_varParam, 4410));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_RocketLauncher(&m_varParam, 4420));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_RocketLauncher(&m_varParam, 4450));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_RocketLauncher(&m_varParam, 4440));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_RocketLauncher(&m_varParam, 4430));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_RocketLauncher(&m_varParam, 4460));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_Engine(&m_varParam, 4100));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_Engine(&m_varParam, 4200));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_Engine(&m_varParam, 4300));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_DispGauge(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckEvent(&m_varParam));
    m_varParam.AddCtrlUnit(new HeavyDog0510CtrlUnit_FixLookCharCamera(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckFirstDamage(&m_varParam, 237, 0));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_CheckLauncherNum(&m_varParam, 3064));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_CheckMotionAttribute(&m_varParam));
    m_varParam.AddCtrlUnit(
        new HeavyDogCtrlUnit_DispCanopy(&m_varParam, HeavyDog0510File::HEAVYDOG0510CANOPY_DFF));
    m_varParam.AddCtrlUnit(
        new HeavyDogCtrlUnit_DispEnergy(&m_varParam, HeavyDog0510File::HEAVYDOG0510LIGHT_DFF));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_Shadow(&m_varParam, m_varParam.m_params.shadowSize));

    if (m_startInWait) {
        m_varParam.m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
    } else {
        m_varParam.m_nextMode = HeavyDogCtrlUnit::MODE_START;
    }
}

HeavyDog0510::~HeavyDog0510() {}

GadgetTypeInfo g_heavyDog0510GadgetTypeInfo = {
    "HEAVY_DOG_0510",
    HeavyDog0510::Initialize,
    HeavyDog0510::Finalize,
    HeavyDog0510::Create,
    fn_802540F4,
    0,
    0xB7,
    2,
    0,
    10,
    s_paramInfo,
};
