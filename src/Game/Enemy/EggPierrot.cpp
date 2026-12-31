/* EggPierrot, the EGG_PIERROT enemy: the enemy part, its ball, its bombs and its gadget task
 * (class names from RTTI); original filename unknown. Functions are defined in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Enemy/EggPierrot.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CommonBomb.h"
#include "Game/Enemy/EnemyCharInfo.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Enemy/EnemyTarget.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Common/Target.h"
#include "Game/Common/ThrowBomb.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Motion/MotionSequence.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Enemy/EnemyManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Math/Random.h"
#include "Game/Enemy/EnemyMotion.h"
#include "Game/Enemy/EnemyMotionId.h"
#include "Game/Enemy/EnemyNode.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "rw/rwcore.h"

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

namespace EggPierrot {

const char *GetEggPierrotParamLabel(GadgetParamCursor *cursor);

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_waitMotions[1] = {
    {EGGHORROR_BALANCEJUGG, -1, -1, 10, MOTION_LOOP},
};
const MotionSequenceEntry s_moveMotions[1] = {
    {EGGHORROR_WALKJUGG, -1, -1, 5, MOTION_LOOP},
};
const MotionSequenceEntry s_dashAttackMotions[1] = {
    {EGGHORROR_DASH, -1, -1, 10, MOTION_LOOP},
};
const MotionSequenceEntry s_fallMotions[2] = {
    {EGGHORROR_DROP, -1, -1, 30, MOTION_LOOP_IN_AIR},
    {EGGHORROR_TOUCH, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_ottotoMotions[1] = {
    {EGGHORROR_OTTOTO, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_damageMotions[1] = {
    {EGGHORROR_DAMAGE, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_deadMotions[1] = {
    {EGGHORROR_OTTOTO, -1, -1, 0, MOTION_ONCE},
};
const MotionSequence s_motionSequences[7] = {
    {s_waitMotions, 1, NEXT_SEQUENCE_DEFAULT},       {s_moveMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_dashAttackMotions, 1, NEXT_SEQUENCE_DEFAULT}, {s_fallMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_ottotoMotions, 1, NEXT_SEQUENCE_DEFAULT},     {s_damageMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_deadMotions, 1, NEXT_SEQUENCE_DEFAULT},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 7};

/* The resource file variant EggPierrotTask::Initialize registered (VARIANT_NONE before the first
 * registration and after EggPierrotTask::Finalize). It indexes the sound tables below. An enum
 * (names inferred): 4 bytes on GameCube, 1 signed byte in the PS2 release (SLUS-21261: sb in
 * Finalize at 0x5594DC, lb in OnDisplayEvent at 0x559DE8). */
enum Variant { VARIANT_NONE = -1, VARIANT_PIERRO = 0, VARIANT_HORROR = 1, VARIANT_BUSOU = 2 };
static Variant s_variant = VARIANT_NONE;

/* The frames of the enemy's display model that hold the three bombs. */
static unsigned int s_bombFrames[3] = {
    EggPierrotNode::BOMB_1,
    EggPierrotNode::BOMB_2,
    EggPierrotNode::BOMB_3,
};

BakudanManager::BakudanManager(EggPierrot *owner) : m_owner(owner) {
    m_state = STATE_START;
}

BakudanManager::~BakudanManager() {
    m_sound.Stop();
    m_owner = 0;
    ClearAll();
}

