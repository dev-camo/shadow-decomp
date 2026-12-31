/* EggShadowAndroid, the EGG_SHADOWANDROID enemy: the enemy part, its belt task and its gadget task
 * (class names from RTTI); original filename unknown. Functions are defined in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Enemy/EggShadowAndroid.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/ColorARGB.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Enemy/EnemyCharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/LockonTarget.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Debug/TestEffBelt.h"
#include "Game/Motion/MotionSequence.h"
#include "Game/GameState/GameState.h"
#include "Game/Common/CharacterResourceManager.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Enemy/EnemyManager.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Enemy/EnemyMotionId.h"
#include "Game/Enemy/EnemyNode.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Player/PlayerShadowMotionId.h"
#include "Game/Math/Random.h"
#include "Game/Common/TaskManager.h"

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace EggShadowAndroid {

const char *GetEggShadowAndroidParamLabel(GadgetParamCursor *cursor);

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). Most
 * of them play motions of the player, from SHADOW.MTP. Two play motions of the enemy's own file and
 * are not const: the constructor sets their motions from the number of the first one in that file.
 * Nothing asks for the sequence 13 (s_unusedGuardMotions). */
const MotionSequenceEntry s_waitMotions[1] = {
    {Player::Shadow::MOTION_SH_IDLE, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_waitAction1Motions[1] = {
    {Player::Shadow::MOTION_SH_IDLE_F, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_waitAction2Motions[1] = {
    {Player::Shadow::MOTION_SH_IDLE_B, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_moveMotions[1] = {
    {Player::Shadow::MOTION_SH_RUN, -1, -1, 5, MOTION_LOOP},
};
const MotionSequenceEntry s_fallMotions[2] = {
    {Player::Shadow::MOTION_SH_JUMP_02_D, -1, -1, 20, MOTION_LOOP_IN_AIR},
    {Player::Shadow::MOTION_SH_JUMP_02_E, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_jumpStartMotions[2] = {
    {Player::Shadow::MOTION_SH_JUMP_A, -1, -1, 10, MOTION_ONCE},
    {Player::Shadow::MOTION_SH_JUMP_B, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_jumpMotions[1] = {
    {Player::Shadow::MOTION_SH_JUMP_C, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_homingJump1Motions[1] = {
    {Player::Shadow::MOTION_SH_JUMP_TRICKA, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_homingJump2Motions[1] = {
    {Player::Shadow::MOTION_SH_JUMP_TRICKB, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_homingJump3Motions[1] = {
    {Player::Shadow::MOTION_SH_JUMP_TRICKC, -1, -1, 10, MOTION_ONCE},
};
static MotionSequenceEntry s_attackMotions[1] = {
    {SHADOW_PICK, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_damageFrontMotions[3] = {
    {Player::Shadow::MOTION_SH_DAM_M_A, -1, -1, 0, MOTION_ONCE},
    {Player::Shadow::MOTION_SH_DAM_M_B, -1, -1, 0, MOTION_LOOP_IN_AIR},
    {Player::Shadow::MOTION_SH_DAM_M_C, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_damageBackMotions[3] = {
    {Player::Shadow::MOTION_SH_DAM_M_F_A, -1, -1, 0, MOTION_ONCE},
    {Player::Shadow::MOTION_SH_DAM_M_F_B, -1, -1, 0, MOTION_LOOP_IN_AIR},
    {Player::Shadow::MOTION_SH_DAM_M_F_C, -1, -1, 0, MOTION_ONCE},
};
static MotionSequenceEntry s_unusedGuardMotions[1] = {
    {SHADOW_GUARD, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_deadMotions[1] = {
    {Player::Shadow::MOTION_SH_MISS, -1, -1, 0, MOTION_ONCE},
};
const MotionSequence s_motionSequences[15] = {
    {s_waitMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitAction1Motions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitAction2Motions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_moveMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_fallMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_jumpStartMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_jumpMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_homingJump1Motions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_homingJump2Motions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_homingJump3Motions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_attackMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_damageFrontMotions, 3, NEXT_SEQUENCE_DEFAULT},
    {s_damageBackMotions, 3, NEXT_SEQUENCE_DEFAULT},
    {s_unusedGuardMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_deadMotions, 1, NEXT_SEQUENCE_DEFAULT},
};
static MotionSequenceTable s_motionTable = {s_motionSequences, 15};

const char *EggShadowAndroidTask::s_name = "EggShadowAndroid";

static const char *s_appearTypeLabels[2] = {
    "AppearType : STAND",
    "AppearType : OFFSET",
};

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetEggShadowAndroidParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggShadowAndroidParamLabel,
     0},
    {PARAM_SINGLE, "OffsetPos_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggShadowAndroidParamLabel,
     0},
    {PARAM_SINGLE, "OffsetPos_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggShadowAndroidParamLabel,
     0},
    {PARAM_END},
};

/* Descriptor for the "EGG_SHADOWANDROID" gadget type (name inferred). */
GadgetTypeInfo g_eggShadowAndroidGadgetTypeInfo = {
    "EGG_SHADOWANDROID",
    EggShadowAndroidTask::Initialize,
    EggShadowAndroidTask::Finalize,
    EggShadowAndroidTask::Create,
    0,
    0,
    0x7A,
    2,
    0,
    5,
    s_paramInfo,
};

/* The model part and the model resource index of the display model (name inferred). */
const EnemyModelPartDesc s_androidModelParts[1] = {
    {EggShadowAndroidFile::SHADOW_DFF, -1},
};

/* The colour of the belt (constructed at startup). */
static const ColorARGB s_beltColor = ColorARGB(0x7F, 0x40, 0);

Belt::Belt(Task *parent, EggShadowAndroid *owner, float width) : Task(parent), m_owner(owner) {
    m_name = "Android Belt";
    m_belt = new Test::EffBelt(60, width, s_beltColor);
    if (m_owner) {
        m_owner->StartFlightEffect();
    }
}

Belt::~Belt() {
    if (m_belt) {
        m_belt->Finish();
    }
    if (m_owner) {
        m_owner->StopFlightEffect();
    }
}

/* Drops the belt once it has finished and finishes the task without one; otherwise adds the
 * position of the owner's sh_root node as the next point. The owner is not tested here, unlike in
 * the constructor and destructor: the owner's destructor clears the belt through Belt::Stop, so
 * this path only runs while the owner exists. The original tests the belt a second time after the
 * early return. */
void Belt::Update(float dt) {
    if (m_belt && !m_belt->IsAlive()) {
        m_belt = NULL;
    }
    if (!m_belt) {
        Finish();
        return;
    }

    if (m_belt) {
        m_belt->AddPoint(GetTranslation(m_owner->GetNodeMatrix(EggShadowAndroidNode::SH_ROOT)));
    }
}

/* Stops the belt and the owner's flight effect, leaving m_owner set so ~Belt calls
 * StopFlightEffect once more when the task is destroyed (including the live-owner case where
 * RejectHoming::Exit stops the belt just before Falling::Enter starts a new flight effect).
 * ~EggShadowAndroidTask detaches owned Belt siblings in portable builds so that call cannot reach
 * a destroyed owner. */
void Belt::Stop() {
    if (m_belt) {
        m_belt->Stop();
        m_belt = NULL;
    }
    if (m_owner) {
        m_owner->StopFlightEffect();
    }
}

EggShadowAndroid::EggShadowAndroid()
    : EnemyWalkerCommon(ENEMY_EGG_SHADOW_ANDROID), m_beltTask(NULL), m_hitByHomingAttack(false),
      m_noGravity(false) {
    SetEnemy(this);
    m_muzzleIndex = 0;
    m_waitMotionCount = RandomInt(5) + 2;
    unsigned int motion = ResourceManager::Instance()->GetMotionId(
        RESOURCE_EGG_SHADOW_ANDROID, EggShadowAndroidFile::EGGSHADOWANDROID_MTP);
    s_attackMotions[0].motion = motion + (SHADOW_PICK - 1);
    s_unusedGuardMotions[0].motion = motion + (SHADOW_GUARD - 1);
    SetMotionTable(&s_motionTable);
    m_jumpEffectMatrix.SetIdentity();
    m_flightEffectMatrix.SetIdentity();
}

EggShadowAndroid::~EggShadowAndroid() {
    StopBelt();
}

void EggShadowAndroid::ResetFromSetData(SetAdapter *owner) {
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

void EggShadowAndroid::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    if (m_setData.appearType == APPEAR_OFFSET) {
        GetPosition().x += m_setData.offsetX;
        GetPosition().y += m_setData.offsetY;
        GetPosition().z += m_setData.offsetZ;
    }
}

void EggShadowAndroid::CheckAppearance() {
    if (m_setData.appearType == APPEAR_OFFSET && !IsInBoundary(m_control->GetTargetPosition())) {
        m_status->SetHidden(true);
        m_status->SetAppeared(false);
        return;
    }
    m_status->SetHidden(false);
    m_status->SetAppeared(true);
}

void EggShadowAndroid::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    unsigned int boneId =
        resources->GetBoneId(m_enemy->GetResourceKey(), EggShadowAndroidFile::SHADOW_BON);
    int shadowKey = CharacterResourceManagerSingleton::Instance()->GetResourceKey(
        CharacterResourceManager::KIND_SHADOW);
    unsigned int motionId = resources->GetMotionId(shadowKey, "SHADOW.MTP");
    m_render = EnemyRender::Create(m_enemy->GetResourceKey(),
                                   EnemyModelDesc(s_androidModelParts, 1), boneId, motionId);
}

void EggShadowAndroid::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
}

void EggShadowAndroid::UpdateDisplay(float dt) {
    EnemyWalkerCommon::UpdateDisplay(dt);
    if (GetCurrentMotion() == MOTION_JUMP_START || GetCurrentMotion() == MOTION_JUMP ||
        GetCurrentMotion() == MOTION_HOMING_JUMP1 || GetCurrentMotion() == MOTION_HOMING_JUMP2 ||
        GetCurrentMotion() == MOTION_HOMING_JUMP3) {
        m_noGravity = true;
    } else {
        m_noGravity = false;
    }
    if (!m_jumpEffect.expired()) {
        m_jumpEffectMatrix = *GetNodeMatrix(EggShadowAndroidNode::SH_ROOT);
        m_jumpEffectMatrix.Translate(Vector3(0.0f, MetersToUnits(0.12f), MetersToUnits(-0.16f)));
    }
    if (!m_flightEffect.expired()) {
        Vector3 direction(GetVelocity().Normalized());
        Angle2 angles = ForwardToAngles(direction);
        m_flightEffectMatrix.SetIdentity();
        m_flightEffectMatrix.Translate(
            GetTranslation(GetNodeMatrix(EggShadowAndroidNode::SH_ROOT)));
        m_flightEffectMatrix.Translate(direction * 5.0f);
        m_flightEffectMatrix.RotateY(angles.y);
        m_flightEffectMatrix.RotateX(angles.x);
    }
}

void EggShadowAndroid::EndStatusUpdate(float dt) {
    EnemyStatusCommon::EndStatusUpdate(dt);
    m_hitByHomingAttack = false;
}

void EggShadowAndroid::OnMotionEvent(EnemyMotionEventArg &event) {
    EnemyDispCommon::OnMotionEvent(event);
    if (event.eventId == MOTION_EVENT_ATTRIBUTE) {
        // Unlike EggLastMech's handler, this one does not test the payload for null: it assumes
        // that each MOTION_EVENT_ATTRIBUTE of the model carries one.
        const EnemyMotionAttribute *attribute =
            static_cast<const EnemyMotionAttribute *>(event.payload);
        if (attribute->kind == EnemyMotionAttribute::ATTACK) {
            if (attribute->parameter == ATTACK_EVENT_LOCKON) {
                CreateLockonTarget();
                if (++m_muzzleIndex > 7) {
                    m_muzzleIndex = 0;
                }
            } else if (attribute->parameter == ATTACK_EVENT_SHOOT) {
                ShootMissile();
            }
        }
    }
}

/* Both paths return true, as in the original. */
bool EggShadowAndroid::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    return true;
}

void EggShadowAndroid::CreateLockonTarget() {
    m_lockonTarget = boost::shared_ptr<Weapon::LockonTarget>(new Weapon::LockonTarget());
    if (m_lockonTarget) {
        boost::weak_ptr<CharInfo> target =
            PlayerManager::Instance()->GetNearestPlayer(&GetPosition());
        if (!target.expired()) {
            boost::shared_ptr<CharInfo> character = target.lock();
            boost::shared_ptr<Player::PlayerBase> player =
                boost::dynamic_pointer_cast<Player::PlayerBase>(character);
            if (player && player->m_target) {
                m_lockonTarget->SetTarget(player->m_target->GetTarget());
                m_lockonTarget->CreateMark();
                PlaySound(SE_EN093_SDLOCKON);
            }
        }
    }
}

void EggShadowAndroid::ReleaseLockonTarget() {
    if (m_lockonTarget) {
        m_lockonTarget.reset();
    }
}

void EggShadowAndroid::ShootMissile() {
    if (m_lockonTarget) {
        Matrix34 *frame = GetNodeMatrix(m_muzzleIndex * EggShadowAndroidNode::MUZZLE_STRIDE +
                                        EggShadowAndroidNode::FIRST_MUZZLE);
        if (frame) {
            Vector3 position;
            GetTranslation(&position, frame);
            Vector3 direction(0.0f, 0.0f, -1.0f);
            direction = frame->TransformDirection(direction);
            Weapon::Bullet::BulletParam params(boost::weak_ptr<CharInfo>(m_enemy->GetCharInfo()),
                                               m_lockonTarget, Weapon::Bullet::Side::Enemy,
                                               position, direction, g_zeroVector);
            g_eggShadowAndroidBulletDescription.create(params);
            PlaySound(SE_EN094_SDMISSILE);
        }
        m_lockonTarget.reset();
    }
}

float EggShadowAndroid::GetMaxHp() const {
    return 8.0f;
}

int EggShadowAndroid::GetWaitMotion() const {
    if (--m_waitMotionCount < 0) {
        m_waitMotionCount = RandomInt(5) + 2;
        if (RandomInt(255) & 1) {
            return MOTION_WAIT_ACTION1;
        }
        return MOTION_WAIT_ACTION2;
    }
    return MOTION_WAIT;
}

int EggShadowAndroid::GetMoveMotion() {
    return MOTION_MOVE;
}

int EggShadowAndroid::GetFallMotion() {
    return MOTION_FALL;
}

int EggShadowAndroid::GetCautionMotion() const {
    return MOTION_WAIT;
}

int EggShadowAndroid::GetAttackMotion() {
    return MOTION_ATTACK;
}

int EggShadowAndroid::GetDamageMotion() const {
    return GetDamageDirection() == DAMAGE_FRONT ? MOTION_DAMAGE_FRONT : MOTION_DAMAGE_BACK;
}

int EggShadowAndroid::GetDeadMotion() const {
    return MOTION_DEAD;
}

float EggShadowAndroid::GetGravity() const {
    if (m_noGravity) {
        return 0.0f;
    }
    return EnemyParamCommon::GetGravity();
}

void EggShadowAndroid::OnDamage(AttackCallbackParam *param) {
    boost::shared_ptr<CharaColliAttack> attack(param->m_attacker);
    if (attack->m_kindFlags & ATTACK_KIND_HOMING_ATTACK) {
        m_hitByHomingAttack = true;
    }
    u32 mask = ATTACK_KIND_DASH | ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_VEHICLE |
               ATTACK_KIND_BULLET | ATTACK_KIND_STICK | ATTACK_KIND_LASER | ATTACK_KIND_EXPLOSION |
               ATTACK_KIND_HOMING_BULLET;
    if (!m_damageFlags.Test(DAMAGE_NO_HOMING)) {
        mask |= ATTACK_KIND_HOMING_ATTACK;
    }
    if (mask & attack->m_kindFlags) {
        EnemyStatusCommon::OnDamage(param);
        return;
    }
    param->m_result = ATTACK_RESULT_BLOCKED;
}

ScoreId EggShadowAndroid::GetScoreId() {
    return IsEggSpecificStage() ? SCORE_EGG_SHADOW_ANDROID_SPECIFIC : SCORE_EGG_SHADOW_ANDROID;
}

void EggShadowAndroid::StartBelt() {
    if (!m_beltTask) {
        m_beltTask = new Belt(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), this, 5.0f);
    }
}

void EggShadowAndroid::StopBelt() {
    if (m_beltTask) {
        m_beltTask->Stop();
        m_beltTask = NULL;
    }
}

/* StartJumpEffect and StartFlightEffect start COMMON_EFFECT_JUMP_BALL_A and
 * COMMON_EFFECT_JUMP_BALL_B on m_jumpEffectMatrix and m_flightEffectMatrix unless they are already
 * running. They dereference the locked character info without testing it, assuming the enemy's own
 * character info is alive while the enemy is. */
void EggShadowAndroid::StartJumpEffect() {
    if (m_jumpEffect.expired()) {
        m_jumpEffect = LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, &m_jumpEffectMatrix,
                                                   COMMON_EFFECT_JUMP_BALL_A,
                                                   &GetCharInfo().lock()->GetFrameTime()->scale);
    }
}

void EggShadowAndroid::StopJumpEffect() {
    if (!m_jumpEffect.expired()) {
        m_jumpEffect.lock()->SetStopRequested();
        m_jumpEffect.reset();
    }
}

void EggShadowAndroid::StartFlightEffect() {
    if (m_flightEffect.expired()) {
        m_flightEffect = LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, &m_flightEffectMatrix,
                                                     COMMON_EFFECT_JUMP_BALL_B,
                                                     &GetCharInfo().lock()->GetFrameTime()->scale);
    }
}

void EggShadowAndroid::StopFlightEffect() {
    if (!m_flightEffect.expired()) {
        m_flightEffect.lock()->SetStopRequested();
        m_flightEffect.reset();
    }
}

bool EggShadowAndroid::IsHitByHomingAttack() {
    return m_hitByHomingAttack;
}

void EggShadowAndroid::UpdatePosition() {
    Player::PlayerStatusFlags status;
    if (m_moveFlags.Test(0)) {
        status.Set(Player::PlayerStatus::OnGround);
    }
    if (m_moveFlags.Test(MOVE_HOMING)) {
        status.Set(Player::PlayerStatus::AirAttack);
    }
    GetAcceleration() += Vector3(0.0f, -320.0f, 0.0f);
    IntegratePlayerMotion(&GetPosition(), &GetVelocity(), GetAcceleration(),
                          Vector3(0.0f, 1.0f, 0.0f), status, GetDeltaTime());
    GetAcceleration().Clear();
}

EggShadowAndroidTask::EggShadowAndroidTask(Task *parent, SetAdapter *owner)
    : EnemyTemplate<EggShadowAndroid, EggShadowAndroidAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

EggShadowAndroidTask::~EggShadowAndroidTask() {
    //! @bug StartBelt attaches Belt to TaskRoot::Enemy as a sibling of EggShadowAndroidTask, and
    //! Belt::Stop (USA (GUPE8P) 0x8029D83C, Japan (GUPJ8P) 0x8029DC54, PAL (GUPP8P) 0x8029DC48)
    //! leaves m_owner set. Because the two tasks are siblings, Belt can outlive the enemy (after
    //! RequestFinish before Belt::Update finishes it, or when TaskManager::ResetSetObjects marks
    //! both finished and Task::UpdateDescendants deletes the enemy before the belt), and ~Belt
    //! (0x8029D928 / 0x8029DD40 / 0x8029DD34) then calls m_owner->StopFlightEffect() on the freed
    //! enemy. Portable builds stop any active belt and detach every live Belt sibling owned by
    //! this enemy before ~Task unlinks it, which also covers a belt already stopped by
    //! RejectHoming::Exit while keeping live-owner RejectHoming::Exit -> Falling::Enter timing
    //! unchanged.
#ifndef SHADOW_MATCHING
    StopBelt();
    if (m_parent) {
        for (Task *sibling = m_parent->m_child; sibling; sibling = sibling->m_next) {
            if (sibling == static_cast<Task *>(this)) {
                continue;
            }
            Belt *belt = dynamic_cast<Belt *>(sibling);
            if (belt && belt->m_owner == static_cast<EggShadowAndroid *>(this)) {
                belt->m_owner = NULL;
            }
        }
    }
#endif
}

/* Label callback of the AppearType and OffsetPos entries: the label of the AppearType value
 * (recording it), and the entry names of the OffsetPos entries for APPEAR_OFFSET (name
 * inferred). */
const char *GetEggShadowAndroidParamLabel(GadgetParamCursor *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 7:
        // m_value indexes the two labels unchecked: it assumes the editor keeps AppearType at 0
        // or 1.
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 8:
    case 9:
    case 10:
        if (s_appearType == EggShadowAndroid::APPEAR_OFFSET) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    }
    return "";
}

void EggShadowAndroidTask::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_EGG_SHADOW_ANDROID,
                        new ResourceOneFile("enemy/EggShadowAndroidData.one", false));
}

void EggShadowAndroidTask::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_EGG_SHADOW_ANDROID);
}

void EggShadowAndroidTask::Create(SetAdapter *owner) {
    new EggShadowAndroidTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

} // namespace EggShadowAndroid
