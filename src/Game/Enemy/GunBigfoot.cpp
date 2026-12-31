/* GunBigfoot, the GUN_BIGFOOT enemy: the enemy part and its gadget task (class names from RTTI);
 * original filename unknown. Functions are defined in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Enemy/GunBigfoot.h"
#include "Game/Math/AdjustAngle.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Enemy/EnemyCharInfo.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Enemy/EnemyWeapon.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/LockonTarget.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Motion/MotionSequence.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Enemy/EnemyMotionId.h"
#include "Game/Enemy/EnemyNode.h"
#include "Game/Weapon/ScatteringWeapon.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;

namespace GunBigfoot {

const char *GetGunBigfootParamLabel(GadgetParamCursor *cursor);

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_waitMotions[1] = {
    {BIGFOOTA_STAND, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_waitCrouchingMotions[1] = {
    {BIGFOOTA_ALERT, -1, 1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_moveMotions[1] = {
    {BIGFOOTA_WALK, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_fallMotions[2] = {
    {BIGFOOTA_FALL, -1, -1, 10, MOTION_LOOP_IN_AIR},
    {BIGFOOTA_LANDING, -1, -1, 20, MOTION_ONCE},
};
const MotionSequenceEntry s_waitHoveringMotions[1] = {
    {BIGFOOTA_HOVER, -1, -1, 10, MOTION_LOOP},
};
const MotionSequenceEntry s_hoverEndMotions[1] = {
    {BIGFOOTA_ALERT, -1, -1, 60, MOTION_ONCE},
};
const MotionSequenceEntry s_standUpMotions[1] = {
    {BIGFOOTA_ALERT, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_gunAttackMotions[2] = {
    {BIGFOOTA_SHOT, -1, -1, 30, MOTION_ONCE},
    {BIGFOOTA_SHOT, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_hoverAttackMotions[1] = {
    {BIGFOOTA_HOVER_SHOT, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_damageMotions[1] = {
    {BIGFOOTA_DAMAGE, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_hoverDamageMotions[1] = {
    {BIGFOOTA_HOVER, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_deadMotions[1] = {
    {BIGFOOTA_DAMAGE, -1, -1, 10, MOTION_ONCE},
};
const MotionSequence s_motionSequences[12] = {
    {s_waitMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitCrouchingMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_moveMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_fallMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_waitHoveringMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_hoverEndMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_standUpMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_gunAttackMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_hoverAttackMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_damageMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_hoverDamageMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_deadMotions, 1, NEXT_SEQUENCE_DEFAULT},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 12};

/* The weapon kind of each weapon type (VULCAN, MISSILE), for the vulcan's bullets and for
 * SpawnScatteringWeapon. */
static const Weapon::Kind::Id s_weaponKinds[2] = {Weapon::Kind::Vulcan,
                                                  Weapon::Kind::RocketLauncher8};

/* Both weapon types attach the canopy to the body. */
static const EnemyModelPartDesc s_modelParts[2][2] = {
    {{GunBigfootFile::BIGFOOTA_DFF, -1}, {GunBigfootFile::BIGFOOTCANOPY_DFF, GunBigfootNode::BODY}},
    {{GunBigfootFile::BIGFOOTB_DFF, -1}, {GunBigfootFile::BIGFOOTCANOPY_DFF, GunBigfootNode::BODY}},
};

const char *GunBigfootTask::s_name = "GunBigfoot";

static const char *s_weaponTypeLabels[2] = {
    "Weapon : VULCAN",
    "Weapon : MISSILE",
};

static const char *s_appearTypeLabels[5] = {
    "AppearType : WAIT_CROUCH",   "AppearType : HOVERING",       "AppearType : DROP",
    "AppearType : ACT_ATTACKING", "AppearType : ZUTTO_HOVERING",
};

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 4, 0.0f, 0.0f, 0.0f, GetGunBigfootParamLabel, 0},
    {PARAM_SINT32, "WeaponType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetGunBigfootParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_Y", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetGunBigfootParamLabel, 0},
    {PARAM_END},
};

/* Descriptor for the "GUN_BIGFOOT" gadget type (name inferred). */
GadgetTypeInfo g_gunBigfootGadgetTypeInfo = {
    "GUN_BIGFOOT",
    GunBigfootTask::Initialize,
    GunBigfootTask::Finalize,
    GunBigfootTask::Create,
    0,
    0,
    0x66,
    2,
    0,
    5,
    s_paramInfo,
};