void BakudanManager::Update() {
    UpdatePositions();
    switch (m_state) {
    case STATE_START:
        Refill();
        m_state = STATE_REFILL;
        break;
    case STATE_REFILL:
        Refill();
        break;
    case STATE_THROW: {
        if (boost::shared_ptr<ThrowBomb> bomb = m_bombs[2].lock()) {
            EnemyMotion *motion = m_owner->GetMotion();
            if (motion && motion->GetNodeMatrix(s_bombFrames[2])) {
                Vector3 start(GetMatrixTranslation(*motion->GetNodeMatrix(s_bombFrames[2])));
                Vector3 toTarget(m_owner->m_control->GetTargetPosition() - start);
                // Throws only when the target lies ahead: the dot product of the (unnormalized)
                // offset to it and the enemy's facing must exceed 0.5.
                if (Dot(toTarget, RotateY(Vector3(0.0f, 0.0f, -1.0f), m_owner->GetRotation().y)) >
                    0.5f) {
                    float distance = toTarget.Length();
                    if (distance < 100.0f) {
                        distance = 100.0f;
                    }
                    Vector3 velocity(0.0f, distance, -distance);
                    float yaw = m_owner->GetRotation().y;
                    velocity =
                        RotateY(velocity, yaw + DegreesToRadians(RandomRange(-10.0f, 10.0f)));
                    velocity = RotateX(velocity, DegreesToRadians(RandomRange(-5.0f, 5.0f)));
                    ThrowBombParam params(start, velocity, m_owner->m_setData.bakudanTime, false);
                    bomb->Launch(&params);
                    m_bombs[2].reset();
                    AudioManager::Instance()->Play(SE_EN055_KUMIBOMB, &start, 0,
                                                   SE_OPTION_POSITION);
                }
            }
        }
        m_state = STATE_START;
        break;
    }
    case STATE_FADE_OUT:
        FadeOut();
        break;
    case STATE_NONE:
        break;
    }
}

void BakudanManager::SpawnAll() {
    for (int i = 0; i < 3; i++) {
        boost::weak_ptr<ThrowBomb> &slot = m_bombs[i];
        if (slot.expired()) {
            slot = CreateThrowBomb(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy),
                                   ThrowBomb::KIND_EGG_PIERROT);
            if (boost::shared_ptr<ThrowBomb> bomb = slot.lock()) {
                bomb->SetAlpha(0.0f);
            }
        }
    }
    UpdatePositions();
}

void BakudanManager::ClearAll() {
    for (int i = 0; i < 3; i++) {
        if (boost::shared_ptr<ThrowBomb> bomb = m_bombs[i].lock()) {
            bomb->Finish();
            m_bombs[i].reset();
        }
    }
    if (m_sound.m_owner) {
        m_sound.Stop();
    }
}

void BakudanManager::Refill() {
    for (int i = 0; i < 3; i++) {
        if (boost::shared_ptr<ThrowBomb> bomb = m_bombs[i].lock()) {
            float alpha = bomb->GetAlpha() + m_owner->GetDeltaTime();
            if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            bomb->SetAlpha(alpha);
        } else {
            m_bombs[i] = CreateThrowBomb(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy),
                                         ThrowBomb::KIND_EGG_PIERROT);
            if (boost::shared_ptr<ThrowBomb> created = m_bombs[i].lock()) {
                created->SetAlpha(0.0f);
            }
        }
    }
    if (!m_sound.m_owner) {
        m_sound = m_owner->PlayLoopSound(SE_EN071_PIERROT01);
    }
}

void BakudanManager::FadeOut() {
    for (int i = 0; i < 3; i++) {
        if (boost::shared_ptr<ThrowBomb> bomb = m_bombs[i].lock()) {
            float alpha = bomb->GetAlpha() - m_owner->GetDeltaTime();
            if (alpha < 0.0f) {
                bomb->Finish();
                m_bombs[i].reset();
            } else {
                bomb->SetAlpha(alpha);
            }
        }
    }
    if (m_sound.m_owner) {
        m_sound.Stop();
    }
}

void BakudanManager::UpdatePositions() {
    for (int i = 0; i < 3; i++) {
        if (boost::shared_ptr<ThrowBomb> bomb = m_bombs[i].lock()) {
            EnemyMotion *motion = m_owner->GetMotion();
            if (motion && motion->GetNodeMatrix(s_bombFrames[i])) {
                bomb->SetMatrix(motion->GetNodeMatrix(s_bombFrames[i]));
            }
        }
    }
}

void PierrotBall::OnHitAfter(AttackCallbackParam &param) {}

PierrotBall::PierrotBall(EggPierrot *owner)
    : m_owner(owner), m_radius(12.0f), m_radiusSpeedScale(1.0f) {
    m_state = STATE_START;
    m_hp = 6.0f;
    m_flags.Clear();
    m_rotation.Clear();

    m_collision = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_owner->GetPosition(), GetRadius(), g_enemyCollisionFlags[0], CULLING_GROUP_BOSS, 0,
        m_owner->GetCharInfo(), g_zeroVector);
    if (m_collision) {
        boost::weak_ptr<CharaColliAttack> attackRef =
            CharaColliManagerSingleton::Instance()->CreateAttack(m_collision);
        if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
            attack->SetAttack(ATTACK_LEVEL_1, 1.0f, ATTACK_KIND_BODY,
                              AttackCallback(boost::bind(&PierrotBall::OnHitBefore, this, _1)),
                              AttackCallback(boost::bind(&PierrotBall::OnHitAfter, this, _1)));
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&PierrotBall::OnDamage, this, _1)));
        }
    }
    m_model.Create(m_owner->GetResourceKey(), EggPierrotFile::BALL_DFF, 0);
    SetTransform(m_owner->GetPosition(), m_owner->GetRotation());
    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_owner->GetCharInfo()),
                              Target::Status::Weapon | Target::Status::GroupEgg);
}

