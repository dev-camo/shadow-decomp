/* BkGiant, the BK_GIANT enemy: the enemy part and its gadget task (class names from RTTI);
 * original filename unknown. Functions are defined in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Enemy/BkGiant.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Enemy/EnemyCharInfo.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Enemy/EnemyWeapon.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Math/Random.h"
#include "Game/Motion/MotionSequence.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Enemy/EnemyMotion.h"
#include "Game/Enemy/EnemyMotionId.h"
#include "Game/Enemy/EnemyNode.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include <cmath>

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace BkGiant {

const char *GetBkGiantParamLabel(GadgetParamCursor *cursor);

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_waitMotions[1] = {
    {GIANTBK_SEARCH, -1, -1, 20, MOTION_LOOP},
};
const MotionSequenceEntry s_moveMotions[1] = {
    {GIANTBK_WALK, -1, -1, 10, MOTION_LOOP},
};
const MotionSequenceEntry s_fallMotions[2] = {
    {GIANTBK_FALLA, -1, -1, 30, MOTION_LOOP_IN_AIR},
    {GIANTBK_FALLB, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_guardMotions[2] = {
    {GIANTBK_GUARD, -1, -1, 10, MOTION_ONCE},
    {GIANTBK_GUARD, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_swordAttackMotions[1] = {
    {GIANTBK_ATTACKB, -1, -1, 20, MOTION_ONCE},
};
const MotionSequenceEntry s_hammerAttackMotions[1] = {
    {GIANTBK_ATTACKA, -1, -1, 20, MOTION_ONCE},
};
const MotionSequenceEntry s_barrelAttackMotions[2] = {
    {GIANTBK_SHOTPRE, -1, -1, 20, MOTION_ONCE},
    {GIANTBK_SHOT, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_rejectAttackMotions[1] = {
    {GIANTBK_ATTACKC, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_damageMotions[1] = {
    {GIANTBK_DAMAGE, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_deadMotions[1] = {
    {GIANTBK_DEAD, -1, -1, 30, MOTION_ONCE},
};
const MotionSequence s_motionSequences[10] = {
    {s_waitMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_moveMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_fallMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_guardMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_swordAttackMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_hammerAttackMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_barrelAttackMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_rejectAttackMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_damageMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_deadMotions, 1, NEXT_SEQUENCE_DEFAULT},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 10};

/* The weapon kind of each weapon type (BLACK_SWORD, DARK_HAMMER, BIG_BARREL), passed to
 * EnemyWeapon's constructor. */
static const Weapon::Kind::Id s_weaponKinds[3] = {
    Weapon::Kind::BlackSword, Weapon::Kind::DarkHammer, Weapon::Kind::BigBarrel};

/* The display model's single part. */
static const EnemyModelPartDesc s_modelParts[1] = {
    {BkGiantFile::GIANTBK_DFF, -1},
};

const char *BkGiantTask::s_name = "BkGiant";

static const char *s_weaponTypeLabels[3] = {
    "Weapon : BLACK_SWORD",
    "Weapon : DARK_HAMMER",
    "Weapon : BIG_BARREL",
};

static const char *s_appearTypeLabels[2] = {
    "AppearType : WAIT",
    "AppearType : DROP",
};

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetBkGiantParamLabel, 0},
    {PARAM_SINT32, "WeaponType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetBkGiantParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_Y", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetBkGiantParamLabel, 0},
    // The original spells this entry's name "Gurad"; its label callback shows it for 1.
    {PARAM_SINT32, "Gurad : ON", 1, 0, 1, 0.0f, 0.0f, 0.0f, GetBkGiantParamLabel, 0},
    {PARAM_END},
};

/* Descriptor for the "BK_GIANT" gadget type (name inferred). */
GadgetTypeInfo g_bkGiantGadgetTypeInfo = {
    "BK_GIANT",
    BkGiantTask::Initialize,
    BkGiantTask::Finalize,
    BkGiantTask::Create,
    0,
    0,
    0x8C,
    2,
    0,
    5,
    s_paramInfo,
};

BkGiant::BkGiant()
    : EnemyWalkerCommon(ENEMY_BK_GIANT), m_weapon(NULL), m_voiceTimer(RandomRange(8.0f, 12.0f)) {
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_hitCount = 0;
    m_hitTimer = 0.0f;
}

