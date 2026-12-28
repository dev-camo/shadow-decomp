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
#include "Game/UnkEnemyParaData_8017B8E4.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_801A35AC.h"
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
const Unk801A35ACEntry lbl_804CA194[3] = {{3, -1}, {4, 30}, {5, 10}};
const Unk801A35ACEntry lbl_804CA1A0[3] = {{6, -1}, {7, 30}, {8, 10}};

const char *GunRobotTask::s_name = "GunRobot";

/* Motion node callback for node 25 (registered by fn_801919C0 with the robot as its argument):
 * while fn_8019531C holds, turns the node towards the position the AI's fn_80196628(-1.0f) returns.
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
        Vector3 target(robot->m_control->fn_80196628(-1.0f));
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
    robot->field_0x2E8.x = LerpAngle(robot->field_0x2E8.x, angles.x, 0.2f * fn_8018F860(robot));
    robot->field_0x2E8.y = LerpAngle(robot->field_0x2E8.y, angles.y, 0.2f * fn_8018F860(robot));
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
    field_0x2E0 = 0.0f;
    field_0x2E4 = false;
    field_0x2E5 = false;
    field_0x2E8.Clear();
}

GunRobot::~GunRobot() {
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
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
void GunRobot::fn_8019B360(SetAdapter *owner) {
    TEnemySetBase::fn_8019B360(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    if (m_setData.appearType != 0) {
        GetPosition().x += m_setData.offsetX;
        GetPosition().y += m_setData.offsetY;
        GetPosition().z += m_setData.offsetZ;
    }
    if (m_setData.appearType == 2) {
        field_0x2E0 = 1.0f;
    }
}

/* Rereads the placement, then rebuilds the display parts when the BodyType changed and the weapon
 * when the WeaponType changed. */
void GunRobot::fn_8019B35C(SetAdapter *owner) {
    int previousBodyType = m_setData.bodyType;
    int previousWeaponType = m_setData.weaponType;
    fn_8019B360(owner);
    fn_8019B404(GetPosition(), GetRotation());
    m_control->fn_8017C680();
    if (previousBodyType != m_setData.bodyType) {
        fn_801919C0();
    }
    if (previousWeaponType != m_setData.weaponType) {
        if (m_weapon != 0) {
            delete m_weapon;
            m_weapon = 0;
        }
        m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(fn_8017D014(this)),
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
        Vector3 push = RotateY(Vector3(0.0f, 20.0f, 10.0f), angle);
        m_weapon->fn_801AA8A0(push);
        delete m_weapon;
        m_weapon = 0;
    }
}

/* Builds the display for the BodyType and registers the aiming callback for motion node 25. */
void GunRobot::fn_801919C0() {
    static Unk801A35ACDescriptor s_parts[2] = {
        Unk801A35ACDescriptor(lbl_804CA194, 3),
        Unk801A35ACDescriptor(lbl_804CA1A0, 3),
    };
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, 10);
    u32 motionId = resources->GetMotionId(key, 12);
    EnemyDispCommon::field_0x14 =
        EnemyRender::Create(key, s_parts[m_setData.bodyType], boneId, motionId);
    _stMtnPlayWork *motion = EnemyDispCommon::field_0x14->GetPlayWork();
    if (motion != 0) {
        stMtnSetNodeCallback(motion, 25, fn_801963D0, this);
    }
}

/* Recreates the weapon for the WeaponType (s_weaponKinds has an entry for each of its values,
 * 0..5 from the parameter table). */
void GunRobot::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
    m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(fn_8017D014(this)),
                               s_weaponKinds[GetWeaponType()]);
}

/* Aims and runs the weapon. While field_0x2E5 is clear, stops the effect at 0x2F0; when it is set
 * and no effect runs, starts effect 0x88 at the position with sound 0x601E. Clears the flag each
 * frame (names of the flag and effect inferred). */
void GunRobot::fn_8019B3A8(float dt) {
    EnemyWalkerCommon::fn_8019B3A8(dt);
    if (m_weapon != 0) {
        Matrix34 *matrix = m_enemy->m_display->fn_8017CC74()->fn_801A46E4(0xD49);
        m_weapon->fn_801AB590(matrix);
        m_weapon->fn_801AA8E4(field_0xEC);
        m_weapon->fn_801AB4F4(dt);
    }
    if (!field_0x2E5) {
        if (!m_effect.expired()) {
            m_effect.lock()->RequestStop();
        }
    } else if (m_effect.expired()) {
        m_effect = LaunchEnemyEffectFollowingTransform(&GetPosition(), &g_zeroVector, 0x88);
        fn_8019AA40(this, 0x601E, true);
    }
    field_0x2E5 = false;
}