/* CreateRender registers this callback on the gun pivot with the enemy as its argument
 * (name inferred). While m_aiming is set, the gun turns towards m_aimPosition. The target
 * yaw is limited to 45 degrees either way and stays zero unless the enemy hovers. The target
 * pitch ranges from -40 to 0 degrees. The stored angles ease towards these targets and
 * zero on the third axis at the rate given by GetDeltaTime. */
static void AimGun(_stMtnCallbackParam *data) {
    float angleX = 0.0f;
    float angleY = angleX;
    Matrix34 node;
    MotionMatrixToMatrix34(&node, data->matrix);
    GunBigfoot *bigfoot = static_cast<GunBigfoot *>(data->argument);
    if (bigfoot && bigfoot->m_aiming) {
        Vector3 local(node.Inverse() * bigfoot->GetAimPosition());
        Vector3 direction(local.Normalized());
        Angle2 angles = ForwardToAngles(direction);
        angleX = angles.x;
        angleY = angles.y;
        if (!bigfoot->m_hovering) {
            angleY = 0.0f;
        }
    }
    float limit = DegreesToRadians(45.0f);
    if (angleY > limit) {
        angleY = limit;
    } else if (angleY < -limit) {
        angleY = -limit;
    }
    float upper = DegreesToRadians(0.0f);
    if (angleX > upper) {
        angleX = upper;
    } else {
        float lower = DegreesToRadians(-40.0f);
        if (angleX < lower) {
            angleX = lower;
        }
    }
    // CreateRender supplies the enemy, so this call assumes a valid pointer.
    float rate = bigfoot->GetDeltaTime();
    bigfoot->m_gunAngles.y = AdjustAngle(angleY, bigfoot->m_gunAngles.y, rate);
    bigfoot->m_gunAngles.x = AdjustAngle(angleX, bigfoot->m_gunAngles.x, rate);
    bigfoot->m_gunAngles.z = AdjustAngle(0.0f, bigfoot->m_gunAngles.z, rate);
    Matrix34 turn;
    turn.SetIdentity();
    RotateMatrix(&turn, &bigfoot->m_gunAngles, ROTATE_ORDER_YXZ);
    node *= turn;
    Matrix34ToMotionMatrix(data->matrix, &node);
}

GunBigfoot::GunBigfoot() : EnemyWalkerCommon(ENEMY_GUN_BIGFOOT), m_weapon(NULL) {
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_missileIndex = 0;
    m_hovering = false;
    m_hoverSoundActive = false;
    m_aiming = false;
    m_gunAngles.Clear();
    m_aimPosition.Clear();
}

GunBigfoot::~GunBigfoot() {
    if (m_weapon) {
        delete m_weapon;
        m_weapon = NULL;
    }
    m_hoverSound.Stop();
    if (m_render) {
        _stMtnPlayWork *motion = m_render->GetPlayWork();
        if (motion) {
            stMtnSetNodeCallback(motion, GunBigfootNode::GUN_PIVOT, NULL, NULL);
        }
    }
}

void GunBigfoot::ResetFromSetData(SetAdapter *owner) {
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

bool GunBigfoot::IsInAir() {
    if (m_hovering) {
        return false;
    }
    return EnemyStatusCommon::IsInAir();
}

bool GunBigfoot::WasInAir() {
    if (m_hovering) {
        return false;
    }
    return EnemyStatusCommon::WasInAir();
}

float GunBigfoot::GetGravity() const {
    if (m_hovering) {
        return 0.0f;
    }
    return EnemyParamCommon::GetGravity();
}

void GunBigfoot::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    switch (m_setData.appearType) {
    case APPEAR_DROP:
        GetPosition().y += m_setData.offsetY;
        break;
    case APPEAR_HOVERING:
    case APPEAR_ZUTTO_HOVERING:
        m_hovering = true;
        break;
    }
}

void GunBigfoot::CheckAppearance() {
    if (m_setData.appearType == APPEAR_DROP && !IsInBoundary(m_control->GetTargetPosition())) {
        m_status->SetHidden(true);
        m_status->SetAppeared(false);
    } else {
        m_status->SetHidden(false);
        m_status->SetAppeared(true);
    }
}