BkGiant::~BkGiant() {
    if (m_weapon) {
        delete m_weapon;
        m_weapon = NULL;
    }
}

void BkGiant::ResetFromSetData(SetAdapter *owner) {
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

void BkGiant::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    if (m_setData.appearType == APPEAR_DROP) {
        GetPosition().y += m_setData.offsetY;
    }
}

void BkGiant::CheckAppearance() {
    if (m_setData.appearType == APPEAR_DROP && !IsInBoundary(m_control->GetTargetPosition())) {
        m_status->SetHidden(true);
        m_status->SetAppeared(false);
        if (m_weapon) {
            m_weapon->Hide();
        }
    } else {
        if (m_weapon) {
            m_weapon->Show();
        }
        m_status->SetHidden(false);
        m_status->SetAppeared(true);
    }
}

void BkGiant::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, BkGiantFile::GIANTBK_BON);
    unsigned int motionId = resources->GetMotionId(key, BkGiantFile::BKGIANT_MTP);
    m_render = EnemyRender::Create(key, EnemyModelDesc(s_modelParts, 1), boneId, motionId);
}

void BkGiant::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
    if (!m_weapon) {
        m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(GetCharInfo()),
                                   s_weaponKinds[GetWeaponType()]);
    }
}

void BkGiant::OnDeath() {
    EnemyStatusCommon::OnDeath();
    PlayVoice(SE_EN053_BIGVOICE4);
    if (m_weapon) {
        float yaw = GetRotation().y;
        if (m_enemy->m_status->GetDamageDirection() == DAMAGE_BACK) {
            yaw = -yaw;
        }
        Vector3 velocity = RotateY(Vector3(0.0f, 20.0f, 10.0f), yaw);
        m_weapon->Drop(velocity);
        delete m_weapon;
        m_weapon = NULL;
    }
}

void BkGiant::UpdateDisplay(float dt) {
    EnemyWalkerCommon::UpdateDisplay(dt);
    float sinceHit = m_hitTimer + dt;
    m_hitTimer = sinceHit;
    if (sinceHit > 10.0f) {
        m_hitCount = 0;
    }
    if (IsDamaged() && !WasDamaged()) {
        PlayVoice(SE_EN052_BIGVOICE3);
    }
    float timer = m_voiceTimer - dt;
    m_voiceTimer = timer;
    if (timer < 0.0f) {
        m_voiceTimer = RandomRange(8.0f, 12.0f);
        if (IsInBoundary(m_control->GetTargetPosition())) {
            PlaySound(SE_EN051_BIGVOICE2);
        } else {
            PlaySound(SE_EN050_BIGVOICE1);
        }
    }
    if (m_weapon) {
        Matrix34 *matrix = m_display->GetMotion()->GetNodeMatrix(BkGiantNode::LEFT_HAND);
        m_weapon->SetMountPose(matrix);
        m_weapon->SetAlpha(GetAlpha());
        m_weapon->Update(dt);
    }
}

void BkGiant::OnMotionEvent(EnemyMotionEventArg &event) {
    EnemyDispCommon::OnMotionEvent(event);
    EnemyWeapon *weapon = m_weapon;
    if (weapon && event.eventId == MOTION_EVENT_ATTRIBUTE &&
        static_cast<const EnemyMotionAttribute *>(event.payload)->kind ==
            EnemyMotionAttribute::ATTACK) {
        weapon->m_aimAtPlayer = false;
        weapon->Shoot();
    }
}

bool BkGiant::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::BK_GIANT_LANDING:
        CameraManager::Instance()->StartShake(0.5f, SonicteamUSA::System::Camera::CAMERA_SHAKE_WEAK,
                                              0);
        Vibration::StartWithPos(8, &GetPosition(), Vibration::PAD_ALL);
        PlaySound(SE_EN044_BIGLANDING);
        break;
    case EnemyDisplayEvent::BK_GIANT_FOOTSTEP:
        PlaySound(SE_EN045_BIGFOOTSTEP);
        PlayFootstepEffect();
        break;
    case EnemyDisplayEvent::BK_GIANT_BRANDISH:
        PlaySound(SE_EN048_BIGBLANDISH);
        break;
    case EnemyDisplayEvent::BK_GIANT_DROP:
        PlaySound(SE_EN049_BIGDROP);
        break;
    }
    return true;
}