PierrotBall::~PierrotBall() {
    if (m_collision) {
        CharaColliManagerSingleton::Instance()->Release(&m_collision);
    }
    m_rollSound.Stop();
}

void PierrotBall::Update() {
    UpdateRadius();
    Vector3 center(m_owner->GetPosition() + Vector3(0.0f, GetRadius(), 0.0f));
    switch (m_state) {
    case STATE_START:
        m_target->SetFlags(Target::Status::Enabled);
        // fall through
    case STATE_ROLL: {
        Vector3 velocity(m_owner->GetMovementDelta());
        if (!IsNearZero(m_owner->GetDeltaTime())) {
            velocity *= 1.0f / m_owner->GetDeltaTime();
            if (velocity.LengthSquared() > 1.0f) {
                if (m_hp <= 2.0f) {
                    if (!m_rollSound.m_owner || m_rollSound.m_id != SE_EN075_PIERROT05) {
                        m_rollSound.Stop();
                        m_rollSound = m_owner->PlayLoopSound(SE_EN075_PIERROT05);
                    }
                } else if (!m_rollSound.m_owner) {
                    // s_variant is not checked here (the attack sound is): this relies on
                    // EggPierrotTask::Initialize having registered the variant; Finalize resets
                    // it to -1.
                    static const unsigned short s_rollSounds[3] = {
                        SE_EN072_PIERROT02, SE_EN073_PIERROT03, SE_EN074_PIERROT04};
                    m_rollSound = m_owner->PlayLoopSound(s_rollSounds[s_variant]);
                }
            } else if (m_rollSound.m_owner) {
                m_rollSound.Stop();
            }
        }
        Vector3 axis(g_zeroVector);
        if (m_radius > 0.0f) {
            axis = Cross(Vector3(0.0f, 1.0f, 0.0f), velocity) * 1.5f / GetRadius();
        }
        Quat current(RotationToQuat(&m_rotation, ROTATE_ORDER_ZXY));
        Quat spin(axis.x, axis.y, axis.z, 0.0f);
        float dt = m_owner->GetDeltaTime();
        current += spin * current * 0.5f * dt;
        current.Normalize();
        m_rotation = QuatToRotation(current, ROTATE_ORDER_ZXY);
        SetTransform(center, m_rotation);
        break;
    }
    }
    if (m_collision) {
        m_collision->SetPosition(center);
        m_collision->SetRotation(m_rotation);
        m_collision->SetSize(m_radius, 0.0f, 0.0f, -2);
    }
    if (m_target) {
        m_target->SetPosition(center);
    }
    m_model.SetAlpha(m_owner->GetRender()->GetAlpha());
}

void PierrotBall::Explode() {
    int vibration;
    CommonBombType type = COMMON_BOMB_BIG;
    if (m_hp < 2.0f) {
        type = COMMON_BOMB_SMALL;
    } else if (m_hp < 5.0f) {
        type = COMMON_BOMB_NORMAL;
    }
    const Vector3 &center = m_owner->GetPosition() + Vector3(0.0f, m_radius, 0.0f);
    CreateCommonBomb(&center, type, COMMON_BOMB_HIT_PLAYER | COMMON_BOMB_HIT_ENEMY, 1.0f);
    CameraManager::Instance()->StartShake(0.5f,
                                          type == COMMON_BOMB_BIG
                                              ? SonicteamUSA::System::Camera::CAMERA_SHAKE_MEDIUM
                                              : SonicteamUSA::System::Camera::CAMERA_SHAKE_WEAK,
                                          0);
    vibration = 8;
    if (type == COMMON_BOMB_BIG) {
        vibration = 7;
    }
    Vibration::StartWithPos(vibration, &m_owner->GetPosition(), Vibration::PAD_ALL);
    m_owner->PlaySound(SE_EN079_PIERROT09);
}