void GunBigfoot::OnDeath() {
    EnemyStatusCommon::OnDeath();
    Vector3 velocity(0.0f, 40.0f, 0.0f);
    int weaponType = m_setData.weaponType;
    SpawnScatteringWeapon(GetPosition() + Vector3(0.0f, 30.0f, 0.0f), GetRotation(), velocity,
                          s_weaponKinds[weaponType], -1);
}

void GunBigfoot::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, m_setData.weaponType != WEAPON_VULCAN
                                                        ? GunBigfootFile::BIGFOOTB_BON
                                                        : GunBigfootFile::BIGFOOTA_BON);
    unsigned int motionId = resources->GetMotionId(key, GunBigfootFile::GUNBIGFOOT_MTP);
    m_render = EnemyRender::Create(key, EnemyModelDesc(s_modelParts[m_setData.weaponType], 2),
                                   boneId, motionId);
    if (m_render) {
        _stMtnPlayWork *motion = m_render->GetPlayWork();
        if (motion) {
            stMtnSetNodeCallback(motion, GunBigfootNode::GUN_PIVOT, AimGun, this);
        }
    }
}

void GunBigfoot::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
}

void GunBigfoot::UpdateDisplay(float dt) {
    EnemyWalkerCommon::UpdateDisplay(dt);
    if (m_hoverSoundActive) {
        if (!m_hoverSound.m_owner) {
            m_hoverSound = PlayLoopSound(SE_EN034_BFHOVERING);
        }
    } else {
        m_hoverSound.Stop();
    }
    m_hoverSoundActive = false;
}

void GunBigfoot::OnMotionEvent(EnemyMotionEventArg &event) {
    EnemyDispCommon::OnMotionEvent(event);
    if (event.eventId == MOTION_EVENT_ATTRIBUTE) {
        // As in EggShadowAndroid, each MOTION_EVENT_ATTRIBUTE is assumed to carry a payload.
        const EnemyMotionAttribute *attribute =
            static_cast<const EnemyMotionAttribute *>(event.payload);
        if (attribute->kind == EnemyMotionAttribute::ATTACK &&
            attribute->parameter == m_setData.weaponType) {
            FireWeapon();
        }
    }
}

void GunBigfoot::FireWeapon() {
    switch (m_setData.weaponType) {
    case WEAPON_VULCAN:
        FireVulcan();
        break;
    case WEAPON_MISSILE:
        FireMissile();
        break;
    }
}

void GunBigfoot::FireVulcan() {
    Matrix34 *frame = GetNodeMatrix(GunBigfootNode::MUZZLE);
    if (frame) {
        Vector3 position;
        GetTranslation(&position, frame);
        Vector3 direction(0.0f, 0.0f, -1.0f);
        direction = frame->TransformDirection(direction);
        Weapon::Bullet::BulletParam params(boost::weak_ptr<CharInfo>(m_enemy->GetCharInfo()),
                                           Weapon::Bullet::Side::Enemy, position, direction,
                                           g_zeroVector);
        Weapon::Bullet::Create(s_weaponKinds[m_setData.weaponType], params);
        AudioManager::Instance()->Play(SE_WV12_VULCAN, &position, 0, SE_OPTION_POSITION);
    }
}

void GunBigfoot::FireMissile() {
    Matrix34 *frame = GetNodeMatrix(m_missileIndex + GunBigfootNode::FIRST_LAUNCHER);
    if (frame) {
        Vector3 position;
        GetTranslation(&position, frame);
        Vector3 direction(0.0f, 0.0f, -1.0f);
        direction = frame->TransformDirection(direction);
        boost::shared_ptr<Weapon::LockonTarget> target =
            boost::shared_ptr<Weapon::LockonTarget>(new Weapon::LockonTarget());
        if (target) {
            boost::weak_ptr<CharInfo> targetInfo =
                PlayerManager::Instance()->GetNearestPlayer(&GetPosition());
            boost::shared_ptr<CharInfo> character = targetInfo.lock();
            if (character) {
                boost::shared_ptr<Player::PlayerBase> player =
                    boost::dynamic_pointer_cast<Player::PlayerBase>(character);
                if (player && player->m_target) {
                    target->SetTarget(player->m_target->GetTarget());
                    target->CreateMark();
                    AudioManager::Instance()->Play(SE_WV29_GUNLOCKON, 0, NULL);
                }
            }
            Weapon::Bullet::BulletParam params(boost::weak_ptr<CharInfo>(m_enemy->GetCharInfo()),
                                               target, Weapon::Bullet::Side::Enemy, position,
                                               direction, g_zeroVector);
            g_gunBigfootBulletDescription.create(params);
        }
        if (++m_missileIndex >= 8) {
            m_missileIndex = 0;
        }
    }
}

