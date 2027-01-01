/* BkWorm, the BK_WORM enemy (class names from RTTI); original filename unknown. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Enemy/BkWorm.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Enemy/EnemyCharInfo.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/LockonTarget.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Enemy/EnemyMotionId.h"
#include "Game/Enemy/EnemyNode.h"
#include "Game/Gadget/Common/ScatteringWeapon.h"
#include "Game/Collision/RangeBase.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Math/Random.h"
#include "Game/Common/TaskManager.h"

using Effect::System::EffectElement;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;

/* All three hole effects pass this upward vector to LaunchAtDirection. The angle conversion sets
 * its length. Events 5 and 10 use COMMON_EFFECT_WORM_HOLE_0601 on stage 601 and
 * COMMON_EFFECT_WORM_HOLE elsewhere. */
static const Vector3 s_holeDirection(0.0f, ToRadians(90.0f), 0.0f);

/* The nodes of the model that each WeaponType shoots from. */
const int s_normalNodeIds[2] = {BkWormNode::SHOOTER_DOWN, BkWormNode::SHOOTER_LEFT};
const int s_wideNodeIds[6] = {
    BkWormNode::SHOOTER_DOWN,   BkWormNode::SHOOTER_LEFT,   BkWormNode::SHOOTER_RIGHT,
    BkWormNode::SHOOTER_DOWN_1, BkWormNode::SHOOTER_LEFT_1, BkWormNode::SHOOTER_RIGHT_1,
};
const int s_bigNodeIds[2] = {BkWormNode::SHOOTER_DOWN, BkWormNode::SHOOTER_RIGHT};