float PierrotBall::GetRadius() const {
    return m_radius;
}

void PierrotBall::Hide() {
    m_model.Hide();
    m_target->ClearFlags(Target::Status::Enabled);
    m_collision->Disable(-1);
}

void PierrotBall::Show() {
    m_model.Show();
    m_target->SetFlags(Target::Status::Enabled);
    m_collision->Enable(-1);
}

void PierrotBall::UpdateRadius() {
    float target;
    if (m_hp <= 0.0f) {
        target = 0.0f;
    } else if (m_hp <= 2.0f) {
        target = 4.0f;
    } else {
        target = 12.0f * (m_hp / 6.0f);
    }
    if (m_radius != target) {
        float step = 8.0f * m_radiusSpeedScale * m_owner->GetDeltaTime();
        float radius = m_radius;
        float next;
        if (target > radius) {
            next = radius + step;
            if (next > target) {
                next = target;
            }
        } else if (target < radius) {
            next = radius - step;
            if (next < target) {
                next = target;
            }
        } else {
            next = target;
        }
        m_radius = next;
    }
}

void PierrotBall::OnHitBefore(AttackCallbackParam &param) {
    // The attack object is locked without a test: this relies on it living through the callback.
    boost::shared_ptr<CharInfo> attacker = param.m_attacker.lock()->m_owner.lock();
    if (attacker) {
        param.m_direction = param.m_point - attacker->m_position;
    } else {
        param.m_direction = g_zeroVector;
    }
    if (m_owner->IsDamageTimerActive()) {
        boost::shared_ptr<CharInfo> target = param.m_defender.lock()->m_owner.lock();
        if (target && target->GetCategory() == CharInfo::CATEGORY_PLAYER) {
            param.m_isCancelled = true;
        }
    }
}

void PierrotBall::OnDamage(AttackCallbackParam &param) {
    m_flags.Set(FLAG_DAMAGED);
    param.m_result = ATTACK_RESULT_DAMAGED;
    m_radiusSpeedScale += 0.5f;
    if ((m_hp -= param.m_damage) < 0.0f) {
        m_flags.Set(FLAG_HP_DEPLETED);
        m_hp = 0.0f;
    }
}

void PierrotBall::SetTransform(const Vector3 &position, const Angle3 &rotation) {
    Matrix34 matrix;
    matrix = g_identityMatrix;
    matrix.Translate(position);
    matrix.RotateY(rotation.y);
    matrix.RotateX(rotation.x);
    matrix.RotateZ(rotation.z);
    ApplyMatrix(matrix);
}

void PierrotBall::ApplyMatrix(const Matrix34 &matrix) {
    RwFrame *frame = m_model.FindFrame(PierrotBallNode::BALL);
    if (frame) {
        RwMatrix transform;
        ToRwMatrix(&transform, matrix);
        RwMatrixUpdate(&transform);
        RwFrameTransform(frame, &transform, rwCOMBINEREPLACE);
        float scale = m_radius / 12.0f;
        RwV3d scaling = {scale, scale, scale};
        RwFrameScale(frame, &scaling, rwCOMBINEPRECONCAT);
        RwFrameUpdateObjects(frame);
    }
}

EggPierrot::EggPierrot() : EnemyWalkerCommon(ENEMY_EGG_PIERROT) {
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_isTargetInMoveRange = false;
    m_canThrowBomb = false;
}

EggPierrot::~EggPierrot() {
    if (m_bakudan) {
        m_bakudan.reset();
    }
}

void EggPierrot::ResetFromSetData(SetAdapter *owner) {
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

void EggPierrot::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    if (m_setData.appearType == APPEAR_OFFSET) {
        GetPosition().x += m_setData.offsetX;
        GetPosition().y += m_setData.offsetY;
        GetPosition().z += m_setData.offsetZ;
    }
}

void EggPierrot::SetHidden(bool hidden) {
    EnemyStatusCommon::SetHidden(hidden);
    if (hidden) {
        if (m_ball) {
            m_ball->Hide();
        }
        if (m_bakudan) {
            m_bakudan->ClearAll();
        }
    } else {
        if (m_ball) {
            m_ball->Show();
        }
        if (m_bakudan) {
            m_bakudan->SpawnAll();
        }
    }
}

