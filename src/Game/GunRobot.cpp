/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h come first, in that order, because they emit the
 * RTTI records for TNumEdit and its derived classes and for CharaColliBase and
 * CharaColliBaseCharInfo, whose name strings open this file's .rodata in the original (USA (GUPE8P)
 * 0x804CA010), as in BulletCannon's file. Revisit with TNumEdit.h's placeholder casts. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GunRobot.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/EnemyCharInfo.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/SharedConstants.h"
#include "Game/UnkManager_80009548.h"
#include "Game/Unk802CD448.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_8040_random.h"
#include <cstdio>
#include <cstring>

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

const char *GunRobotTask::s_name = "GunRobot";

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

/* The labels of the WaitActMoveType entry's values. */
static const char *s_waitActMoveTypeLabels[4] = {
    "WaitActMoveType : STAND",
    "WaitActMoveType : LINEAR",
    "WaitActMoveType : TRIANGLE",
    "WaitActMoveType : RANDOM",
};

/* The label fn_801966C8 builds from an action type label. */
static char s_waitActLabel[0x80];

/* The label fn_80194E44 returns for the entries it does not name itself. */
static char s_label[0x80];

/* EnemyWeapon kinds by WeaponType (AUTORIFLE ... LASERRIFLE). */
static const int s_weaponKinds[6] = {3, 4, 13, 19, 20, 25};

static void fn_801963D0(_stMtnCallbackParam *data);

/* Model parts for body types A and B. */
static const Unk801A35ACEntry lbl_804CA194[3] = {{3, -1}, {4, 30}, {5, 10}};

static const Unk801A35ACEntry lbl_804CA1A0[3] = {{6, -1}, {7, 30}, {8, 10}};

/* The same as EggPawn's fn_8017D810, with this file's strings. Label callback helper for the wait action entries, WaitActMoveType (13) to Pos2_MoveSpeedRatio
 * (26). WaitActMoveType's own label records its value; the other entries get labels for that
 * move type: RANDOM renames the position 0 entries and position 1's action time (Rand_...,
 * RandomMoveRange), LINEAR and TRIANGLE keep the names of the entries they use (position 2's only
 * for TRIANGLE), STAND names position 0's action time and type Stnd_..., and the entries a move
 * type does not use get an empty label. The action type entries' labels are built from
 * actionTypeLabels and the entry's value. */
extern "C" const char *fn_801966C8(UnkParamCursor_800CBC20 *cursor,
                                   const char *const *actionTypeLabels) {
    static int s_waitActMoveType = 0;
    switch (cursor->m_index) {
    case 13:
        s_waitActMoveType = cursor->m_value;
        return s_waitActMoveTypeLabels[cursor->m_value];
    case 14:
        if (s_waitActMoveType == 3) {
            return "Rand_ActionTime";
        }
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        return "Stnd_ActionTime";
    case 15:
        if (s_waitActMoveType == 3) {
            sprintf(s_waitActLabel, "Rand_%s", actionTypeLabels[cursor->m_value]);
        } else if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            sprintf(s_waitActLabel, "Pos0_%s", actionTypeLabels[cursor->m_value]);
        } else {
            sprintf(s_waitActLabel, "Stnd_%s", actionTypeLabels[cursor->m_value]);
        }
        return s_waitActLabel;
    case 16:
        if (s_waitActMoveType == 3) {
            return "Rand_MoveSpeedRatio";
        }
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return "Pos0_MoveSpeedRatio";
        }
        break;
    case 17:
    case 18:
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 19:
        if (s_waitActMoveType == 3) {
            return "RandomMoveRange";
        }
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 20:
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            sprintf(s_waitActLabel, "Pos1_%s", actionTypeLabels[cursor->m_value]);
            return s_waitActLabel;
        }
        break;
    case 21:
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 22:
    case 23:
    case 24:
    case 26:
        if (s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 25:
        if (s_waitActMoveType == 2) {
            sprintf(s_waitActLabel, "Pos2_%s", actionTypeLabels[cursor->m_value]);
            return s_waitActLabel;
        }
        break;
    }
    return "";
}

float UnkGunRobotSetData_8019625C::GetMoveSpeedRatio(int index) const {
    if (index == 1) {
        return pos1MoveSpeedRatio;
    }
    if (index == 2) {
        return pos2MoveSpeedRatio;
    }
    return pos0MoveSpeedRatio;
}

int UnkGunRobotSetData_8019625C::GetActionType(int index) const {
    if (index == 1) {
        return pos1ActionType;
    }
    if (index == 2) {
        return pos2ActionType;
    }
    return pos0ActionType;
}

float UnkGunRobotSetData_8019625C::GetActionTime(int index) const {
    if (index == 1) {
        return pos1ActionTime;
    }
    if (index == 2) {
        return pos2ActionTime;
    }
    return pos0ActionTime;
}

/* Not matching (608 bytes against the original's 600): as in BkNinja's head callback, ours loads
 * the two angles from fn_8040F760's result into scratch registers and copies them (two extra
 * instructions), where the original loads them straight into f30 and f31. */