void GunRobot::fn_801834D4() {
    EnemyDispCommon::fn_801834D4();
}

/* Fires the weapon on motion event 0x5000 with argument 2. */
void GunRobot::fn_8019B408(EnemyMotionEventArg &event) {
    EnemyDispCommon::fn_8019B408(event);
    EnemyWeapon *weapon = m_weapon;
    if (weapon != 0 && event.field_0x0 == 0x5000 &&
        static_cast<const int *>(event.field_0x4)[0] == 2) {
        weapon->field_0x0 = 0;
        weapon->fn_801AB3F0();
    }
}

/* Event 14 (destroyed): shakes the camera, vibrates the pad and plays sound 0x601C; event 13
 * plays sound 0x601D; event 25 sets field_0x2E5 when the movement's slot 0x18 agrees. */
bool GunRobot::fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {
    if (EnemyDispCommon::fn_8019B40C(event)) {
        return true;
    }
    switch (event->field_0x0) {
    case 14:
        CameraManager::Instance()->StartShake(0.5f, SonicteamUSA::System::Camera::CAMERA_SHAKE_WEAK,
                                              0);
        fn_8034DE08(8, &GetPosition(), -2);
        fn_8019AA40(this, 0x601C, true);
        return true;
    case 13:
        fn_8019AA40(this, 0x601D, true);
        return true;
    case 25:
        if (m_enemy->m_movement->IsOnGround()) {
            field_0x2E5 = true;
        }
        return true;
    }
    return false;
}

float GunRobot::fn_8019B4E8() const {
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

/* Shows or hides the weapon (fn_801AA868 reaches its model's Show, fn_801AA830 its Hide) and
 * sets the status flags to match. AppearType 0 always shows it. Otherwise, while the control
 * component's position is outside the boundary, the weapon is hidden; inside it, the weapon stays
 * hidden until the countdown at field_0x2E0 drops below zero (the display's slot 0x50 runs the
 * first time it counts down), and is then shown. */
void GunRobot::fn_801A7FA0() {
    if (m_setData.appearType != 0 || m_setData.appearType == 2) {
        if (!m_enemy->IsInBoundary(*m_control->fn_8017C3C8())) {
            if (m_weapon != 0) {
                m_weapon->fn_801AA830();
            }
            m_enemy->m_status->fn_8017B710(0);
            m_enemy->m_status->fn_8017B718(1);
            return;
        }
        if ((field_0x2E0 -= fn_8017C3B0(this)) >= 0.0f) {
            if (!field_0x2E4) {
                field_0x2E4 = true;
                fn_801812C8();
            }
            if (m_weapon != 0) {
                m_weapon->fn_801AA830();
            }
            m_enemy->m_status->fn_8017B710(0);
            m_enemy->m_status->fn_8017B718(1);
            return;
        }
    }
    if (m_weapon != 0) {
        m_weapon->fn_801AA868();
    }
    m_status->fn_8017B718(0);
    m_status->fn_8017B710(1);
}

int GunRobot::fn_801954DC() {
    return m_setData.appearType;
}

float GunRobot::GetWaitActMoveSpeedRatio(WaitActPointIndex index) {
    return WaitActParam<UnkGunRobotSetData_8019625C>::GetMoveSpeedRatio(m_setData, index);
}

int GunRobot::GetWaitActType(WaitActPointIndex index) {
    return WaitActParam<UnkGunRobotSetData_8019625C>::GetActionType(m_setData, index);
}

float GunRobot::GetWaitActTime(WaitActPointIndex index) {
    return WaitActParam<UnkGunRobotSetData_8019625C>::GetActionTime(m_setData, index);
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
    if (fn_8017B6F8() == fn_8017FA78() && IsInBoundary(*m_control->fn_8017C3C8())) {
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
    static int s_appearType = 0;
    strcpy(s_label,
           WaitActParam<UnkGunRobotSetData_8019625C>::GetLabel(cursor, s_actionTypeLabels));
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
        if (s_appearType != 0) {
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
