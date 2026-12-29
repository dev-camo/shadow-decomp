/* BkWingLarge, the BK_WINGLARGE enemy (class names from RTTI); original filename unknown.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/UnkEnemyBaseAIRecords.h"
#include "Game/BkWingLarge.h"
#include "Game/AttackKind.h"
#include "Game/AttackObject.h"
#include "Game/EffectElement.h"
#include "Game/EnemyDispCommon.h"
#include "Game/EnemyEffect.h"
#include "Game/EnemyManager.h"
#include "Game/EnemyRender.h"
#include "Game/Task.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/CollisionManager.h"
#include "Game/CharaColliManager.h"
#include "Game/Geometry.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/ResourceManager.h"
#include "Game/EnemyModel.h"
#include "Game/TaskManager.h"

using Sonicteam::System::Geometry::Sphere;

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). */
const UnkEnemyParaEntry_800C9178 lbl_804C9100[2] = {
    {1, -1, -1, 15, 0},
    {1, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804C9110[3] = {
    {2, -1, -1, 10, 0},
    {4, -1, -1, 10, 2},
    {5, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F52F8[1] = {
    {1, -1, -1, 20, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5300[1] = {
    {3, -1, -1, 15, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F5308[1] = {
    {2, -1, -1, 10, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804C9128[5] = {
    {lbl_804C9100, 2, -3}, {lbl_805F5300, 1, -3}, {lbl_805F5308, 1, -3},
    {lbl_805F52F8, 1, -3}, {lbl_804C9110, 3, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F5310 = {lbl_804C9128, 5};

/* WINGBKLARGE.DFF and WINGBKABOLT.DFF in BkWingLargeData.one (array name inferred). */
const EnemyModelPartDesc s_wingModels[2] = {
    {4, -1},
    {3, -1},
};

class BkWingLargeAirCutter;
/* Called on BK_WING_LARGE_AIR_CUTTER. Returns the blade thrown from position with
 * the enemy's rotation. */
BkWingLargeAirCutter *fn_80190EC8(const Vector3 &position, const Angle3 &rotation);

/* BkWingLargeAirCutter (class name from RTTI): the blade the large wing enemy throws (behaviour
 * inferred). It flies as a FlyingObject and runs as a task. */
class BkWingLargeAirCutter : public FlyingObject, public Task {
  public:
    BkWingLargeAirCutter(const FlyingObjectParams &params, const AttackObjectParams &attack);
    virtual ~BkWingLargeAirCutter();
    /* Tests a sphere of radius 5 in front of the blade; on a hit, calls fn_80198D58 and
     * returns 1. */
    virtual int fn_80198DD8();
    /* Moves the blade, marks the task finished when fn_80190C04 is set and replays the flight
     * sound every second. */
    virtual void Update(float dt);

    /* The blade's trail effect. */
    /* 0xD0 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* The angles passed to the effect: a copy of m_rotation, refreshed every frame. */
    /* 0xD8 */ Vector3 m_effectAngles;
    /* Seconds until the flight sound plays again. */
    /* 0xE4 */ float m_soundTimer;
};
CHECK_OFFSETOF(BkWingLargeAirCutter, m_effect, 0xD0);
CHECK_OFFSETOF(BkWingLargeAirCutter, m_effectAngles, 0xD8);
CHECK_OFFSETOF(BkWingLargeAirCutter, m_soundTimer, 0xE4);
CHECK_SIZEOF(BkWingLargeAirCutter, 0xE8);

/* A record of the air cutter's collision data (resource 7 of BkWingLargeData.one; layout
 * inferred from fn_80190EC8, which walks the 0x10-byte records up to the first one whose
 * field_0x4 is null). */
struct UnkCollisionRecord_80190EC8 {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ void *field_0x4;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ u32 field_0xC;
};
CHECK_SIZEOF(UnkCollisionRecord_80190EC8, 0x10);

/* The flight parameters and the launch parameters that fn_80190EC8 fills in. */
FlyingObjectParams lbl_80532428 = {80.0f, {0}, 0.0f, 1, -1};
static Vector3 lbl_80580C28(0.0f, 0.0f, 0.0f);
static Angle3 lbl_80580C34;
static AttackObjectParams lbl_80580C40(5.0f, 0, ROTATE_ORDER_ZXY, CULLING_GROUP_ENEMY_ATTACK, 1.0f,
                                       ATTACK_LEVEL_4, ATTACK_KIND_BULLET, ATTACK_LEVEL_6,
                                       lbl_80580C28, lbl_80580C34);

BkWingLargeAirCutter *fn_80190EC8(const Vector3 &position, const Angle3 &rotation) {
    lbl_80580C40.field_0x20 = position;
    lbl_80580C40.field_0x2C = rotation;
    lbl_80580C40.field_0x4 = ResourceManager::Instance()->GetData(RESOURCE_BK_WING_LARGE, 7);

    /* Sets 0x100000 in every record's flags (meaning unknown). */
    UnkCollisionRecord_80190EC8 *record =
        static_cast<UnkCollisionRecord_80190EC8 *>(lbl_80580C40.field_0x4);
    for (; record->field_0x4 != 0; record++) {
        record->field_0x8 = 0x100000;
    }

    return new BkWingLargeAirCutter(lbl_80532428, lbl_80580C40);
}

BkWingLargeAirCutter::BkWingLargeAirCutter(const FlyingObjectParams &params,
                                           const AttackObjectParams &attack)
    : FlyingObject(params, attack), Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy)),
      m_soundTimer(0.0f) {
    boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
    if (!effect) {
        m_effectAngles.x = m_rotation.x;
        m_effectAngles.y = m_rotation.y;
        m_effectAngles.z = m_rotation.z;
        m_effect = LaunchEnemyEffectFollowingTransform(&m_position, &m_effectAngles, 0x7B);
    }
}

BkWingLargeAirCutter::~BkWingLargeAirCutter() {
    boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        // The trail follows these angles. The last effect uses them as a direction.
        LaunchEnemyEffectAtDirection(m_position, &m_effectAngles, 0x7F);
    }
}

void BkWingLargeAirCutter::Update(float dt) {
    FlyingObject::fn_80198BE0(dt);
    m_effectAngles.x = m_rotation.x;
    m_effectAngles.y = m_rotation.y;
    m_effectAngles.z = m_rotation.z;

    if (fn_80190C04()) {
        Finish();
    } else if ((m_soundTimer -= dt) < 0.0f) {
        m_soundTimer = 1.0f;
        AudioManager::Instance()->Play(SE_EN068_AIRBOLT3, &m_position, 0, SE_OPTION_POSITION);
    }
}

int BkWingLargeAirCutter::fn_80198DD8() {
    int hit = 0;

    /* The sphere sits 35 units ahead of the blade along its rotation. */
    Vector3 offset(0.0f, 0.0f, -35.0f);
    offset = RotateZ(offset, m_rotation.z);
    offset = RotateX(offset, m_rotation.x);
    offset = RotateY(offset, m_rotation.y);
    const Vector3 &center = m_position + offset;

    Sphere sphere(&center, 5.0f);
    SonicteamUSA::System::Collision::CollisionResultList *hits =
        CollisionManagerSingleton::Instance()->FindHits(&sphere, COLLISION_QUERY_LAND,
                                                        CULLING_GROUP_ENEMY_ATTACK, 0, 0, 0);
    if (hits != 0) {
        hit = 1;
        fn_80198D58();
        delete hits;
    }
    return hit;
}

BkWingLargeBase::BkWingLargeBase() : FlyerCommonBase(ENEMY_BK_WING_LARGE) {
    SetEnemy(this);
    fn_8019B4BC(&lbl_805F5310);
    m_status->SetPushOutEnabled(false);
}

BkWingLargeBase::~BkWingLargeBase() {
    if (m_wingSound.m_owner != 0) {
        m_wingSound.Stop();
    }
}

// Only the low four bits of the placement type delay the death count.
bool BkWingLargeBase::ShouldDeferDeathCount() {
    return m_setData.type & 0xF;
}

ScoreId BkWingLargeBase::GetScoreId() {
    return SCORE_BK_WING_LARGE;
}

void BkWingLargeBase::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, 5);
    u32 motionId = resources->GetMotionId(key, 8);
    int alternate = ((m_setData.type >> 4) & 0xF) ? 1 : 0;
    m_render =
        EnemyRender::Create(key, EnemyModelDesc(&s_wingModels[alternate], 1), boneId, motionId);
}

void BkWingLargeBase::ResetFromSetData(SetAdapter *owner) {
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

void BkWingLargeBase::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    fn_80193790(&m_setData);
}

bool BkWingLargeBase::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::BK_WING_LARGE_AIR_CUTTER:
        fn_80190EC8(GetPosition(), GetRotation());
        break;
    case EnemyDisplayEvent::BK_WING_LARGE_FLAP:
        PlaySound(SE_WV86_AWFLYING);
        break;
    }
    return true;
}

int BkWingLargeBase::fn_8017E14C() const {
    return 0;
}

int BkWingLargeBase::fn_8017EE98() {
    return fn_8017E14C();
}

int BkWingLargeBase::fn_8019B4C8() {
    return fn_8017E14C();
}

int BkWingLargeBase::fn_8018019C() const {
    return fn_8017E14C();
}

int BkWingLargeBase::fn_8017FA78() {
    return 1;
}

int BkWingLargeBase::fn_8019B4D0() const {
    return 2;
}

int BkWingLargeBase::fn_80180C58() const {
    if (m_setData.type & 0xF) {
        return 4;
    }
    return 2;
}

void BkWingLargeBase::fn_80183AD4() {
    m_status->fn_8017B61C(fn_8017FA78(), true);
}

void BkWingLargeBase::fn_80183A58() {
    m_status->fn_8017B61C(fn_8017E14C(), true);
}

void BkWingLargeBase::UpdateDisplay(float dt) {
    EnemyDispCommon::UpdateDisplay(dt);
    if (field_0x30C != 0) {
        if (m_wingSound.m_owner == 0) {
            m_wingSound = PlayLoopSound(SE_EN067_AIRBOLT2);
        }
    } else {
        m_wingSound.Stop();
    }
}

void BkWingLargeBase::PlayAppearEffect() {
    EnemyDispCommon::PlayAppearEffect();
    PlaySound(SE_EN066_AIRBOLT1);
}

/* Label callback of the table's later entries (name inferred): returns an empty label. */
const char *GetBkWingLargeParamLabel(GadgetParamCursor *cursor) {
    return "";
}

BkWingLarge::BkWingLarge(Task *parent, SetAdapter *owner)
    : EnemyTemplate<BkWingLargeBase, BkWingLargeAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

BkWingLarge::~BkWingLarge() {
    if (IsDead() && ShouldDeferDeathCount()) {
        UpdateEnemyCounts(EnemyManager::COUNT_DEAD);
    }
}

extern "C" void fn_8018FCBC() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_BK_WING_LARGE,
                        new ResourceOneFile("enemy/BkWingLargeData.one", false));
}

extern "C" void fn_8018FC94() {
    ResourceManager::Instance()->Remove(RESOURCE_BK_WING_LARGE);
}

void BkWingLarge::Create(SetAdapter *owner) {
    new BkWingLarge(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

GadgetParamInfo lbl_80532440[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetBkWingLargeParamLabel, 0},
    {PARAM_SINT32, "ActionType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetBkWingLargeParamLabel, 0},
    {PARAM_SINT32, "", 0, 0, 8, 0.0f, 0.0f, 0.0f, GetBkWingLargeParamLabel, 0},
    {PARAM_SINGLE, "FloatWidth", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetBkWingLargeParamLabel, 0},
    {PARAM_SINGLE, "AttackStart", 0, 0, 0, 0.4f, 0.0f, 1.0f, GetBkWingLargeParamLabel, 0},
    {PARAM_SINGLE, "AttackEnd", 0, 0, 0, 0.6f, 0.0f, 1.0f, GetBkWingLargeParamLabel, 0},
    {PARAM_SINT32, "PathMirror", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_HEX, "Type", 0, 0, 17, 0.0f, 0.0f, 0.0f, GetBkWingLargeParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_805326C0 = {
    "BK_WINGLARGE", fn_8018FCBC, fn_8018FC94, BkWingLarge::Create, 0, 0, 0x8E, 2, 0, 5,
    lbl_80532440,
};

const char *BkWingLarge::s_name = "BkWingLarge";

float BkWingLargeBase::GetGravity() const {
    if (m_enemy->m_status->IsDead() && (m_setData.type & 0xF)) {
        return 10.0f;
    }
    return 0.0f;
}