static void fn_801963D0(_stMtnCallbackParam *data) {
    /* GunRobot::fn_801919C0 registers this callback with the robot as its argument. */
    GunRobot *robot = static_cast<GunRobot *>(data->argument);
    Fn8040Matrix34 node;
    fn_80016370(&node, data->matrix);
    Fn8040Vector3 position(fn_8040FB08(&node));
    float yaw = 0.0f;
    float pitch = 0.0f;
    Fn8040Matrix34 body;
    body = fn_8018F870(fn_8017C684(robot), 0);
    if (robot->fn_8019531C()) {
        Fn8040Vector3 target(robot->m_control->fn_80196628(-1.0f));
        fn_8040FA20(&body, position);
        Fn8040Vector3 local(fn_8040B67C(fn_8040BEF8(&body), target));
        Fn8040Vector3 direction(fn_8040CEE8(local));
        Fn8040Vector2 angles = fn_8040F760(direction);
        yaw = angles.x;
        pitch = angles.y;
        /* The yaw is tested against 20 degrees but clamped to 30 (as in the original). */
        if (yaw > 20.0f * (lbl_805FAD38 / 180.0f)) {
            yaw = 30.0f * (lbl_805FAD38 / 180.0f);
        } else if (yaw < -(30.0f * (lbl_805FAD38 / 180.0f))) {
            yaw = -(30.0f * (lbl_805FAD38 / 180.0f));
        }
        float limit = 10.0f * (lbl_805FAD38 / 180.0f);
        if (pitch > limit) {
            pitch = limit;
        } else if (pitch < -limit) {
            pitch = -limit;
        }
    }
    robot->field_0x2E8.x = fn_8040F314(robot->field_0x2E8.x, yaw, 0.2f * fn_8018F860(robot));
    robot->field_0x2E8.y = fn_8040F314(robot->field_0x2E8.y, pitch, 0.2f * fn_8018F860(robot));
    Fn8040Matrix34 turn;
    fn_8040B6F8(&turn);
    fn_8040B848(&turn, robot->field_0x2E8.y + fn_8017C684(robot)->y);
    fn_8040B884(&turn, robot->field_0x2E8.x);
    fn_8040BAC4(&turn, fn_8040BEF8(&body));
    node = fn_8001E044(turn, node);
    fn_8040FA20(&node, position);
    fn_800163F4(data->matrix, &node);
}

GunRobot::GunRobot() : EnemyWalker(3), m_weapon(NULL), field_0x2E8(0.0f, 0.0f) {
    m_enemy = this;
    fn_8019B4BC(&lbl_805F54C0);
    field_0x2E0 = 0.0f;
    field_0x2E4 = false;
    field_0x2E5 = false;
    fn_8040E988(&field_0x2E8);
}

GunRobot::~GunRobot() {
    if (m_weapon != NULL) {
        delete m_weapon;
        m_weapon = NULL;
    }
    if (!field_0x2F0.expired()) {
        field_0x2F0.lock()->RequestStop();
    }
}

int GunRobot::fn_80191A58() {
    if (m_setData.bodyType == 0) {
        return 0x53;
    } else if (m_setData.bodyType == 1) {
        return 0x54;
    }
    return 0x27;
}

void GunRobot::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &m_setData, sizeof(m_setData));
    if (m_setData.appearType != 0) {
        fn_8017C690(this)->x += m_setData.offsetPosX;
        fn_8017C690(this)->y += m_setData.offsetPosY;
        fn_8017C690(this)->z += m_setData.offsetPosZ;
    }
    if (m_setData.appearType == 2) {
        field_0x2E0 = 1.0f;
    }
}

/* Reloads the placement settings, then rebuilds the model or the weapon when the body or weapon
 * type has changed. */
void GunRobot::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    int bodyType = m_setData.bodyType;
    int weaponType = m_setData.weaponType;
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
    if (bodyType != m_setData.bodyType) {
        fn_801919C0();
    }
    if (weaponType != m_setData.weaponType) {
        if (m_weapon != NULL) {
            delete m_weapon;
            m_weapon = NULL;
        }
        m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(fn_8017D014(this)),
                                   s_weaponKinds[m_setData.weaponType]);
    }
}

Fn8040Vector3 GunRobot::fn_8017C494(int index) const {
    Fn8040Vector3 position(field_0x48);
    switch (index) {
    case 0:
        break;
    case 1:
        position.x += m_setData.pos1X;
        position.z += m_setData.pos1Z;
        break;
    case 2:
        position.x += m_setData.pos2X;
        position.z += m_setData.pos2Z;
        break;
    case 3: {
        float distance = fn_8040EC80(-m_setData.pos1ActionTime, m_setData.pos1ActionTime);
        position +=
            fn_8040D0AC(Fn8040Vector3(distance, 0.0f, 0.0f), fn_8040EC80(0.0f, lbl_805FAD38));
        break;
    }
    }
    return position;
}