void EggPierrot::CheckAppearance() {
    if (m_setData.appearType == APPEAR_OFFSET && !IsInBoundary(m_control->GetTargetPosition())) {
        m_status->SetHidden(true);
        m_status->SetAppeared(false);
    } else {
        m_status->SetHidden(false);
        m_status->SetAppeared(true);
    }
}

void EggPierrot::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, EggPierrotFile::EGGHORROR_BON);
    unsigned int motionId = resources->GetMotionId(key, EggPierrotFile::EGGPIERROT_MTP);
    static const EnemyModelPartDesc s_modelParts[1] = {
        {EggPierrotFile::BODY_DFF, -1},
    };
    m_render = EnemyRender::Create(key, EnemyModelDesc(s_modelParts, 1), boneId, motionId);
}

void EggPierrot::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
    m_ball = boost::shared_ptr<PierrotBall>(new PierrotBall(this));
    m_bakudan = boost::shared_ptr<BakudanManager>(new BakudanManager(this));
    m_bakudan->SpawnAll();
    field_0x2B8.Clear();
    field_0x2C4 = GetRandomPositionAround(g_zeroVector, 1.0f);
    field_0x2D0.Clear();
    field_0x2DC = 0.0f;
}

void EggPierrot::BeginStatusUpdate(float dt) {
    EnemyStatusCommon::BeginStatusUpdate(dt);
    if (!m_ball && m_targets && m_targets->GetTarget(0) &&
        !m_targets->GetTarget(0)->TestFlags(Target::Status::Weapon)) {
        m_targets->GetTarget(0)->SetFlagWord(m_targets->GetTarget(0)->GetFlags() |
                                             Target::Status::Weapon);
    }
}

void EggPierrot::UpdateMotion(float dt) {
    if (m_ball) {
        GetPosition() += Vector3(0.0f, 2.0f * m_ball->GetRadius(), 0.0f);
    }
    EnemyDispCommon::UpdateMotion(dt);
    if (m_ball) {
        GetPosition() -= Vector3(0.0f, 2.0f * m_ball->GetRadius(), 0.0f);
    }
}

void EggPierrot::UpdateDisplay(float dt) {
    Vector3 position(GetPosition());
    if (m_ball) {
        GetPosition() += Vector3(0.0f, 2.0f * m_ball->GetRadius(), 0.0f);
    }
    EnemyWalkerCommon::UpdateDisplay(dt);
    GetPosition() = position;
    if (m_boundary.IsInMoveRange(m_control->GetTargetPosition())) {
        m_isTargetInMoveRange = true;
    } else {
        m_isTargetInMoveRange = false;
    }
    if (m_bakudan) {
        m_bakudan->Update();
    }
    if (m_ball) {
        m_ball->Update();
        if (m_ball->m_radius <= 0.1f) {
            m_ball.reset();
        }
    }
}

void EggPierrot::OnMotionEvent(EnemyMotionEventArg &event) {
    EnemyDispCommon::OnMotionEvent(event);
    if (event.eventId == MOTION_EVENT_ATTRIBUTE &&
        static_cast<const EnemyMotionAttribute *>(event.payload)->kind ==
            EnemyMotionAttribute::ATTACK &&
        m_canThrowBomb) {
        m_bakudan->SetState(BakudanManager::STATE_THROW);
    }
}

bool EggPierrot::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::EGG_LANDING:
        Vibration::StartWithPos(10, &GetPosition(), Vibration::PAD_ALL);
        if (s_variant != VARIANT_NONE) {
            static const unsigned short s_attackSounds[3] = {SE_EN086_PIERROT16, SE_EN087_PIERROT17,
                                                             SE_EN088_PIERROT18};
            PlaySound(s_attackSounds[s_variant]);
        }
        return true;
    case EnemyDisplayEvent::EGG_FOOTSTEP:
        if (!m_ball) {
            PlaySound(SE_EN092_PIERROT);
            PlayFootstepEffect();
        }
        return true;
    }
    return true;
}

float EggPierrot::GetMaxHp() const {
    return 4.0f;
}

int EggPierrot::GetWaitMotion() const {
    return GetCautionMotion();
}

int EggPierrot::GetMoveMotion() {
    return MOTION_MOVE;
}

