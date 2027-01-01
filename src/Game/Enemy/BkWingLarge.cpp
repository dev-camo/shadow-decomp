/* BkWingLarge, the BK_WINGLARGE enemy (class names from RTTI); original filename unknown.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Enemy/BkWingLarge.h"
#include "Game/Common/AttackKind.h"
#include "Game/Enemy/AttackObject.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Enemy/EnemyDispCommon.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/System/Task.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Enemy/EnemyMotionId.h"
#include "Game/Common/TaskManager.h"

using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Range::RangeDesc;

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_waitMotions[2] = {
    {WINGBKLARGE_FLY, -1, -1, 15, MOTION_ONCE},
    {WINGBKLARGE_FLY, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_resistVacuumMotions[1] = {
    {WINGBKLARGE_FLY, -1, -1, 20, MOTION_LOOP},
};
const MotionSequenceEntry s_attackMotions[1] = {
    {WINGBKLARGE_ATTACKA, -1, -1, 15, MOTION_ONCE},
};
const MotionSequenceEntry s_damageMotions[1] = {
    {WINGBKLARGE_DEADA, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_deadMotions[3] = {
    {WINGBKLARGE_DEADA, -1, -1, 10, MOTION_ONCE},
    {WINGBKLARGE_DEADB, -1, -1, 10, MOTION_LOOP_IN_AIR},
    {WINGBKLARGE_DEADC, -1, -1, 10, MOTION_ONCE},
};
const MotionSequence s_motionSequences[5] = {
    {s_waitMotions, 2, NEXT_SEQUENCE_DEFAULT},   {s_attackMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_damageMotions, 1, NEXT_SEQUENCE_DEFAULT}, {s_resistVacuumMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_deadMotions, 3, NEXT_SEQUENCE_DEFAULT},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 5};

/* WINGBKLARGE.DFF and WINGBKABOLT.DFF in BkWingLargeData.one (array name inferred). */
const EnemyModelPartDesc s_wingModels[2] = {
    {BkWingLargeFile::WINGBKLARGE_DFF, -1},
    {BkWingLargeFile::WINGBKABOLT_DFF, -1},
};

class BkWingLargeAirCutter;
// The display event launches a blade with the enemy's position and rotation (name inferred).
BkWingLargeAirCutter *CreateBkWingLargeAirCutter(const Vector3 &position, const Angle3 &rotation);

/* BkWingLargeAirCutter (class name from RTTI): the blade the large wing enemy throws (behaviour
 * inferred). It flies as a FlyingObject and runs as a task. */
class BkWingLargeAirCutter : public FlyingObject, public Task {
  public:
    BkWingLargeAirCutter(const FlyingObjectParams &params, const AttackObjectParams &attack);
    virtual ~BkWingLargeAirCutter();
    // The blade tests a sphere ahead of it instead of the segment it just travelled.
    virtual bool CheckLandCollision();
    virtual void Update(float dt);

    /* The blade's trail effect. */
    /* 0xD0 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* The angles passed to the effect: a copy of m_rotation, refreshed every frame. */
    /* 0xD8 */ Vector3 m_effectAngles;
    // The flight sound plays when the timer drops below zero.
    /* 0xE4 */ float m_soundTimer;
};
CHECK_OFFSETOF_GC(BkWingLargeAirCutter, m_effect, 0xD0);
CHECK_OFFSETOF_GC(BkWingLargeAirCutter, m_effectAngles, 0xD8);
CHECK_OFFSETOF_GC(BkWingLargeAirCutter, m_soundTimer, 0xE4);
CHECK_SIZEOF_GC(BkWingLargeAirCutter, 0xE8);
CHECK_SIZEOF_PS2(BkWingLargeAirCutter, 0x130);

// Flight and attack parameters for BK_WING_LARGE_AIR_CUTTER. Names inferred.
FlyingObjectParams g_bkWingLargeAirCutterFlight = {
    80.0f, {0}, 0.0f, FlyingObjectParams::CHECK_LAND, -1,
};
static const Vector3 s_airCutterDefaultPosition(0.0f, 0.0f, 0.0f);
static const Angle3 s_airCutterDefaultRotation;
static AttackObjectParams s_airCutterAttack(5.0f, 0, ROTATE_ORDER_ZXY, CULLING_GROUP_ENEMY_ATTACK,
                                            1.0f, ATTACK_LEVEL_4, ATTACK_KIND_BULLET,
                                            ATTACK_LEVEL_6, s_airCutterDefaultPosition,
                                            s_airCutterDefaultRotation);

