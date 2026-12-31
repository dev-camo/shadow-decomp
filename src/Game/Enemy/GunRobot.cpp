/* GunRobot, the GUN_ROBOT enemy, and its task GunRobotTask (class names from RTTI); original
 * filename unknown. */
#include "Game/Enemy/GunRobot.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Motion/MotionSequence.h"
#include "Game/Enemy/EnemyMotion.h"
#include "Game/Enemy/EnemyMotionId.h"
#include "Game/Enemy/EnemyNode.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Peripheral/VibrationRequest.h"
#include <cstring>
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Math/Random.h"
#include "Game/Common/TaskManager.h"

using SonicteamUSA::System::Camera::CameraManager;

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_moveMotions[1] = {
    {GUNROBOA_DASH, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_fallMotions[2] = {
    {GUNROBOA_FALL, -1, -1, 30, MOTION_LOOP_IN_AIR},
    {GUNROBOA_LANDING, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_waitGunMotions[1] = {
    {GUNROBOA_ALERTGUN3, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_waitLauncherMotions[1] = {
    {GUNROBOA_ALERTLOCKON, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_gunAttackMotions[5] = {
    {GUNROBOA_SHOTGUN3PRE, -1, -1, 10, MOTION_ONCE}, {GUNROBOA_SHOTGUN3, -1, -1, 0, MOTION_ONCE},
    {GUNROBOA_SHOTGUN3, -1, -1, 0, MOTION_ONCE},     {GUNROBOA_SHOTGUN3, -1, -1, 0, MOTION_ONCE},
    {GUNROBOA_SHOTGUN3, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_launcherAttackMotions[2] = {
    {GUNROBOA_SHOTLOCKONPRE, -1, -1, 10, MOTION_ONCE},
    {GUNROBOA_SHOTLOCKON, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_unusedHideMotions[1] = {
    {GUNROBOA_HYDE, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_damageMotions[3] = {
    {GUNROBOA_DAMAGE, -1, 14, 0, MOTION_ONCE},
    {GUNROBOA_DAMAGE, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {GUNROBOA_DAMAGE, 15, -1, 0, MOTION_ONCE},
};
const MotionSequence s_motionSequences[8] = {
    {s_moveMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_fallMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_waitGunMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitLauncherMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_gunAttackMotions, 5, NEXT_SEQUENCE_DEFAULT},
    {s_launcherAttackMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_unusedHideMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_damageMotions, 3, NEXT_SEQUENCE_NONE},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 8};

/* EnemyWeapon kind by WeaponType. */
static const Weapon::Kind::Id s_weaponKinds[6] = {
    Weapon::Kind::AutoRifle,       Weapon::Kind::AntiAircraftRifle, Weapon::Kind::Bazooka,
    Weapon::Kind::RocketLauncher4, Weapon::Kind::RocketLauncher8,   Weapon::Kind::LaserRifle};

/* Display parts by BodyType. */
const EnemyModelPartDesc s_robotAParts[3] = {
    {GunRobotFile::GUNROBOA_DFF, -1},
    {GunRobotFile::GUNROBOAEYE_DFF, GunRobotNode::HEAD},
    {GunRobotFile::GUNROBOALIGHT_DFF, GunRobotNode::CHEST}};
const EnemyModelPartDesc s_robotBParts[3] = {
    {GunRobotFile::GUNROBOB_DFF, -1},
    {GunRobotFile::GUNROBOBEYE_DFF, GunRobotNode::HEAD},
    {GunRobotFile::GUNROBOBLIGHT_DFF, GunRobotNode::CHEST}};

const char *GunRobotTask::s_name = "GunRobot";

/* CreateRender registers this callback (name inferred) for the left upper arm,
 * node 25 (armLu) in GUNROBOA.BON and GUNROBOB.BON. While IsAttackingTarget holds,
 * the robot aims at GetAimPosition(-1.0f). Otherwise both angles ease back to zero.
 * As in AimNinjaArm, the pitch and yaw targets are limited to 30 and 10 degrees.
 * The robot tests for pitch above 20 degrees (USA (GUPE8P) 0x801964F4),
 * so even a pitch between 20 and 30 degrees becomes 30. */
void AimRobotArm(_stMtnCallbackParam *data) {
    GunRobot *robot = static_cast<GunRobot *>(data->argument);
    Matrix34 node;
    MotionMatrixToMatrix34(&node, data->matrix);
    Vector3 position(GetTranslation(&node));
    Angle2 angles;
    Matrix34 body = GetRotationMatrix(&robot->GetRotation(), ROTATE_ORDER_XYZ);
    if (robot->IsAttackingTarget()) {
        Vector3 target(robot->m_control->GetAimPosition(-1.0f));
        SetTranslation(&body, position);
        Vector3 local(body.Inverse() * target);
        Vector3 direction(local.Normalized());
        angles = ForwardToAngles(direction);
        float toRadians = g_pi / 180.0f;
        if (angles.x > 20.0f * toRadians) {
            angles.x = 30.0f * toRadians;
        } else if (angles.x < -(30.0f * toRadians)) {
            angles.x = -(30.0f * toRadians);
        }
        if (angles.y > 10.0f * toRadians) {
            angles.y = 10.0f * toRadians;
        } else if (angles.y < -(10.0f * toRadians)) {
            angles.y = -(10.0f * toRadians);
        }
    }
    robot->m_armAngles.x = LerpAngle(robot->m_armAngles.x, angles.x, 0.2f * robot->GetTimeScale());
    robot->m_armAngles.y = LerpAngle(robot->m_armAngles.y, angles.y, 0.2f * robot->GetTimeScale());
    Matrix34 turn;
    turn.SetIdentity();
    turn.RotateY(robot->m_armAngles.y + robot->GetRotation().y);
    turn.RotateX(robot->m_armAngles.x);
    turn *= body.Inverse();
    node = turn * node;
    SetTranslation(&node, position);
    Matrix34ToMotionMatrix(data->matrix, &node);
}

GunRobot::GunRobot() : EnemyWalker(ENEMY_GUN_ROBOT), m_weapon(0) {
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_appearDelay = 0.0f;
    m_appearEffectPlayed = false;
    m_dashEffectRequested = false;
    m_armAngles.Clear();
}

GunRobot::~GunRobot() {
    if (m_weapon) {
        delete m_weapon;
        m_weapon = 0;
    }
    if (!m_dashEffect.expired()) {
        m_dashEffect.lock()->RequestStop();
    }
}

ScoreId GunRobot::GetScoreId() {
    if (m_setData.bodyType == BODY_TYPE_A) {
        return SCORE_GUN_ROBOT_A;
    }
    if (m_setData.bodyType == BODY_TYPE_B) {
        return SCORE_GUN_ROBOT_B;
    }
    return SCORE_UNKNOWN;
}

/* Reads the placement; AppearType other than 0 moves the enemy by OffsetPos. */
void GunRobot::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    if (m_setData.appearType != APPEAR_WAIT_ACT) {
        GetPosition().x += m_setData.offsetX;
        GetPosition().y += m_setData.offsetY;
        GetPosition().z += m_setData.offsetZ;
    }
    if (m_setData.appearType == APPEAR_WARP) {
        m_appearDelay = 1.0f;
    }
}

/* Rereads the placement, then rebuilds the display parts when the BodyType changed and the weapon
 * when the WeaponType changed. */
void GunRobot::ResetFromSetData(SetAdapter *owner) {
    int previousBodyType = m_setData.bodyType;
    int previousWeaponType = m_setData.weaponType;
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
    if (previousBodyType != m_setData.bodyType) {
        CreateRender();
    }
    if (previousWeaponType != m_setData.weaponType) {
        if (m_weapon) {
            delete m_weapon;
            m_weapon = 0;
        }
        m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(GetCharInfo()),
                                   s_weaponKinds[m_setData.weaponType]);
    }
}

/* The point of patrol index: the start position, the start moved by Pos1 or Pos2, or (3) a
 * random point within Pos1's ActionTime of the start. */
Vector3 GunRobot::GetWaitActPosition(WaitActPointIndex index) const {
    Vector3 position(GetHomePosition());
    switch (index) {
    case WAIT_ACT_POS0:
        break;
    case WAIT_ACT_POS1:
        position.x += m_setData.pos1.x;
        position.z += m_setData.pos1.z;
        break;
    case WAIT_ACT_POS2:
        position.x += m_setData.pos2.x;
        position.z += m_setData.pos2.z;
        break;
    case WAIT_ACT_RANDOM_POS: {
        float radius = RandomRange(-m_setData.pos1.actionTime, m_setData.pos1.actionTime);
        position += RotateY(Vector3(radius, 0.0f, 0.0f), RandomRange(0.0f, g_pi));
        break;
    }
    }
    return position;
}

/* On destruction, throw the weapon up and forward. A hit from behind reverses the yaw. */
void GunRobot::OnDeath() {
    EnemyStatusCommon::OnDeath();
    if (m_weapon) {
        float angle = GetRotation().y;
        if (m_enemy->m_status->GetDamageDirection() == DAMAGE_BACK) {
            angle = -angle;
        }
        Vector3 velocity = RotateY(Vector3(0.0f, 20.0f, 10.0f), angle);
        m_weapon->Drop(velocity);
        delete m_weapon;
        m_weapon = 0;
    }
}

/* Builds the display for the BodyType and registers the aiming callback on the left upper arm. */
void GunRobot::CreateRender() {
    static EnemyModelDesc s_parts[2] = {
        EnemyModelDesc(s_robotAParts, 3),
        EnemyModelDesc(s_robotBParts, 3),
    };
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, GunRobotFile::GUNROBOB_BON);
    u32 motionId = resources->GetMotionId(key, GunRobotFile::GUNROBOT_MTP);
    m_render = EnemyRender::Create(key, s_parts[m_setData.bodyType], boneId, motionId);
    _stMtnPlayWork *motion = m_render->GetPlayWork();
    if (motion) {
        stMtnSetNodeCallback(motion, GunRobotNode::LEFT_UPPER_ARM, AimRobotArm, this);
    }
}

/* Recreates the weapon for the WeaponType (s_weaponKinds has an entry for each of its values,
 * 0..5 from the parameter table). */
void GunRobot::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
    if (m_weapon) {
        delete m_weapon;
        m_weapon = 0;
    }
    m_weapon =
        new EnemyWeapon(boost::weak_ptr<CharInfo>(GetCharInfo()), s_weaponKinds[GetWeaponType()]);
}

/* A dash request lasts one update. Keep the effect running while the motion
 * renews the request and play the sound when launching a new effect. */
void GunRobot::UpdateDisplay(float dt) {
    EnemyWalkerCommon::UpdateDisplay(dt);
    if (m_weapon) {
        Matrix34 *matrix = m_enemy->m_display->GetMotion()->GetNodeMatrix(GunRobotNode::WEAPON);
        m_weapon->SetMountPose(matrix);
        m_weapon->SetAlpha(GetAlpha());
        m_weapon->Update(dt);
    }
    if (!m_dashEffectRequested) {
        if (!m_dashEffect.expired()) {
            m_dashEffect.lock()->RequestStop();
        }
    } else if (m_dashEffect.expired()) {
        m_dashEffect = LaunchEnemyEffectFollowingTransform(&GetPosition(), &g_zeroVector,
                                                           COMMON_EFFECT_ROBO_SMOKE);
        PlaySound(SE_EN030_GRBODASH);
    }
    m_dashEffectRequested = false;
}

void GunRobot::PlayDeathEffect() {
    EnemyDispCommon::PlayDeathEffect();
}

void GunRobot::OnMotionEvent(EnemyMotionEventArg &event) {
    EnemyDispCommon::OnMotionEvent(event);
    EnemyWeapon *weapon = m_weapon;
    if (weapon && event.eventId == MOTION_EVENT_ATTRIBUTE &&
        static_cast<const EnemyMotionAttribute *>(event.payload)->kind ==
            EnemyMotionAttribute::ATTACK) {
        weapon->m_aimAtPlayer = false;
        weapon->Shoot();
    }
}

/* The dash window requests the effect only while the robot is on the ground. */
bool GunRobot::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::GUN_ROBOT_LANDING:
        CameraManager::Instance()->StartShake(0.5f, SonicteamUSA::System::Camera::CAMERA_SHAKE_WEAK,
                                              0);
        Vibration::StartWithPos(8, &GetPosition(), Vibration::PAD_ALL);
        PlaySound(SE_EN028_GRLANDING);
        return true;
    case EnemyDisplayEvent::GUN_ROBOT_FOOTSTEP:
        PlaySound(SE_EN029_GRFOOTSTEP);
        return true;
    case EnemyDisplayEvent::GUN_ROBOT_DASH:
        if (m_enemy->m_movement->IsOnGround()) {
            m_dashEffectRequested = true;
        }
        return true;
    }
    return false;
}

float GunRobot::GetMaxHp() const {
    if (m_setData.bodyType == BODY_TYPE_A) {
        return 8.0f;
    }
    return 16.0f;
}

int GunRobot::GetWaitMotion() const {
    switch (m_setData.weaponType) {
    case WEAPON_AUTORIFLE:
    case WEAPON_AIRCRAFTRIFLE:
    case WEAPON_LASERRIFLE:
        return MOTION_WAIT_GUN;
    case WEAPON_BAZOOKA:
    case WEAPON_ROCKET4:
    case WEAPON_ROCKET8:
        return MOTION_WAIT_LAUNCHER;
    }
    return MOTION_WAIT_GUN;
}

int GunRobot::GetMoveMotion() {
    return MOTION_MOVE;
}

int GunRobot::GetFallMotion() {
    return MOTION_FALL;
}

int GunRobot::GetCautionMotion() const {
    switch (GetWeaponType()) {
    case WEAPON_AUTORIFLE:
    case WEAPON_AIRCRAFTRIFLE:
    case WEAPON_LASERRIFLE:
        return MOTION_WAIT_GUN;
    case WEAPON_BAZOOKA:
    case WEAPON_ROCKET4:
    case WEAPON_ROCKET8:
        return MOTION_WAIT_LAUNCHER;
    }
    return MOTION_WAIT_GUN;
}

int GunRobot::GetAttackMotion() {
    switch (GetWeaponType()) {
    case WEAPON_AUTORIFLE:
    case WEAPON_AIRCRAFTRIFLE:
    case WEAPON_LASERRIFLE:
        return MOTION_GUN_ATTACK;
    case WEAPON_BAZOOKA:
    case WEAPON_ROCKET4:
    case WEAPON_ROCKET8:
        return MOTION_LAUNCHER_ATTACK;
    }
    return MOTION_WAIT_GUN;
}

int GunRobot::GetDamageMotion() const {
    return MOTION_DAMAGE;
}

int GunRobot::GetDeadMotion() const {
    return MOTION_DAMAGE;
}

int GunRobot::GetDashMotion() const {
    return MOTION_MOVE;
}

/* Show the weapon immediately for APPEAR_WAIT_ACT. For other types, hide it outside
 * the boundary and count down m_appearDelay while inside. The first countdown step
 * calls PlayAppearEffect if the timer is still nonnegative. Show the weapon once the
 * timer drops below zero and set the status flags to match. */
void GunRobot::CheckAppearance() {
    // The PS2 release (SLUS-21261, 0x4800DC) also tests WARP separately.
    if (m_setData.appearType != APPEAR_WAIT_ACT || m_setData.appearType == APPEAR_WARP) {
        if (!m_enemy->IsInBoundary(m_control->GetTargetPosition())) {
            if (m_weapon) {
                m_weapon->Hide();
            }
            m_enemy->m_status->SetAppeared(false);
            m_enemy->m_status->SetHidden(true);
            return;
        }
        if ((m_appearDelay -= GetDeltaTime()) >= 0.0f) {
            if (!m_appearEffectPlayed) {
                m_appearEffectPlayed = true;
                PlayAppearEffect();
            }
            if (m_weapon) {
                m_weapon->Hide();
            }
            m_enemy->m_status->SetAppeared(false);
            m_enemy->m_status->SetHidden(true);
            return;
        }
    }
    if (m_weapon) {
        m_weapon->Show();
    }
    m_status->SetHidden(false);
    m_status->SetAppeared(true);
}

GunRobot::AppearType GunRobot::GetAppearType() {
    return static_cast<AppearType>(m_setData.appearType);
}

float GunRobot::GetWaitActMoveSpeedRatio(WaitActPointIndex index) {
    return WaitActParam<GunRobotSetData>::GetMoveSpeedRatio(m_setData, index);
}

int GunRobot::GetWaitActType(WaitActPointIndex index) {
    return WaitActParam<GunRobotSetData>::GetActionType(m_setData, index);
}

float GunRobot::GetWaitActTime(WaitActPointIndex index) {
    return WaitActParam<GunRobotSetData>::GetActionTime(m_setData, index);
}

float GunRobot::GetRandomMoveRange() const {
    return m_setData.pos1.actionTime;
}

int GunRobot::GetWaitActMotion(WaitActPointIndex index) {
    switch (GetWaitActType(index)) {
    case 0:
        return GetWaitMotion();
    case 1:
        return GetAttackMotion();
    case 2:
        return GetWaitMotion();
    }
    return GetWaitMotion();
}

WaitActMoveType GunRobot::GetWaitActMoveType() {
    return static_cast<WaitActMoveType>(m_setData.waitActMoveType);
}

bool GunRobot::IsAttackingTarget() {
    if (GetCurrentMotion() == GetAttackMotion() && IsInBoundary(m_control->GetTargetPosition())) {
        return true;
    }
    return false;
}

GunRobotTask::GunRobotTask(Task *parent, SetAdapter *owner)
    : EnemyTemplate<GunRobot, GunRobotAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

GunRobotTask::~GunRobotTask() {}

void GunRobotTask::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_GUN_ROBOT, new ResourceOneFile("enemy/GunRobotData.one", false));
}

void GunRobotTask::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_GUN_ROBOT);
}

void GunRobotTask::Create(SetAdapter *owner) {
    new GunRobotTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

static const char *s_actionTypeLabels[3] = {
    "ActionType : NONE",
    "ActionType : ATTACK",
    "ActionType : HIDE",
};

static const char *s_bodyTypeLabels[2] = {
    "BodyType : TYPE_A",
    "BodyType : TYPE_B",
};

static const char *s_appearTypeLabels[4] = {
    "AppearType : WAIT_ACT",
    "AppearType : OFFSET",
    "AppearType : WARP",
    "AppearType : XXX",
};

static const char *s_weaponLabels[6] = {
    "Weapon : AUTORIFLE", "Weapon : AIRCRAFTRIFLE", "Weapon : BAZOOKA",
    "Weapon : ROCKET4",   "Weapon : ROCKET8",       "Weapon : LASERRIFLE",
};

/* The label that GetGunRobotParamLabel returns for the entries it does not name itself. */
static char s_label[0x80];

/* Label callback of the AppearType to Pos2_MoveSpeedRatio entries (name inferred): labels for the
 * AppearType (recording it), WeaponType and BodyType values, the entry names of the OffsetPos
 * entries unless the appear type is WAIT_ACT, and otherwise the wait action label for the entry. */
const char *GetGunRobotParamLabel(GadgetParamCursor *cursor) {
    static int s_appearType = GunRobot::APPEAR_WAIT_ACT;
    strcpy(s_label, WaitActParam<GunRobotSetData>::GetLabel(cursor, s_actionTypeLabels));
    switch (cursor->m_index) {
    case 7:
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 8:
        return s_weaponLabels[cursor->m_value];
    case 9:
        return s_bodyTypeLabels[cursor->m_value];
    case 10:
    case 11:
    case 12:
        if (s_appearType != GunRobot::APPEAR_WAIT_ACT) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    }
    return s_label;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINT32, "WeaponType", 0, 0, 5, 0.0f, 0.0f, 0.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINT32, "BodyType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINT32, "WaitActMoveType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "Pos0_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINT32, "Pos0_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "Pos0_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "Pos1_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "Pos1_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "Pos1_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINT32, "Pos1_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "Pos1_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "Pos2_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "Pos2_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "Pos2_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINT32, "Pos2_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetGunRobotParamLabel, 0},
    {PARAM_SINGLE, "Pos2_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetGunRobotParamLabel, 0},
    {PARAM_END},
};

/* Descriptor for the "GUN_ROBOT" gadget type (name inferred). */
GadgetTypeInfo g_gunRobotGadgetTypeInfo = {
    "GUN_ROBOT",
    GunRobotTask::Initialize,
    GunRobotTask::Finalize,
    GunRobotTask::Create,
    0,
    0,
    0x68,
    2,
    0,
    5,
    s_paramInfo,
};

bool GunRobot::ShouldTurnOnDamage() {
    return false;
}
