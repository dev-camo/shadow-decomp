/* BkWingSmall, the BK_WINGSMALL enemy (class names from RTTI); original filename unknown. */
#include "Game/Enemy/BkWingSmall.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/Random.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Enemy/EnemyMotionId.h"
#include "Game/Common/TaskManager.h"

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_waitMotions[2] = {
    {WINGBKSMALL_FLY, -1, -1, 30, MOTION_ONCE},
    {WINGBKSMALL_FLY, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_cautionMotions[1] = {
    {WINGBKSMALL_ATTACKA0, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_attackMotions[1] = {
    {WINGBKSMALL_ATTACKA1, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_damageMotions[1] = {
    {WINGBKSMALL_DEADA, -1, -1, 0, MOTION_ONCE},
};
const MotionSequence s_motionSequences[4] = {
    {s_waitMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_cautionMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_attackMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_damageMotions, 1, NEXT_SEQUENCE_DEFAULT},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 4};

const EnemyModelPartDesc s_smallWingParts[1] = {
    {BkWingSmallFile::WINGBKSMALL_DFF, -1},
};

BkWingSmallBase::BkWingSmallBase() : FlyerCommonBase(ENEMY_BK_WING_SMALL) {
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_status->SetPushOutEnabled(false);
    m_voiceTimer = RandomRange(8.0f, 12.0f);
}

BkWingSmallBase::~BkWingSmallBase() {}

ScoreId BkWingSmallBase::GetScoreId() {
    return SCORE_BK_WING_SMALL;
}

void BkWingSmallBase::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, BkWingSmallFile::WINGBKSMALL_BON);
    u32 motionId = resources->GetMotionId(key, BkWingSmallFile::BKWINGSMALL_MTP);
    m_render = EnemyRender::Create(key, EnemyModelDesc(s_smallWingParts, 1), boneId, motionId);
}

void BkWingSmallBase::UpdateDisplay(float dt) {
    EnemyDispCommon::UpdateDisplay(dt);
    if (IsDead() && !WasDead()) {
        PlayVoice(SE_EN065_BKFVOICE4);
    }
    if (m_enemy->IsInBoundary(m_enemy->m_control->GetTargetPosition())) {
        if ((m_voiceTimer -= dt) < 0.0f) {
            m_voiceTimer = RandomRange(8.0f, 12.0f);
            PlayVoice(SE_EN062_BKFVOICE1);
        }
    }
}

void BkWingSmallBase::PlayAppearEffect() {
    EnemyDispCommon::PlayAppearEffect();
    PlaySound(SE_EN059_BKFWARP);
}

void BkWingSmallBase::PlayDamageEffect(const Vector3 &position, const Vector3 &direction) {
    EnemyDispCommon::PlayDamageEffect(position, direction);
    PlaySound(SE_EN064_BKFVOICE3);
}

void BkWingSmallBase::ResetFromSetData(SetAdapter *owner) {
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

void BkWingSmallBase::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    ApplySetData(&m_setData);
}

bool BkWingSmallBase::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::BK_WING_SMALL_FLAP:
        PlayLimitedSound(SE_EN060_BKFLYING);
        break;
    }
    return true;
}

int BkWingSmallBase::GetWaitMotion() const {
    return MOTION_WAIT;
}

int BkWingSmallBase::GetMoveMotion() {
    return GetWaitMotion();
}

int BkWingSmallBase::GetFallMotion() {
    return GetWaitMotion();
}

int BkWingSmallBase::GetCautionMotion() const {
    return MOTION_CAUTION;
}

int BkWingSmallBase::GetAttackMotion() {
    return MOTION_ATTACK;
}

int BkWingSmallBase::GetDamageMotion() const {
    return MOTION_DAMAGE;
}

int BkWingSmallBase::GetDeadMotion() const {
    return MOTION_DAMAGE;
}

void BkWingSmallBase::StartAttack() {}

void BkWingSmallBase::StopAttack() {}

float BkWingSmallBase::GetAttackSpeed() {
    return 120.0f;
}

/* Label callback of the table's AppearType to AttackEnd entries (name inferred): returns an empty
 * label. */
const char *GetBkWingSmallParamLabel(GadgetParamCursor *cursor) {
    return "";
}

BkWingSmall::BkWingSmall(Task *parent, SetAdapter *owner)
    : EnemyTemplate<BkWingSmallBase, BkWingSmallAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

BkWingSmall::~BkWingSmall() {}

void BkWingSmall::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_BK_WING_SMALL,
                        new ResourceOneFile("enemy/BkWingSmallData.one", false));
}

void BkWingSmall::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BK_WING_SMALL);
}

void BkWingSmall::Create(SetAdapter *owner) {
    new BkWingSmall(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetBkWingSmallParamLabel, 0},
    {PARAM_SINT32, "ActionType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetBkWingSmallParamLabel, 0},
    {PARAM_SINT32, "", 0, 0, 8, 0.0f, 0.0f, 0.0f, GetBkWingSmallParamLabel, 0},
    {PARAM_SINGLE, "FloatWidth", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetBkWingSmallParamLabel, 0},
    {PARAM_SINGLE, "AttackStart", 0, 0, 0, 0.4f, 0.0f, 1.0f, GetBkWingSmallParamLabel, 0},
    {PARAM_SINGLE, "AttackEnd", 0, 0, 0, 0.6f, 0.0f, 1.0f, GetBkWingSmallParamLabel, 0},
    {PARAM_SINT32, "PathMirror", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

/* Descriptor for the "BK_WINGSMALL" gadget type (name inferred). */
GadgetTypeInfo g_bkWingSmallGadgetTypeInfo = {
    "BK_WINGSMALL",
    BkWingSmall::Initialize,
    BkWingSmall::Finalize,
    BkWingSmall::Create,
    0,
    0,
    0x8F,
    2,
    0,
    5,
    s_paramInfo,
};

const char *BkWingSmall::s_name = "BkWingSmall";