const BkWormWeaponParam s_weaponParams[3] = {
    {s_normalNodeIds, 2, Weapon::Kind::WormShooter},
    {s_wideNodeIds, 6, Weapon::Kind::WideWormShooter},
    {s_bigNodeIds, 2, Weapon::Kind::BigWormShooter},
};

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_waitMotions[1] = {
    {BKWORM_STAND, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_waitAppearMotions[1] = {
    {BKWORM_MOVE, 160, 160, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_appearMotions[1] = {
    {BKWORM_APPEAR, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_attackMotions[1] = {
    {BKWORM_SHOOT, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_damageMotions[1] = {
    {BKWORM_DAMAGE, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_moveMotions[1] = {
    {BKWORM_MOVE, -1, -1, 30, MOTION_ONCE},
};
const MotionSequence s_motionSequences[6] = {
    {s_waitMotions, 1, NEXT_SEQUENCE_DEFAULT},    {s_appearMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitAppearMotions, 1, NEXT_SEQUENCE_NONE}, {s_attackMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_damageMotions, 1, NEXT_SEQUENCE_DEFAULT},  {s_moveMotions, 1, NEXT_SEQUENCE_NONE},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 6};

const char *BkWormBase::s_name = "BkWormBase";

/* Each weapon type pairs a clump with its bone file in BkWormData.one. */
const EnemyModelPartDesc s_wormModels[3] = {
    {BkWormFile::BKWORM_DFF, -1},
    {BkWormFile::BKWORM6_DFF, -1},
    {BkWormFile::BKWORMBIG_DFF, -1},
};
const int s_wormBoneIndices[3] = {BkWormFile::BKWORM_BON, BkWormFile::BKWORM6_BON,
                                  BkWormFile::BKWORMBIG_BON};

BkWormBase::BkWormBase() : EnemyWalkerCommon(ENEMY_BK_WORM) {
    SetEnemy(this);
    SetPushOutEnabled(false);
    m_wallCheckEnabled = false;
    m_voiceTimer = RandomRange(8.0f, 12.0f);
}

BkWormBase::~BkWormBase() {
    boost::shared_ptr<EffectElement> effect = m_breathEffect.lock();
    if (effect) {
        effect->SetMatrixSource(0);
        effect->RequestStop();
    }
    for (int i = 0; i < HOLE_COUNT; i++) {
        StopHoleEffect(static_cast<Hole>(i));
    }
    for (int i = 0; i < 6; i++) {
        m_lockonTargets[i].reset();
    }
}

ScoreId BkWormBase::GetScoreId() {
    return SCORE_BK_WORM;
}

void BkWormBase::CheckAppearance() {
    if (m_enemy->IsInBoundary(m_enemy->GetPosition())) {
        SetAppeared(true);
    }
}

void BkWormBase::OnDamage(AttackCallbackParam *param) {
    if (param->m_defenderRange && param->m_defenderRange->m_id == BkWormNode::HEAD) {
        EnemyStatusCommon::OnDamage(param);
        return;
    }
    if (!param->m_attacker.expired()) {
        if (param->m_attacker.lock()->m_kindFlags & (ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_VEHICLE |
                                                     ATTACK_KIND_STICK | ATTACK_KIND_EXPLOSION)) {
            EnemyStatusCommon::OnDamage(param);
            return;
        }
    }
    PlaySound(SE_EN037_BKWORMNODMG);
    param->m_result = ATTACK_RESULT_BLOCKED;
}

void BkWormBase::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, s_wormBoneIndices[m_setData.weaponType]);
    u32 motionId = resources->GetMotionId(key, BkWormFile::BKWORM_MTP);
    m_render = EnemyRender::Create(key, EnemyModelDesc(&s_wormModels[m_setData.weaponType], 1),
                                   boneId, motionId);
}

void BkWormBase::OnDeath() {
    // Declared ahead of their first use as the original compile needs: initialising them at their
    // declarations (same statement order) swaps their registers, r29 and r30, in four words.
    int weaponType;
    Matrix34 *frame;

    EnemyStatusCommon::OnDeath();
    frame = GetNodeMatrix(BkWormNode::HEAD);
    weaponType = m_setData.weaponType;
    SpawnScatteringWeapon(GetMatrixTranslation(*frame), GetRotation(), Vector3(0.0f, 40.0f, 0.0f),
                          s_weaponParams[weaponType].kind, -1);
}

void BkWormBase::UpdateDisplay(float dt) {
    EnemyWalkerCommon::UpdateDisplay(dt);
    if (!IsDead() && IsDamaged() && !WasDamaged()) {
        AudioManager::Instance()->Play(SE_EN042_BKWORMVOICE2, &m_enemy->GetPosition(), 0,
                                       SE_OPTION_POSITION);
    } else {
        if (m_enemy->IsInBoundary(m_enemy->m_control->GetTargetPosition())) {
            if ((m_voiceTimer -= dt) < 0.0f) {
                m_voiceTimer = RandomRange(8.0f, 12.0f);
                PlayVoice(SE_EN041_BKWORMVOICE1);
            }
        }
    }
    if (m_enemy->m_status->IsHidden()) {
        boost::shared_ptr<EffectElement> effect = m_breathEffect.lock();
        if (effect) {
            effect->RequestStop();
        }
    } else if (m_breathEffect.expired()) {
        Matrix34 *frame = GetNodeMatrix(BkWormNode::HEAD);
        m_breathEffect = LaunchEnemyEffectFollowingMatrix(frame, COMMON_EFFECT_WORM_BREATH);
    }
}

int BkWormBase::GetWaitMotion() const {
    return m_enemy->m_status->HasAppeared() ? MOTION_WAIT : MOTION_APPEAR;
}

int BkWormBase::GetDamageMotion() const {
    return MOTION_DAMAGE;
}

void BkWormBase::PlayDeathEffect() {
    Matrix34 *frame = GetNodeMatrix(m_enemy->m_parameter->GetCenterNodeId());
    if (frame) {
        AudioManager::Instance()->Play(SE_EN009_BKEXPLOSION, &m_enemy->GetPosition(), 0,
                                       SE_OPTION_POSITION);
        AudioManager::Instance()->Play(SE_EN043_BKWORMVOICE3, &m_enemy->GetPosition(), 0,
                                       SE_OPTION_POSITION);
        LaunchEnemyEffectAtMatrix(frame, COMMON_EFFECT_WORM_DEAD);
    }
}

bool BkWormBase::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::BK_WORM_APPEAR:
        CameraManager::Instance()->StartShake(0.5f, SonicteamUSA::System::Camera::CAMERA_SHAKE_WEAK,
                                              0);
        Vibration::StartWithPos(8, &GetPosition(), Vibration::PAD_ALL);
        PlaySound(SE_EN035_BKWORMAPPEAR);
        if (g_gameState.currentStage.stageNumber == 601) {
            LaunchEnemyEffectAtDirection(m_enemy->GetPosition(), &s_holeDirection,
                                         COMMON_EFFECT_WORM_HOLE_0601);
        } else {
            LaunchEnemyEffectAtDirection(m_enemy->GetPosition(), &s_holeDirection,
                                         COMMON_EFFECT_WORM_HOLE);
        }
        break;
    case EnemyDisplayEvent::BK_WORM_CHARGE:
        PlaySound(SE_EN039_BKWORMCHARGE);
        break;
    case EnemyDisplayEvent::BK_WORM_LOCKON:
        PlaySound(SE_EN038_BKWORMLOCKON);
        LockOn();
        break;
    case EnemyDisplayEvent::BK_WORM_SHOOT:
        Shoot();
        break;
    case EnemyDisplayEvent::BK_WORM_MOVE:
        CameraManager::Instance()->StartShake(0.5f, SonicteamUSA::System::Camera::CAMERA_SHAKE_WEAK,
                                              0);
        Vibration::StartWithPos(8, &GetPosition(), Vibration::PAD_ALL);
        StopHoleEffect(HOLE_APPEAR);
        AudioManager::Instance()->Play(SE_EN035_BKWORMAPPEAR, &m_enemy->GetDestination(), 0,
                                       SE_OPTION_POSITION);
        if (g_gameState.currentStage.stageNumber == 601) {
            LaunchEnemyEffectAtDirection(m_enemy->GetDestination(), &s_holeDirection,
                                         COMMON_EFFECT_WORM_HOLE_0601);
        } else {
            LaunchEnemyEffectAtDirection(m_enemy->GetDestination(), &s_holeDirection,
                                         COMMON_EFFECT_WORM_HOLE);
        }
        break;
    }
    return true;
}

void BkWormBase::PlayHoleEffect(const Vector3 &position, Hole hole) {
    StopHoleEffect(hole);
    m_holeEffects[hole] =
        LaunchEnemyEffectAtDirection(position, &s_holeDirection, COMMON_EFFECT_WORMHOLE);
}

void BkWormBase::StopHoleEffect(Hole hole) {
    boost::shared_ptr<EffectElement> effect = m_holeEffects[hole].lock();
    if (effect) {
        effect->RequestStop();
    }
}

void BkWormBase::ShootBullet(Matrix34 *frame, const boost::shared_ptr<Weapon::LockonTarget> &target,
                             Weapon::Kind::Id kind) {
    if (frame) {
        Vector3 position;
        GetTranslation(&position, frame);
        Vector3 direction(0.0f, 0.0f, -1.0f);
        direction = frame->TransformDirection(direction);
        Weapon::Bullet::BulletParam params(boost::weak_ptr<CharInfo>(m_enemy->GetCharInfo()),
                                           target, Weapon::Bullet::Side::Enemy, position, direction,
                                           g_zeroVector);
        Weapon::Bullet::Create(kind, params);
    }
}

void BkWormBase::LockOn() {
    const BkWormWeaponParam &weapon = s_weaponParams[m_setData.weaponType];
    for (int i = 0; i < weapon.nodeCount; i++) {
        m_lockonTargets[i] = boost::shared_ptr<Weapon::LockonTarget>(new Weapon::LockonTarget());
        boost::weak_ptr<CharInfo> target = PlayerManager::Instance()->GetPlayer(g_player1Id);
        boost::shared_ptr<CharInfo> character = target.lock();
        if (character) {
            boost::shared_ptr<Player::PlayerBase> player =
                boost::dynamic_pointer_cast<Player::PlayerBase>(character);
            if (player && player->m_target) {
                m_lockonTargets[i]->SetTarget(player->m_target->GetTarget());
                m_lockonTargets[i]->CreateMark();
            }
        }
    }
}

void BkWormBase::Shoot() {
    const BkWormWeaponParam &weapon = s_weaponParams[m_setData.weaponType];
    for (int i = 0; i < weapon.nodeCount; i++) {
        Matrix34 *frame = GetNodeMatrix(weapon.nodeIds[i]);
        if (frame) {
            ShootBullet(frame, m_lockonTargets[i], weapon.kind);
            m_lockonTargets[i].reset();
            if (i & 1) {
                PlaySound(SE_EN040_BKWORMSHOOTER);
            }
        }
    }
}

/* This placement flag lets the worm ignore the usual check for a lethal surface. */
bool BkWorm::IsOnDeadlyGround() {
    if (TEnemySetTask::m_owner &&
        TEnemySetTask::m_owner->TestFlags(SetAdapter::FLAG_TYPE_SPECIFIC)) {
        return false;
    }
    return m_onDeadlyGround;
}

static const char *s_weaponTypeLabels[3] = {
    "WeaponType : NORMAL",
    "WeaponType : WIDE",
    "WeaponType : BIG",
};

/* Label callback of the WeaponType entry (name inferred): for entry 7 (WeaponType) it returns the
 * label of the entry's value, for any other entry an empty string. */
const char *GetBkWormParamLabel(GadgetParamCursor *cursor) {
    switch (cursor->m_index) {
    case 7:
        return s_weaponTypeLabels[cursor->m_value];
    }
    return "";
}

BkWorm::BkWorm(Task *parent, SetAdapter *owner)
    : EnemyTemplate<BkWormBase, BkWormAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
    SetMotionTable(&s_motionTable);
}

BkWorm::~BkWorm() {}

void BkWorm::ResetFromSetData(SetAdapter *owner) {
    int weaponType = m_setData.weaponType;
    LoadSetData(owner);
    SetDisplayPose(m_enemy->GetPosition(), m_enemy->GetRotation());
    m_control->ResetCtrl();
    if (weaponType != m_setData.weaponType) {
        CreateRender();
    }
}

void BkWorm::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
}

void BkWorm::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_BK_WORM, new ResourceOneFile("enemy/BkWormData.one", false));
}

void BkWorm::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BK_WORM);
}

void BkWorm::Create(SetAdapter *owner) {
    new BkWorm(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "WeaponType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetBkWormParamLabel, 0},
    {PARAM_SINT32, "AttackTimes", 1, 1, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "IntervalSec", 0, 0, 0, 3.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

/* Descriptor for the "BK_WORM" gadget type (name inferred). */
GadgetTypeInfo g_bkWormGadgetTypeInfo = {
    "BK_WORM", BkWorm::Initialize, BkWorm::Finalize, BkWorm::Create, 0, 0, 0x90, 2, 0,
    5,         s_paramInfo,
};

const char *BkWorm::s_name = "BkWorm";

void BkWormBase::QueueShadow() {}

void BkWormBase::PlayWarpEffect() {}