void GunRobot::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    if (m_weapon != NULL) {
        float yaw = fn_8017C684(this)->y;
        if (m_enemy->m_status->fn_8017B780() == 1) {
            yaw = -yaw;
        }
        Fn8040Vector3 offset = fn_8040D0AC(Fn8040Vector3(0.0f, 20.0f, 10.0f), yaw);
        m_weapon->fn_801AA8A0(offset);
        delete m_weapon;
        m_weapon = NULL;
    }
}

void GunRobot::fn_801919C0() {
    static Unk801A35ACDescriptor s_modelParts[2] = {
        Unk801A35ACDescriptor(lbl_804CA194, 3),
        Unk801A35ACDescriptor(lbl_804CA1A0, 3),
    };
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = Enemy::field_0x24;
    unsigned int resourceId = resources->GetPackId(key, 10);
    u32 resourceValue = resources->GetMotionId(key, 12);
    EnemyDispCommon::field_0x14 =
        fn_802CDB08(key, s_modelParts[m_setData.bodyType], resourceId, resourceValue);
    _stMtnPlayWork *motion = EnemyDispCommon::field_0x14->fn_802CD420();
    if (motion != 0) {
        fn_80415808(motion, 25, fn_801963D0, this);
    }
}

/* Not matching (registers and order): the original loads WeaponType inside the new-expression,
 * after the allocation and before the weak_ptr conversion, and reuses that register for a cleanup
 * flag; ours loads it after the conversion. fn_8019B35C's identical statement matches. */
void GunRobot::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    if (m_weapon != NULL) {
        delete m_weapon;
        m_weapon = NULL;
    }
    m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(fn_8017D014(this)),
                               s_weaponKinds[m_setData.weaponType]);
}

void GunRobot::fn_8019B3A8(float dt) {
    EnemyWalkerCommon::fn_8019B3A8(dt);
    if (m_weapon != 0) {
        Fn8040Matrix34 *matrix = m_enemy->m_display->fn_8017CC74()->fn_801A46E4(0xD49);
        m_weapon->fn_801AB590(matrix);
        m_weapon->fn_801AA8E4(field_0xEC);
        m_weapon->fn_801AB4F4(dt);
    }
    if (!field_0x2E5) {
        if (!field_0x2F0.expired()) {
            field_0x2F0.lock()->RequestStop();
        }
    } else if (field_0x2F0.expired()) {
        field_0x2F0 = fn_801A1E8C(fn_8017C690(this), &lbl_805E07A0, 0x88);
        fn_8019AA40(this, 0x601E, true);
    }
    field_0x2E5 = false;
}

void GunRobot::fn_801834D4() {
    EnemyDispCommon::fn_801834D4();
}

void GunRobot::fn_8019B408(EnemyMotionEventArg &event) {
    EnemyDispCommon::fn_8019B408(event);
    EnemyWeapon *weapon = m_weapon;
    if (weapon != 0 && event.field_0x0 == 0x5000 &&
        static_cast<const int *>(event.field_0x4)[0] == 2) {
        weapon->field_0x0 = 0;
        weapon->fn_801AB3F0();
    }
}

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

float GunRobot::fn_8019B4E8() const {
    if (m_setData.bodyType == 0) {
        return 8.0f;
    }
    return 16.0f;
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

int GunRobot::fn_8017EE98() {
    return 0;
}

int GunRobot::fn_8019B4C8() {
    return 1;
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

int GunRobot::fn_8019B4D0() {
    return 7;
}

int GunRobot::fn_80180C58() {
    return 7;
}

int GunRobot::fn_8017C70C() const {
    return 0;
}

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

int GunRobot::fn_801954DC() {
    return m_setData.appearType;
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
    return m_setData.pos1ActionTime;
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

int GunRobot::fn_8017C3CC() {
    return m_setData.waitActMoveType;
}

bool GunRobot::fn_8019531C() {
    if (fn_8017B6F8() == fn_8017FA78() && m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
        return true;
    }
    return false;
}

GunRobotTask::GunRobotTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : EnemyTemplate<GunRobot, GunRobotAI>(parent, owner) {
    m_enemy = this;
    m_name = s_name;
}

/* Not matching: the original calls the EnemyTemplate destructor; ours inlines it (BkNinja's and
 * EggPawn's task destructors have the same difference). */
GunRobotTask::~GunRobotTask() {}

extern "C" void fn_80194FC4() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(10, new ResourceOneFile("enemy/GunRobotData.one", false));
}

extern "C" void fn_80194F9C() {
    UnkResourceManager_800122D4::Instance()->Remove(10);
}

void GunRobotTask::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new GunRobotTask(fn_801EB304(fn_8001C4F8(), 14), owner);
}

/* Label callback of the AppearType to Pos2_MoveSpeedRatio entries: labels for the AppearType
 * (recording it), WeaponType and BodyType values, the entry names of the OffsetPos entries unless
 * the appear type is WAIT_ACT, and otherwise fn_801966C8's label for the entry. */
extern "C" const char *fn_80194E44(UnkParamCursor_800CBC20 *cursor) {
    static int s_appearType = 0;
    strcpy(s_label, fn_801966C8(cursor, s_actionTypeLabels));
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

bool GunRobot::fn_801A84AC() {
    return false;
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