void GunBigfoot::ResetMissileSlot() {
    m_missileIndex &= 4;
}

bool GunBigfoot::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::GUN_BIGFOOT_LANDING:
        CameraManager::Instance()->StartShake(0.5f, SonicteamUSA::System::Camera::CAMERA_SHAKE_WEAK,
                                              0);
        Vibration::StartWithPos(8, &GetPosition(), Vibration::PAD_ALL);
        PlaySound(SE_EN031_BFLANDING);
        return true;
    case EnemyDisplayEvent::GUN_BIGFOOT_FOOTSTEP:
        PlaySound(SE_EN032_BFFOOTSTEP);
        PlayFootstepEffect();
        return true;
    case EnemyDisplayEvent::GUN_BIGFOOT_STARTUP:
        PlaySound(SE_EN033_BFSTARTUP);
        return true;
    case EnemyDisplayEvent::GUN_BIGFOOT_HOVER:
        m_hoverSoundActive = true;
        return true;
    }
    return false;
}

float GunBigfoot::GetMaxHp() const {
    return m_setData.weaponType <= WEAPON_VULCAN ? 18.0f : 30.0f;
}

int GunBigfoot::GetWaitMotion() const {
    return m_hovering ? MOTION_WAIT_HOVERING : MOTION_WAIT;
}

int GunBigfoot::GetMoveMotion() {
    return MOTION_MOVE;
}

int GunBigfoot::GetFallMotion() {
    return MOTION_FALL;
}

int GunBigfoot::GetCautionMotion() const {
    return GetCurrentMotion() == MOTION_WAIT_HOVERING ? MOTION_HOVER_END : MOTION_WAIT;
}

int GunBigfoot::GetAttackMotion() {
    return MOTION_GUN_ATTACK;
}

int GunBigfoot::GetDamageMotion() const {
    return m_hovering ? MOTION_HOVER_DAMAGE : MOTION_DAMAGE;
}

int GunBigfoot::GetDeadMotion() const {
    return m_hovering ? MOTION_HOVER_DAMAGE : MOTION_DEAD;
}

void GunBigfoot::OnDamage(AttackCallbackParam *param) {
    EnemyStatusCommon::OnDamage(param);
}

ScoreId GunBigfoot::GetScoreId() {
    return m_setData.weaponType <= WEAPON_VULCAN ? SCORE_GUN_BIGFOOT_A : SCORE_GUN_BIGFOOT_B;
}

GunBigfootTask::GunBigfootTask(Task *parent, SetAdapter *owner)
    : EnemyTemplate<GunBigfoot, GunBigfootAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

GunBigfootTask::~GunBigfootTask() {}

/* Label callback of the AppearType, WeaponType and OffsetPos_Y entries: the labels of the two
 * types (recording the appear type), the entry's own name for OffsetPos_Y with APPEAR_DROP, and
 * "MoveWidth" for it with the two hovering types (name inferred). */
const char *GetGunBigfootParamLabel(GadgetParamCursor *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 7:
        // m_value indexes the labels unchecked: it assumes the editor keeps the value in range.
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 8:
        return s_weaponTypeLabels[cursor->m_value];
    case 9:
        if (s_appearType == GunBigfoot::APPEAR_DROP) {
            return cursor->m_params[cursor->m_index].name;
        }
        if (s_appearType == GunBigfoot::APPEAR_HOVERING ||
            s_appearType == GunBigfoot::APPEAR_ZUTTO_HOVERING) {
            return "MoveWidth";
        }
        break;
    }
    return "";
}

void GunBigfootTask::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_GUN_BIGFOOT,
                        new ResourceOneFile("enemy/GunBigfootData.one", false));
}

void GunBigfootTask::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_GUN_BIGFOOT);
}

void GunBigfootTask::Create(SetAdapter *owner) {
    new GunBigfootTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

bool GunBigfoot::ShouldTurnOnDamage() {
    return false;
}

} // namespace GunBigfoot
