/* HeavyDog0410 (class name from RTTI; the gadget's descriptor is "HEAVY_DOG_0410"): the boss task
 * of a Heavy Dog battle. Its Init sets up the variables and hands thirty control units to them. The
 * descriptor's first hook registers the boss resource file "enemy/boss/HeavyDog0410One.one" under
 * key RESOURCE_BOSS and fetches the launcher, the second releases both (behaviour inferred). The
 * linker keeps this file's copies of the inline constructors and destructors of the variables and
 * of HeavyDog0410CtrlUnit (the base of the boss's own control units), of the inline constructors of
 * the task and of four of the units Init creates, and of HeavyDog0410CtrlUnit's vtable. File name
 * inferred from the class. Method names marked "(name inferred)" are not original. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Boss/BossCtrl.h"
#include "Game/Common/AttackKind.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossFile.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Boss/HeavyDog/HeavyDog0410.h"
#include "Game/Boss/HeavyDog/HeavyDog0410CtrlUnit.h"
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

using SonicteamUSA::System::Range::RangeDesc;
using SonicteamUSA::System::Range::RangeSphereShape;

void HeavyDog0410::Initialize() {
    ResourceManager::Instance()->Register(
        RESOURCE_BOSS, new ResourceOneFile("enemy/boss/HeavyDog0410One.one", false));
    g_bossEffectLaunchInfo = GetEffectLauncher(EFFECT_LAUNCHER_BOSS);
}

void HeavyDog0410::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BOSS);
    g_bossEffectLaunchInfo.reset();
}

void HeavyDog0410::Create(SetAdapter *owner) {
    new HeavyDog0410(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner, false);
}

extern "C" void fn_8024ECD0(void) {}

/* In the original's .bss, the records for the destructors of the resource manager's and the task
 * manager's static objects come before the spheres. A file gets a record where it first calls the
 * manager's accessor, so these objects are defined after the hooks and Create. */
static RangeSphereShape s_sphere0(Vector3(0.0f, 0.0f, 0.0f), 35.0f);
static RangeSphereShape s_sphere1(Vector3(0.0f, 0.0f, 0.0f), 10.0f);
static Vector3 s_vector0(0.0f, 0.0f, 0.0f);
static Vector3 s_vector1(0.0f, 37.0f, 0.0f);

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

static BossPushSphereDesc s_record3 = {&s_vector1, 36.0f};

static BossParamTable s_paramTable = {HeavyDog0410File::BOSSHEAVYDOG0410_DFF,
                                      HeavyDog0410File::BOSSHEAVYDOG0410_BON,
                                      HeavyDog0410File::HEAVYDOG0410MTN_MTP,
                                      1,
                                      1,
                                      s_records,
                                      s_record2,
                                      &s_record3};

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_END},
};

void HeavyDog0410::Init() {
    ReadOwner();
    m_varParam.m_paramTable = &s_paramTable;
    new BossCtrl(this, &m_varParam);

    /* Two statements: the original stores m_fullHp and loads it back for m_hp, which a
     * chained assignment does not do. */
    m_varParam.m_fullHp = 140.0f;
    m_varParam.m_hp = m_varParam.m_fullHp;
    m_varParam.m_launcherHealth = m_varParam.m_params.launcherHealth;
    m_varParam.m_effectLaunchInfo = g_bossEffectLaunchInfo;
    m_varParam.m_destination = m_varParam.m_homePosition = m_varParam.m_charInfo->m_position;
    m_varParam.m_faceVelocity = 0;

    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_AttackCallbackBody(&m_varParam, 0));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_AttackCallbackCanopy(&m_varParam, 1));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_GetStatus(&m_varParam));
    m_varParam.AddCtrlUnit(new HeavyDog0410ModeCtrlUnit(&m_varParam));
    m_varParam.AddCtrlUnit(new HeavyDog0410CtrlUnit_Move(&m_varParam));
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
    m_varParam.AddCtrlUnit(new BossCtrlUnit_FixLookCharCamera(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckFirstDamage(&m_varParam, 224, 0));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_CheckLauncherNum(&m_varParam, 3042));
    m_varParam.AddCtrlUnit(new HeavyDogCtrlUnit_CheckMotionAttribute(&m_varParam));
    m_varParam.AddCtrlUnit(
        new HeavyDogCtrlUnit_DispCanopy(&m_varParam, HeavyDog0410File::HEAVYDOG0410CANOPY_DFF));
    m_varParam.AddCtrlUnit(
        new HeavyDogCtrlUnit_DispEnergy(&m_varParam, HeavyDog0410File::HEAVYDOG0410LIGHT_DFF));
    m_varParam.AddCtrlUnit(new HeavyDog0410CtrlUnit_Dust(&m_varParam));

    Vector3 positions[4] = {
        Vector3(150.0f, 0.0f, 150.0f),
        Vector3(-150.0f, 0.0f, 150.0f),
        Vector3(-150.0f, 0.0f, -150.0f),
        Vector3(150.0f, 0.0f, -150.0f),
    };
    for (int i = 0; i < 4; i++) {
        m_varParam.AddCtrlUnit(new BossCtrlUnit_StageObject(
            &m_varParam, &positions[i], &g_zeroVector, 82.0f, HeavyDog0410File::STG0410_01_STEP_DFF,
            HeavyDog0410File::STG0410_STEP_G_DFF, 0));
    }
    m_varParam.AddCtrlUnit(new BossCtrlUnit_Shadow(&m_varParam, m_varParam.m_params.shadowSize));

    if (m_startInWait) {
        m_varParam.m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
    } else {
        m_varParam.m_nextMode = HeavyDogCtrlUnit::MODE_START;
    }
}

HeavyDog0410::~HeavyDog0410() {}

GadgetTypeInfo g_heavyDog0410GadgetTypeInfo = {
    "HEAVY_DOG_0410",
    HeavyDog0410::Initialize,
    HeavyDog0410::Finalize,
    HeavyDog0410::Create,
    fn_8024ECD0,
    0,
    0xB6,
    2,
    0,
    10,
    s_paramInfo,
};
