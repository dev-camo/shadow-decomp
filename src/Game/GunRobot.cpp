/* GunRobot, the GUN_ROBOT enemy, and its task GunRobotTask (class names from RTTI); original
 * filename unknown. TNumEdit.h comes first: the unit's .rodata starts with its type names, followed
 * by CharaColliBaseCharInfo.h's (USA 0x804CA010). Matching workaround: as in EggPawn.cpp, nothing
 * else here uses the two headers; their stand-in inline functions emit that data. Revisit with
 * EggPawn's. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GunRobot.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkEnemyParaData_8017B8E4.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_801A35AC.h"
#include "Game/EnemyRender.h"
#include "Game/SharedConstants.h"
#include "Game/UnkManager_80009548.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8040_random.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include <cstring>
#include "Game/fn_804157E8_motion_control.h"

const char *GunRobotTask::s_name = "GunRobot";

// Defined in WaitActParamLabel.h, included at the end of the file.
static const char *GetWaitActParamLabel(UnkParamCursor_800CBC20 *cursor,
                                        const char *const *actionTypeLabels);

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

/* The label that fn_80194E44 returns for the entries it does not name itself. */
static char s_label[0x80];

/* Label callback of the AppearType to Pos2_MoveSpeedRatio entries: labels for the AppearType
 * (recording it), WeaponType and BodyType values, the entry names of the OffsetPos entries unless
 * the appear type is WAIT_ACT, and otherwise the wait action label for the entry. */
extern "C" const char *fn_80194E44(UnkParamCursor_800CBC20 *cursor) {
    static int s_appearType = 0;
    strcpy(s_label, GetWaitActParamLabel(cursor, s_actionTypeLabels));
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

void GunRobotTask::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new GunRobotTask(fn_801EB304(fn_8001C4F8(), 14), owner);
}

extern "C" void fn_80194F9C() {
    UnkResourceManager_800122D4::Instance()->Remove(10);
}

extern "C" void fn_80194FC4() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(10, new ResourceOneFile("enemy/GunRobotData.one", false));
}