float BkGiant::GetMaxHp() const {
    return GetWeaponType() >= WEAPON_DARK_HAMMER ? 32.0f : 24.0f;
}

int BkGiant::GetWaitMotion() const {
    return GetCautionMotion();
}

int BkGiant::GetMoveMotion() {
    return MOTION_MOVE;
}

int BkGiant::GetFallMotion() {
    return MOTION_FALL;
}

int BkGiant::GetCautionMotion() const {
    return MOTION_WAIT;
}

int BkGiant::GetAttackMotion() {
    switch (GetWeaponType()) {
    case WEAPON_BLACK_SWORD:
        return MOTION_SWORD_ATTACK;
    case WEAPON_DARK_HAMMER:
        return MOTION_HAMMER_ATTACK;
    case WEAPON_BIG_BARREL:
        return MOTION_BARREL_ATTACK;
    }
    return GetWaitMotion();
}

int BkGiant::GetDamageMotion() const {
    return MOTION_DAMAGE;
}

int BkGiant::GetDeadMotion() const {
    return MOTION_DEAD;
}

int BkGiant::GetGuardMotion() {
    return MOTION_GUARD;
}

/* With the guard set, a bullet that comes from within 135 degrees of the front turns the enemy
 * towards the attacker and is blocked. Otherwise a homing attack restarts the hit counter's timer
 * and counts. */
void BkGiant::OnDamage(AttackCallbackParam *param) {
    boost::shared_ptr<CharaColliAttack> attack(param->m_attacker);
    if (attack) {
        if (m_setData.guard != 0 && (attack->m_kindFlags & ATTACK_KIND_BULLET) &&
            std::fabs(m_enemy->GetYawDifference(param->m_direction)) < 0.75f * g_pi) {
            GetRotation().y = GetDirectionYaw(param->m_direction);
            GetStatusFlags()->Set(BIT_GUARD_REQUESTED);
            PlaySound(SE_EN047_BIGGUARD);
            param->m_result = ATTACK_RESULT_BLOCKED;
            return;
        }
        if (attack->m_kindFlags & ATTACK_KIND_HOMING_ATTACK) {
            m_hitTimer = 0.0f;
            m_hitCount++;
        }
    }
    EnemyStatusCommon::OnDamage(param);
}

ScoreId BkGiant::GetScoreId() {
    return GetWeaponType() >= WEAPON_DARK_HAMMER ? SCORE_BK_GIANT_HAMMER : SCORE_BK_GIANT;
}

void BkGiant::PlayDeathEffect() {
    Matrix34 *matrix = GetNodeMatrix(m_enemy->m_parameter->GetCenterNodeId());
    if (matrix) {
        PlaySound(SE_EN010_HUGEBKEXPL);
        LaunchEnemyEffectAtMatrix(matrix, COMMON_EFFECT_BKGIANT_DEAD);
    }
}

void BkGiant::PlayAppearEffect() {
    EnemyDispCommon::PlayAppearEffect();
    PlaySound(SE_EN046_BIGWARP);
}

BkGiantTask::BkGiantTask(Task *parent, SetAdapter *owner)
    : EnemyTemplate<BkGiant, BkGiantAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

BkGiantTask::~BkGiantTask() {}

/* Label callback of the AppearType, WeaponType, OffsetPos_Y and guard entries: the labels of the
 * two types (recording the appear type), the entry's own name for OffsetPos_Y with APPEAR_DROP,
 * and "Guard : OFF" or the entry's own name for the guard (name inferred). */
const char *GetBkGiantParamLabel(GadgetParamCursor *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 7:
        // m_value indexes the labels unchecked: it assumes the editor keeps the value in range.
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 8:
        return s_weaponTypeLabels[cursor->m_value];
    case 9:
        if (s_appearType == BkGiant::APPEAR_DROP) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 10:
        if (cursor->m_value == 0) {
            return "Guard : OFF";
        }
        return cursor->m_params[cursor->m_index].name;
    }
    return "";
}

void BkGiantTask::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_BK_GIANT, new ResourceOneFile("enemy/BkGiantData.one", false));
}

void BkGiantTask::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BK_GIANT);
}

void BkGiantTask::Create(SetAdapter *owner) {
    new BkGiantTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

bool BkGiant::ShouldTurnOnDamage() {
    return false;
}

} // namespace BkGiant