BkWingLargeAirCutter *CreateBkWingLargeAirCutter(const Vector3 &position, const Angle3 &rotation) {
    s_airCutterAttack.position = position;
    s_airCutterAttack.rotation = rotation;
    s_airCutterAttack.ranges = static_cast<RangeDesc *>(ResourceManager::Instance()->GetData(
        RESOURCE_BK_WING_LARGE, BkWingLargeFile::EFFWINGCUTTER_COL_DMG_CCL));

    // EFFWINGCUTTER_COL_DMG.CCL contains a cylinder and a terminator. The launch
    // replaces the flags on the shared range itself, so later shots see the same change.
    for (RangeDesc *range = s_airCutterAttack.ranges; range->shape.data; range++) {
        range->flags = 0x100000;
    }

    return new BkWingLargeAirCutter(g_bkWingLargeAirCutterFlight, s_airCutterAttack);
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
        m_effect = LaunchEnemyEffectFollowingTransform(&m_position, &m_effectAngles,
                                                       COMMON_EFFECT_BKWINGCUTTER);
    }
}

BkWingLargeAirCutter::~BkWingLargeAirCutter() {
    boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->Deactivate();
        // The trail follows these angles. The last effect uses them as a direction.
        LaunchEnemyEffectAtDirection(m_position, &m_effectAngles, COMMON_EFFECT_BKWINGCUTTER_B);
    }
}

void BkWingLargeAirCutter::Update(float dt) {
    FlyingObject::Move(dt);
    m_effectAngles.x = m_rotation.x;
    m_effectAngles.y = m_rotation.y;
    m_effectAngles.z = m_rotation.z;

    if (IsFinished()) {
        Finish();
    } else if ((m_soundTimer -= dt) < 0.0f) {
        m_soundTimer = 1.0f;
        AudioManager::Instance()->Play(SE_EN068_AIRBOLT3, &m_position, 0, SE_OPTION_POSITION);
    }
}

bool BkWingLargeAirCutter::CheckLandCollision() {
    bool hit = false;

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
    if (hits) {
        hit = true;
        FinishAttack();
        delete hits;
    }
    return hit;
}

BkWingLargeBase::BkWingLargeBase() : FlyerCommonBase(ENEMY_BK_WING_LARGE) {
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_status->SetPushOutEnabled(false);
}

BkWingLargeBase::~BkWingLargeBase() {
    if (m_wingSound.m_owner) {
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
    unsigned int boneId = resources->GetBoneId(key, BkWingLargeFile::WINGBKLARGE_BON);
    u32 motionId = resources->GetMotionId(key, BkWingLargeFile::BKWINGLARGE_MTP);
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
    ApplySetData(&m_setData);
}

bool BkWingLargeBase::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::BK_WING_LARGE_AIR_CUTTER:
        CreateBkWingLargeAirCutter(GetPosition(), GetRotation());
        break;
    case EnemyDisplayEvent::BK_WING_LARGE_FLAP:
        PlaySound(SE_WV86_AWFLYING);
        break;
    }
    return true;
}

int BkWingLargeBase::GetWaitMotion() const {
    return MOTION_WAIT;
}

int BkWingLargeBase::GetMoveMotion() {
    return GetWaitMotion();
}

int BkWingLargeBase::GetFallMotion() {
    return GetWaitMotion();
}

int BkWingLargeBase::GetCautionMotion() const {
    return GetWaitMotion();
}

int BkWingLargeBase::GetAttackMotion() {
    return MOTION_ATTACK;
}

int BkWingLargeBase::GetDamageMotion() const {
    return MOTION_DAMAGE;
}

int BkWingLargeBase::GetDeadMotion() const {
    if (m_setData.type & 0xF) {
        return MOTION_DEAD;
    }
    return MOTION_DAMAGE;
}

void BkWingLargeBase::StartAttack() {
    m_status->SetMotion(GetAttackMotion(), true);
}

void BkWingLargeBase::StopAttack() {
    m_status->SetMotion(GetWaitMotion(), true);
}

void BkWingLargeBase::UpdateDisplay(float dt) {
    EnemyDispCommon::UpdateDisplay(dt);
    if (m_movingOnPath) {
        if (!m_wingSound.m_owner) {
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
        UpdateEnemyCounts(ENEMY_COUNT_DEAD);
    }
}

void BkWingLarge::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_BK_WING_LARGE,
                        new ResourceOneFile("enemy/BkWingLargeData.one", false));
}

void BkWingLarge::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BK_WING_LARGE);
}

void BkWingLarge::Create(SetAdapter *owner) {
    new BkWingLarge(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

static GadgetParamInfo s_paramInfo[] = {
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

/* Descriptor for the "BK_WINGLARGE" gadget type (name inferred). */
GadgetTypeInfo g_bkWingLargeGadgetTypeInfo = {
    "BK_WINGLARGE",
    BkWingLarge::Initialize,
    BkWingLarge::Finalize,
    BkWingLarge::Create,
    0,
    0,
    0x8E,
    2,
    0,
    5,
    s_paramInfo,
};

const char *BkWingLarge::s_name = "BkWingLarge";

float BkWingLargeBase::GetGravity() const {
    if (m_enemy->m_status->IsDead() && (m_setData.type & 0xF)) {
        return 10.0f;
    }
    return 0.0f;
}