int EggPierrot::GetFallMotion() {
    return MOTION_FALL;
}

int EggPierrot::GetCautionMotion() const {
    return IsBallWeak() ? MOTION_OTTOTO : MOTION_WAIT;
}

int EggPierrot::GetAttackMotion() {
    return m_isTargetInMoveRange ? MOTION_DASH_ATTACK : MOTION_WAIT;
}

int EggPierrot::GetDamageMotion() const {
    return MOTION_DAMAGE;
}

int EggPierrot::GetDeadMotion() const {
    return MOTION_DEAD;
}

void EggPierrot::OnDamage(AttackCallbackParam *param) {
    EnemyStatusCommon::OnDamage(param);
}

ScoreId EggPierrot::GetScoreId() {
    return IsEggSpecificStage() ? SCORE_EGG_PIERROT_BODY_SPECIFIC : SCORE_EGG_PIERROT_BODY;
}

void EggPierrot::OnDeath() {
    EnemyStatusCommon::OnDeath();
    StopBakudan();
    if (m_ball) {
        m_ball->Explode();
        m_ball.reset();
    }
}

void EggPierrot::StopBakudan() {
    m_bakudan->SetState(BakudanManager::STATE_FADE_OUT);
}

void EggPierrot::StartBakudan() {
    m_bakudan->SetState(BakudanManager::STATE_START);
}

bool EggPierrot::IsBallWeak() const {
    if (m_ball && m_ball->m_hp <= 2.0f) {
        return true;
    }
    return false;
}

const char *EggPierrotTask::s_name = "EggPierrot";

EggPierrotTask::EggPierrotTask(Task *parent, SetAdapter *owner)
    : EnemyTemplate<EggPierrot, EggPierrotAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

EggPierrotTask::~EggPierrotTask() {}

static const char *s_appearTypeLabels[2] = {
    "AppearType : WANDER",
    "AppearType : OFFSET",
};

/* Label callback of the AppearType and OffsetPos entries: the label of the appear type (recording
 * it), and the entry's own name for the three offsets with APPEAR_OFFSET (name inferred). */
const char *GetEggPierrotParamLabel(GadgetParamCursor *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 7:
        // m_value indexes the labels unchecked: it assumes the editor keeps the value in range.
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 10:
    case 11:
    case 12:
        if (s_appearType == EggPierrot::APPEAR_OFFSET) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    }
    return "";
}

/* Registers the resource file of the stage's variant (stages 300 and 301: horror; 501 and 602:
 * busou; others: pierro) and records the variant for the sound tables. */
void EggPierrotTask::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    switch (g_gameState.currentStage.stageNumber) {
    case 300:
    case 301:
        s_variant = VARIANT_HORROR;
        resources->Register(RESOURCE_EGG_PIERROT,
                            new ResourceOneFile("enemy/EggPierrotData_horror.one", false));
        break;
    case 501:
    case 602:
        s_variant = VARIANT_BUSOU;
        resources->Register(RESOURCE_EGG_PIERROT,
                            new ResourceOneFile("enemy/EggPierrotData_busou.one", false));
        break;
    default:
        s_variant = VARIANT_PIERRO;
        resources->Register(RESOURCE_EGG_PIERROT,
                            new ResourceOneFile("enemy/EggPierrotData_pierro.one", false));
        break;
    }
}

void EggPierrotTask::Finalize() {
    s_variant = VARIANT_NONE;
    ResourceManager::Instance()->Remove(RESOURCE_EGG_PIERROT);
}

void EggPierrotTask::Create(SetAdapter *owner) {
    new EggPierrotTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetEggPierrotParamLabel, 0},
    {PARAM_SINT32, "NOT_USE", 0, 0, 0, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "BakudanTime", 0, 0, 0, 5.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "OffsetPos_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPierrotParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPierrotParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPierrotParamLabel, 0},
    {PARAM_END},
};

/* Descriptor for the "EGG_PIERROT" gadget type (name inferred). */
GadgetTypeInfo g_eggPierrotGadgetTypeInfo = {
    "EGG_PIERROT",
    EggPierrotTask::Initialize,
    EggPierrotTask::Finalize,
    EggPierrotTask::Create,
    0,
    0,
    0x78,
    2,
    0,
    5,
    s_paramInfo,
};

} // namespace EggPierrot
