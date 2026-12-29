/* GunRobot, the GUN_ROBOT enemy, and its task GunRobotTask (class names from RTTI); original
 * filename unknown. TNumEdit.h comes first: the unit's .rodata starts with its type names (USA
 * (GUPE8P) 0x804CA010), followed by the zero templates of ToRwV3d.h, the type names of
 * CharaColliBaseCharInfo.h, which includes it through RangeBase.h, and the zero template of
 * EffectLauncher.h (0x804CA0D0), which GunRobot.h includes. Matching workaround: as in EggPawn.cpp,
 * nothing else here uses the first two headers; their stand-in inline functions emit that data.
 * Revisit with EggPawn's. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GunRobot.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/ResourceManager.h"
#include "Game/SoundId.h"
#include "Game/UnkEnemyParaData_8017B8E4.h"
#include "Game/EnemyMotion.h"
#include "Game/EnemyModel.h"
#include "Game/EnemyRender.h"
#include "Game/EnemyEffect.h"
#include "Game/SharedConstants.h"
#include "Game/CameraManager.h"
#include "Game/fn_80169BB0.h"
#include <cstring>
#include "Game/MotionControl.h"
#include "Game/MotionUtility.h"
#include "Game/Random.h"
#include "Game/TaskManager.h"

using SonicteamUSA::System::Camera::CameraManager;

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). */
const UnkEnemyParaEntry_800C9178 lbl_805F54A0[1] = {
    {4, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA0DC[2] = {
    {5, -1, -1, 30, 2},
    {6, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F54A8[1] = {
    {1, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F54B0[1] = {
    {2, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA0EC[5] = {
    {9, -1, -1, 10, 0}, {7, -1, -1, 0, 0}, {7, -1, -1, 0, 0}, {7, -1, -1, 0, 0}, {7, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA114[2] = {
    {10, -1, -1, 10, 0},
    {8, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F54B8[1] = {
    {11, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA124[3] = {
    {3, -1, 14, 0, 0},
    {3, 14, 15, 0, 2},
    {3, 15, -1, 0, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804CA13C[8] = {
    {lbl_805F54A0, 1, -3}, {lbl_804CA0DC, 2, -3}, {lbl_805F54A8, 1, -3}, {lbl_805F54B0, 1, -3},
    {lbl_804CA0EC, 5, -3}, {lbl_804CA114, 2, -3}, {lbl_805F54B8, 1, -3}, {lbl_804CA124, 3, -1},
};
const UnkEnemyParaData_8017B8E4 lbl_805F54C0 = {lbl_804CA13C, 8};

/* EnemyWeapon kind by WeaponType. */
static const Weapon::Kind::Id s_weaponKinds[6] = {
    Weapon::Kind::AutoRifle,       Weapon::Kind::AntiAircraftRifle, Weapon::Kind::Bazooka,
    Weapon::Kind::RocketLauncher4, Weapon::Kind::RocketLauncher8,   Weapon::Kind::LaserRifle};

/* Display parts by BodyType. */
const EnemyModelPartDesc s_robotAParts[3] = {{3, -1}, {4, 30}, {5, 10}};
const EnemyModelPartDesc s_robotBParts[3] = {{6, -1}, {7, 30}, {8, 10}};

const char *GunRobotTask::s_name = "GunRobot";

/* CreateRender registers this callback for node 25 with the robot as its argument.
 * While fn_8019531C holds, it turns the node towards GetAimPosition(-1.0f).
 * ForwardToAngles gives the direction's pitch in x and yaw in y. The pitch is applied about x
 * (Matrix34::RotateX) and limited to 30 degrees, but the original tests its upper limit with 20
 * (USA (GUPE8P) 0x801964F4), so a pitch between 20 and 30 becomes 30. The yaw is limited to 10
 * degrees and applied about y with the body's yaw (Matrix34::RotateY). Both stored angles ease with
 * 0.2 of the frame time. BkNinja's node callback is the same except for that test. */
void fn_801963D0(_stMtnCallbackParam *data) {
    GunRobot *robot = static_cast<GunRobot *>(data->argument);
    Matrix34 node;
    MotionMatrixToMatrix34(&node, data->matrix);
    Vector3 position(GetTranslation(&node));
    Angle2 angles;
    Matrix34 body;
    body = fn_8018F870(&robot->GetRotation(), ROTATE_ORDER_XYZ);
    if (robot->fn_8019531C()) {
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
    robot->field_0x2E8.x = LerpAngle(robot->field_0x2E8.x, angles.x, 0.2f * robot->GetTimeScale());
    robot->field_0x2E8.y = LerpAngle(robot->field_0x2E8.y, angles.y, 0.2f * robot->GetTimeScale());
    Matrix34 turn;
    turn.SetIdentity();
    turn.RotateY(robot->field_0x2E8.y + robot->GetRotation().y);
    turn.RotateX(robot->field_0x2E8.x);
    turn *= body.Inverse();
    node = turn * node;
    SetTranslation(&node, position);
    Matrix34ToMotionMatrix(data->matrix, &node);
}

GunRobot::GunRobot() : EnemyWalker(ENEMY_GUN_ROBOT), m_weapon(0) {
    SetEnemy(this);
    fn_8019B4BC(&lbl_805F54C0);
    m_appearDelay = 0.0f;
    m_appearEffectPlayed = false;
    m_dashEffectRequested = false;
    field_0x2E8.Clear();
}

GunRobot::~GunRobot() {
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
    if (!m_dashEffect.expired()) {
        m_dashEffect.lock()->RequestStop();
    }
}

ScoreId GunRobot::GetScoreId() {
    if (m_setData.bodyType == 0) {
        return SCORE_GUN_ROBOT_A;
    }
    if (m_setData.bodyType == 1) {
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
        if (m_weapon != 0) {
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
void GunRobot::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    if (m_weapon != 0) {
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

/* Builds the display for the BodyType and registers the aiming callback for motion node 25. */
void GunRobot::CreateRender() {
    static EnemyModelDesc s_parts[2] = {
        EnemyModelDesc(s_robotAParts, 3),
        EnemyModelDesc(s_robotBParts, 3),
    };
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, 10);
    u32 motionId = resources->GetMotionId(key, 12);
    m_render = EnemyRender::Create(key, s_parts[m_setData.bodyType], boneId, motionId);
    _stMtnPlayWork *motion = m_render->GetPlayWork();
    if (motion != 0) {
        stMtnSetNodeCallback(motion, 25, fn_801963D0, this);
    }
}

/* Recreates the weapon for the WeaponType (s_weaponKinds has an entry for each of its values,
 * 0..5 from the parameter table). */
void GunRobot::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
    if (m_weapon != 0) {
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
    if (m_weapon != 0) {
        Matrix34 *matrix = m_enemy->m_display->GetMotion()->GetNodeMatrix(0xD49);
        m_weapon->SetMountPose(matrix);
        m_weapon->SetAlpha(GetAlpha());
        m_weapon->Update(dt);
    }
    if (!m_dashEffectRequested) {
        if (!m_dashEffect.expired()) {
            m_dashEffect.lock()->RequestStop();
        }
    } else if (m_dashEffect.expired()) {
        m_dashEffect = LaunchEnemyEffectFollowingTransform(&GetPosition(), &g_zeroVector, 0x88);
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
    if (weapon != 0 && event.eventId == EnemyMotionEventArg::MOTION_ATTRIBUTE &&
        static_cast<const EnemyMotionAttribute *>(event.payload)->kind ==
            EnemyMotionAttribute::ATTACK) {
        weapon->field_0x0 = 0;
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
        fn_8034DE08(8, &GetPosition(), -2);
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
    if (m_setData.bodyType == 0) {
        return 8.0f;
    }
    return 16.0f;
}

int GunRobot::fn_8017E14C() const {
    switch (GetWeaponType()) {
    case 0:
    case 1:
    case 5:
        return 2;
    case 2:
    case 3:
    case 4:
        return 3;
    }
    return 2;
}

int GunRobot::fn_8017EE98() {
    return 0;
}

int GunRobot::fn_8019B4C8() {
    return 1;
}

int GunRobot::fn_8018019C() const {
    switch (GetWeaponType()) {
    case 0:
    case 1:
    case 5:
        return 2;
    case 2:
    case 3:
    case 4:
        return 3;
    }
    return 2;
}

int GunRobot::fn_8017FA78() {
    switch (GetWeaponType()) {
    case 0:
    case 1:
    case 5:
        return 4;
    case 2:
    case 3:
    case 4:
        return 5;
    }
    return 2;
}

int GunRobot::fn_8019B4D0() const {
    return 7;
}

int GunRobot::fn_80180C58() const {
    return 7;
}

int GunRobot::GetDashMotion() const {
    return 0;
}

/* Show the weapon immediately for APPEAR_WAIT_ACT. For other types, hide it outside
 * the boundary and count down m_appearDelay while inside. The first countdown step
 * calls PlayAppearEffect if the timer is still nonnegative. Show the weapon once the
 * timer drops below zero and set the status flags to match. */
void GunRobot::CheckAppearance() {
    // The PS2 release (SLUS-21261, 0x4800DC) also tests WARP separately.
    if (m_setData.appearType != APPEAR_WAIT_ACT || m_setData.appearType == APPEAR_WARP) {
        if (!m_enemy->IsInBoundary(m_control->GetTargetPosition())) {
            if (m_weapon != 0) {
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
            if (m_weapon != 0) {
                m_weapon->Hide();
            }
            m_enemy->m_status->SetAppeared(false);
            m_enemy->m_status->SetHidden(true);
            return;
        }
    }
    if (m_weapon != 0) {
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
        return fn_8017E14C();
    case 1:
        return fn_8017FA78();
    case 2:
        return fn_8017E14C();
    }
    return fn_8017E14C();
}

WaitActMoveType GunRobot::GetWaitActMoveType() {
    return static_cast<WaitActMoveType>(m_setData.waitActMoveType);
}

bool GunRobot::fn_8019531C() {
    if (fn_8017B6F8() == fn_8017FA78() && IsInBoundary(m_control->GetTargetPosition())) {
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

extern "C" void fn_80194FC4() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_GUN_ROBOT, new ResourceOneFile("enemy/GunRobotData.one", false));
}

extern "C" void fn_80194F9C() {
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

GadgetParamInfo lbl_80536F44[] = {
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

GadgetTypeInfo lbl_805373A4 = {
    "GUN_ROBOT", fn_80194FC4, fn_80194F9C, GunRobotTask::Create, 0, 0, 0x68, 2, 0, 5, lbl_80536F44,
};

bool GunRobot::fn_801A84AC() {
    return false;
}