GadgetParamInfo lbl_80536F44[] = {
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "AppearType", 0, 0, 3, 0.0f, 0.0f, 0.0f, fn_80194E44, 0},
    {1, "WeaponType", 0, 0, 5, 0.0f, 0.0f, 0.0f, fn_80194E44, 0},
    {1, "BodyType", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_80194E44, 0},
    {4, "OffsetPos_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80194E44, 0},
    {4, "OffsetPos_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80194E44, 0},
    {4, "OffsetPos_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80194E44, 0},
    {1, "WaitActMoveType", 0, 0, 3, 0.0f, 0.0f, 0.0f, fn_80194E44, 0},
    {4, "Pos0_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, fn_80194E44, 0},
    {1, "Pos0_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_80194E44, 0},
    {4, "Pos0_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_80194E44, 0},
    {4, "Pos1_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80194E44, 0},
    {4, "Pos1_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80194E44, 0},
    {4, "Pos1_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, fn_80194E44, 0},
    {1, "Pos1_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_80194E44, 0},
    {4, "Pos1_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_80194E44, 0},
    {4, "Pos2_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80194E44, 0},
    {4, "Pos2_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80194E44, 0},
    {4, "Pos2_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, fn_80194E44, 0},
    {1, "Pos2_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_80194E44, 0},
    {4, "Pos2_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_80194E44, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

GadgetTypeInfo lbl_805373A4 = {
    "GUN_ROBOT", fn_80194FC4, fn_80194F9C, GunRobotTask::Create, 0, 0, 0x68, 2, 0, 5, lbl_80536F44,
};

GunRobotTask::~GunRobotTask() {}

GunRobotTask::GunRobotTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : EnemyTemplate<GunRobot, GunRobotAI>(parent, owner) {
    m_enemy = this;
    m_name = s_name;
}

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

GunRobot::GunRobot() : EnemyWalker(3), m_weapon(0), field_0x2E8(0.0f, 0.0f) {
    m_enemy = this;
    fn_8019B4BC(&lbl_805F54C0);
    field_0x2E0 = 0.0f;
    field_0x2E4 = false;
    field_0x2E5 = false;
    fn_8040E988(&field_0x2E8);
}

bool GunRobot::fn_8019531C() {
    if (fn_8017B6F8() == fn_8017FA78() && m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
        return true;
    }
    return false;
}

/* Motion node callback for node 25 (registered by fn_801919C0 with the robot as its argument):
 * while fn_8019531C holds, turns the node towards the position the AI's fn_80196628(-1.0f)
 * returns. fn_8040F760 gives the direction's pitch in x and yaw in y; the pitch is limited to 30
 * degrees and applied about x (fn_8040B884), the yaw to 10 degrees and applied about y with the
 * body's yaw (fn_8040B848). Both stored angles ease with 0.2 of the frame time. The same code as
 * BkNinja's node callback. */
/* Not matching (registers): as in BkNinja's copy, yaw and pitch take f30 and f31 the other way
 * round, and ours copies the angles from fn_8040F760's result through scratch registers. */
void fn_801963D0(_stMtnCallbackParam *data) {
    GunRobot *robot = static_cast<GunRobot *>(data->argument);
    Fn8040Matrix34 node;
    fn_80016370(&node, data->matrix);
    Fn8040Vector3 position(fn_8040FB08(&node));
    float pitch = 0.0f;
    float yaw = 0.0f;
    Fn8040Matrix34 body;
    body = fn_8018F870(fn_8017C684(robot), 0);
    if (robot->fn_8019531C()) {
        Fn8040Vector3 target(robot->m_control->fn_80196628(-1.0f));
        fn_8040FA20(&body, position);
        Fn8040Vector3 local(fn_8040B67C(fn_8040BEF8(&body), target));
        Fn8040Vector3 direction(fn_8040CEE8(local));
        Fn8040Vector2 angles = fn_8040F760(direction);
        pitch = angles.x;
        yaw = angles.y;
        float toRadians = lbl_805FAD38 / 180.0f;
        if (pitch > 30.0f * toRadians) {
            pitch = 30.0f * toRadians;
        } else if (pitch < -(30.0f * toRadians)) {
            pitch = -(30.0f * toRadians);
        }
        if (yaw > 10.0f * toRadians) {
            yaw = 10.0f * toRadians;
        } else if (yaw < -(10.0f * toRadians)) {
            yaw = -(10.0f * toRadians);
        }
    }
    robot->field_0x2E8.x = fn_8040F314(robot->field_0x2E8.x, pitch, 0.2f * fn_8018F860(robot));
    robot->field_0x2E8.y = fn_8040F314(robot->field_0x2E8.y, yaw, 0.2f * fn_8018F860(robot));
    Fn8040Matrix34 turn;
    fn_8040B6F8(&turn);
    fn_8040B848(&turn, robot->field_0x2E8.y + fn_8017C684(robot)->y);
    fn_8040B884(&turn, robot->field_0x2E8.x);
    fn_8040BAC4(&turn, fn_8040BEF8(&body));
    node = fn_8001E044(turn, node);
    fn_8040FA20(&node, position);
    fn_800163F4(data->matrix, &node);
}

/* Display parts by BodyType. */
const Unk801A35ACEntry lbl_804CA194[3] = {{3, -1}, {4, 30}, {5, 10}};
const Unk801A35ACEntry lbl_804CA1A0[3] = {{6, -1}, {7, 30}, {8, 10}};

/* Builds the display for the BodyType and registers the aiming callback for motion node 25. */
void GunRobot::fn_801919C0() {
    static Unk801A35ACDescriptor s_parts[2] = {
        Unk801A35ACDescriptor(lbl_804CA194, 3),
        Unk801A35ACDescriptor(lbl_804CA1A0, 3),
    };
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = Enemy::field_0x24;
    unsigned int resourceId = resources->GetPackId(key, 10);
    u32 resourceValue = resources->GetMotionId(key, 12);
    EnemyDispCommon::field_0x14 =
        fn_802CDB08(key, s_parts[m_setData.bodyType], resourceId, resourceValue);
    _stMtnPlayWork *motion = EnemyDispCommon::field_0x14->fn_802CD420();
    if (motion != 0) {
        fn_80415808(motion, 25, fn_801963D0, this);
    }
}

/* Shows or hides the weapon (fn_801AA868 reaches its model's Show, fn_801AA830 its Hide) and
 * sets the status flags to match. AppearType 0 always shows it. Otherwise, while the control
 * component's position is outside the boundary, the weapon is hidden; inside it, the weapon stays
 * hidden until the countdown at field_0x2E0 drops below zero (the display's slot 0x50 runs the
 * first time it counts down), and is then shown. */
void GunRobot::fn_801A7FA0() {
    if (m_setData.appearType != 0 || m_setData.appearType == 2) {
        const Fn8040Vector3 *position = m_control->fn_8017C3C8();
        if (!m_enemy->m_boundary.fn_801A68C0(*position)) {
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

/* Event 14 (destroyed): shakes the camera, vibrates the pad and plays sound 0x601C; event 13
 * plays sound 0x601D; event 25 sets field_0x2E5 when the movement's slot 0x18 agrees. */
bool GunRobot::fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {
    if (EnemyDispCommon::fn_8019B40C(event)) {
        return true;
    }
    switch (event->field_0x0) {
    case 14:
        fn_8000D8EC(UnkManager_80009548::Instance(), 0.5f, 0, 0);
        fn_8034DE08(8, fn_8017C690(this), -2);
        fn_8019AA40(this, 0x601C, true);
        return true;
    case 13:
        fn_8019AA40(this, 0x601D, true);
        return true;
    case 25:
        if (m_enemy->m_movement->fn_8019588C()) {
            field_0x2E5 = true;
        }
        return true;
    }
    return false;
}

/* The point of patrol index: the start position, the start moved by Pos1 or Pos2, or (3) a
 * random point within Pos1's ActionTime of the start. */
Fn8040Vector3 GunRobot::fn_8017C494(int index) const {
    Fn8040Vector3 position(field_0x48);
    switch (index) {
    case 0:
        break;
    case 1:
        position.x += m_setData.pos1.x;
        position.z += m_setData.pos1.z;
        break;
    case 2:
        position.x += m_setData.pos2.x;
        position.z += m_setData.pos2.z;
        break;
    case 3: {
        float radius = fn_8040EC80(-m_setData.pos1.actionTime, m_setData.pos1.actionTime);
        position += fn_8040D0AC(Fn8040Vector3(radius, 0.0f, 0.0f), fn_8040EC80(0.0f, lbl_805FAD38));
        break;
    }
    }
    return position;
}

int GunRobot::fn_8017C3D4(int index) {
    switch (fn_8017C5A8(index)) {
    case 0:
        return fn_8017E14C();
    case 1:
        return fn_8017FA78();
    case 2:
        return fn_8017E14C();
    }
    return fn_8017E14C();
}

/* EnemyWeapon kind by WeaponType. */
static const int s_weaponKinds[6] = {3, 4, 13, 19, 20, 25};

bool GunRobot::fn_801A84AC() {
    return false;
}

/* Aims and runs the weapon. While field_0x2E5 is clear, stops the effect at 0x2F0; when it is set
 * and no effect runs, starts effect 0x88 at the position with sound 0x601E. Clears the flag each
 * frame (names of the flag and effect inferred). */
void GunRobot::fn_8019B3A8(float dt) {
    EnemyWalkerCommon::fn_8019B3A8(dt);
    if (m_weapon != 0) {
        Fn8040Matrix34 *matrix = m_enemy->m_display->fn_8017CC74()->fn_801A46E4(0xD49);
        m_weapon->fn_801AB590(matrix);
        m_weapon->fn_801AA8E4(field_0xEC);
        m_weapon->fn_801AB4F4(dt);
    }
    if (!field_0x2E5) {
        if (!m_effect.expired()) {
            m_effect.lock()->RequestStop();
        }
    } else if (m_effect.expired()) {
        m_effect = fn_801A1E8C(fn_8017C690(this), &lbl_805E07A0, 0x88);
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

/* Drops the weapon with a push up and forward when the enemy is destroyed; the push is mirrored
 * when the status slot 0x74 reports 1. */
void GunRobot::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    if (m_weapon != 0) {
        float angle = fn_8017C684(this)->y;
        if (m_enemy->m_status->fn_8017B780() == 1) {
            angle = -angle;
        }
        Fn8040Vector3 push = fn_8040D0AC(Fn8040Vector3(0.0f, 20.0f, 10.0f), angle);
        m_weapon->fn_801AA8A0(push);
        delete m_weapon;
        m_weapon = 0;
    }
}

/* Recreates the weapon for the WeaponType (s_weaponKinds has an entry for each of its values,
 * 0..5 from the parameter table).
 * Not matching (registers and order): the original loads the WeaponType after the allocation
 * succeeds and uses one register less; passing m_setData.weaponType directly is further off. */
void GunRobot::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
    int weaponType = m_setData.weaponType;
    m_weapon =
        new EnemyWeapon(boost::weak_ptr<CharInfo>(fn_8017D014(this)), s_weaponKinds[weaponType]);
}

/* Rereads the placement, then rebuilds the display parts when the BodyType changed and the weapon
 * when the WeaponType changed. */
void GunRobot::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    int previousBodyType = m_setData.bodyType;
    int previousWeaponType = m_setData.weaponType;
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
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

/* Reads the placement; AppearType other than 0 moves the enemy by OffsetPos. */
void GunRobot::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &m_setData, sizeof(m_setData));
    if (m_setData.appearType != 0) {
        fn_8017C690(this)->x += m_setData.offsetX;
        fn_8017C690(this)->y += m_setData.offsetY;
        fn_8017C690(this)->z += m_setData.offsetZ;
    }
    if (m_setData.appearType == 2) {
        field_0x2E0 = 1.0f;
    }
}

float GunRobot::fn_8017C5CC(int index) {
    return m_setData.GetMoveSpeedRatio(index);
}

int GunRobot::fn_8017C5A8(int index) {
    return m_setData.GetActionType(index);
}

float GunRobot::fn_8017C584(int index) {
    return m_setData.GetActionTime(index);
}

float GunRobot::fn_8017C48C() const {
    return m_setData.pos1.actionTime;
}

int GunRobot::fn_8017C3CC() {
    return m_setData.waitActMoveType;
}

int GunRobot::fn_801954DC() {
    return m_setData.appearType;
}

int GunRobot::fn_8017C70C() const {
    return 0;
}

int GunRobot::fn_80180C58() const {
    return 7;
}

int GunRobot::fn_8019B4D0() const {
    return 7;
}

int GunRobot::fn_8017FA78() {
    switch (m_setData.weaponType) {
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

int GunRobot::fn_8018019C() const {
    switch (m_setData.weaponType) {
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

int GunRobot::fn_8019B4C8() {
    return 1;
}

int GunRobot::fn_8017EE98() {
    return 0;
}

int GunRobot::fn_8017E14C() const {
    switch (m_setData.weaponType) {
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

float GunRobot::fn_8019B4E8() const {
    if (m_setData.bodyType == 0) {
        return 8.0f;
    }
    return 16.0f;
}

int GunRobot::fn_80191A58() {
    if (m_setData.bodyType == 0) {
        return 0x53;
    }
    if (m_setData.bodyType == 1) {
        return 0x54;
    }
    return 0x27;
}

float UnkGunRobotSetData_8019625C::GetActionTime(int index) {
    if (index == 1) {
        return pos1.actionTime;
    }
    if (index == 2) {
        return pos2.actionTime;
    }
    return pos0ActionTime;
}

int UnkGunRobotSetData_8019625C::GetActionType(int index) {
    if (index == 1) {
        return pos1.actionType;
    }
    if (index == 2) {
        return pos2.actionType;
    }
    return pos0ActionType;
}

float UnkGunRobotSetData_8019625C::GetMoveSpeedRatio(int index) {
    if (index == 1) {
        return pos1.moveSpeedRatio;
    }
    if (index == 2) {
        return pos2.moveSpeedRatio;
    }
    return pos0MoveSpeedRatio;
}

/* Matching workaround: auto_inline around this destructor. The original's GunRobotTask destructor
 * calls EnemyTemplate's, which calls this one. With the stock GC/2.7 compiler and -inline noauto,
 * GunRobotTask's expands EnemyTemplate's (61 words against 36) unless auto_inline is on here.
 * Defining this destructor inline gives the same code but moves it out of the original's function
 * order. A tooling constraint, not a claim about the original source; revisit if the original's
 * inline settings for this file are established. */
#pragma auto_inline on
GunRobot::~GunRobot() {
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
}
#pragma auto_inline reset

/* Included last: its labels and buffer follow the rest of the file's data in the original. */
#include "Game/WaitActParamLabel.h"
