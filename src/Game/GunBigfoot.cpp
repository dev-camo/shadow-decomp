/* GunBigfoot, the GUN_BIGFOOT enemy: the enemy part and its gadget task (class names from RTTI);
 * original filename unknown. Functions are defined in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/GunBigfoot.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/EnemyCharInfo.h"
#include "Game/EnemyWeapon.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/LockonTarget.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerManage.h"
#include "Game/ResourceOneFile.h"
#include "Game/SharedConstants.h"
#include "Game/EnemyRender.h"
#include "Game/UnkEnemyParaData_8017B8E4.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_8012773C.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_80221BA8.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkTaskManager_8001C4F8.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;

extern "C" {
const char *fn_80287014(UnkParamCursor_800CBC20 *cursor);
void fn_80286FB4();
void fn_80286F8C();
}

namespace GunBigfoot {

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). */
const UnkEnemyParaEntry_800C9178 lbl_805F82B0[1] = {
    {9, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F82B8[1] = {
    {1, -1, 1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F82C0[1] = {
    {7, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804F85B0[2] = {
    {3, -1, -1, 10, 2},
    {2, -1, -1, 20, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F82C8[1] = {
    {4, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F82D0[1] = {
    {1, -1, -1, 60, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F82D8[1] = {
    {1, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804F85C0[2] = {
    {5, -1, -1, 30, 0},
    {5, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F82E0[1] = {
    {6, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F82E8[1] = {
    {8, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F82F0[1] = {
    {4, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F82F8[1] = {
    {8, -1, -1, 10, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804F85D0[12] = {
    {lbl_805F82B0, 1, -3}, {lbl_805F82B8, 1, -3}, {lbl_805F82C0, 1, -3}, {lbl_804F85B0, 2, -3},
    {lbl_805F82C8, 1, -3}, {lbl_805F82D0, 1, -3}, {lbl_805F82D8, 1, -3}, {lbl_804F85C0, 2, -3},
    {lbl_805F82E0, 1, -3}, {lbl_805F82E8, 1, -3}, {lbl_805F82F0, 1, -3}, {lbl_805F82F8, 1, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F8300 = {lbl_804F85D0, 12};

/* The weapon kind of each weapon type (VULCAN, MISSILE), passed to fn_80051C34 and fn_80221BA8. */
static const int s_weaponKinds[2] = {5, 0x14};

/* The display model's parts for each weapon type: the body and the gun on the frame 0xC81. */
static const Unk801A35ACEntry s_modelParts[2][2] = {
    {{3, -1}, {5, 0xC81}},
    {{4, -1}, {5, 0xC81}},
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
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "AppearType", 0, 0, 4, 0.0f, 0.0f, 0.0f, fn_80287014, 0},
    {1, "WeaponType", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_80287014, 0},
    {4, "OffsetPos_Y", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_80287014, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

GadgetTypeInfo lbl_8054E85C = {
    "GUN_BIGFOOT", fn_80286FB4, fn_80286F8C, GunBigfootTask::Create, 0, 0, 0x66, 2, 0, 5,
    s_paramInfo,
};

/* Node callback of the gun frame 0xC9E (registered by fn_801919C0 with the enemy as its argument):
 * while field_0x2A2 is set, turns the node towards the aim position field_0x2B0, by at most 45
 * degrees about the first angle and 0 to -40 degrees about the second; the first stays 0 unless
 * the enemy hovers (field_0x2A0). The stored angles field_0x2A4 ease towards these at the enemy's
 * rate (fn_8017C3B0), and the third back to 0. */
static void fn_8028821C(_stMtnCallbackParam *data) {
    float angleX = 0.0f;
    float angleY = angleX;
    Fn8040Matrix34 node;
    fn_80016370(&node, data->matrix);
    GunBigfoot *bigfoot = static_cast<GunBigfoot *>(data->argument);
    if (bigfoot != NULL && bigfoot->field_0x2A2) {
        Fn8040Vector3 local(fn_8040B67C(fn_8040BEF8(&node), bigfoot->fn_802883DC()));
        Fn8040Vector3 direction(fn_8040CEE8(local));
        Fn8040Vector2 angles = fn_8040F760(direction);
        angleX = angles.x;
        angleY = angles.y;
        if (!bigfoot->field_0x2A0) {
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
    // The enemy is not tested again here: fn_801919C0 registers the callback with it.
    float rate = fn_8017C3B0(bigfoot);
    bigfoot->field_0x2A4.y = fn_8012773C(angleY, bigfoot->field_0x2A4.y, rate);
    bigfoot->field_0x2A4.x = fn_8012773C(angleX, bigfoot->field_0x2A4.x, rate);
    bigfoot->field_0x2A4.z = fn_8012773C(0.0f, bigfoot->field_0x2A4.z, rate);
    Fn8040Matrix34 turn;
    fn_8040B6F8(&turn);
    fn_8001E070(&turn, &bigfoot->field_0x2A4, 1);
    fn_8040BAC4(&node, turn);
    fn_800163F4(data->matrix, &node);
}

GunBigfoot::GunBigfoot()
    : EnemyWalkerCommon(ENEMY_GUN_BIGFOOT), field_0x298(NULL), field_0x2A4(0.0f, 0.0f, 0.0f) {
    m_enemy = this;
    fn_8019B4BC(&lbl_805F8300);
    field_0x29C = 0;
    field_0x2A0 = false;
    field_0x2A1 = false;
    field_0x2A2 = false;
    fn_8040E970(&field_0x2A4);
    fn_8040CE60(&field_0x2B0);
}

/* Matching workaround: auto_inline around this destructor. The original's GunBigfootTask destructor
 * calls EnemyTemplate's, which calls this one. With the stock GC/2.7 compiler and -inline noauto,
 * GunBigfootTask's expands EnemyTemplate's (61 words against 36) unless auto_inline is on here.
 * Defining this destructor inline gives the same code but moves it out of the original's function
 * order. A tooling constraint, not a claim about the original source; revisit if the original's
 * inline settings for this file are established. */
#pragma auto_inline on
GunBigfoot::~GunBigfoot() {
    if (field_0x298 != NULL) {
        delete field_0x298;
        field_0x298 = NULL;
    }
    field_0x2BC.fn_801D455C();
    if (EnemyDispCommon::field_0x14) {
        _stMtnPlayWork *motion = EnemyDispCommon::field_0x14->fn_802CD420();
        if (motion != 0) {
            fn_80415808(motion, 0xC9E, NULL, NULL);
        }
    }
}
#pragma auto_inline reset

void GunBigfoot::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
}

unsigned char GunBigfoot::fn_8017B748() {
    if (field_0x2A0) {
        return 0;
    }
    return EnemyStatusCommon::fn_8017B748();
}

unsigned char GunBigfoot::fn_8017B770() {
    if (field_0x2A0) {
        return 0;
    }
    return EnemyStatusCommon::fn_8017B770();
}

float GunBigfoot::fn_8019B4E0() const {
    if (field_0x2A0) {
        return 0.0f;
    }
    return EnemyParamCommon::fn_8019B4E0();
}

void GunBigfoot::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &m_setData, sizeof(m_setData));
    switch (m_setData.appearType) {
    case 2:
        fn_8017C690(this)->y += m_setData.offsetY;
        break;
    case 1:
    case 4:
        field_0x2A0 = true;
        break;
    }
}

void GunBigfoot::fn_801A7FA0() {
    if (m_setData.appearType == 2 && !m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
        m_status->fn_8017B718(1);
        m_status->fn_8017B710(0);
    } else {
        m_status->fn_8017B718(0);
        m_status->fn_8017B710(1);
    }
}

void GunBigfoot::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    Fn8040Vector3 velocity(0.0f, 40.0f, 0.0f);
    int weaponType = m_setData.weaponType;
    fn_80221BA8(*fn_8017C690(this) + Fn8040Vector3(0.0f, 30.0f, 0.0f), *fn_8017C684(this), velocity,
                s_weaponKinds[weaponType], -1);
}

/* Not matching: the original copies the key to r4 before the branch on the weapon type; ours
 * copies it after the branch and adds a copy of the manager to r3 (58 words against 57). */
void GunBigfoot::fn_801919C0() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = m_resourceKey;
    int pack = 7;
    if (m_setData.weaponType != 0) {
        pack = 8;
    }
    unsigned int packId = resources->GetPackId(key, pack);
    unsigned int motionId = resources->GetMotionId(key, 10);
    EnemyDispCommon::field_0x14 = fn_802CDB08(
        key, Unk801A35ACDescriptor(s_modelParts[m_setData.weaponType], 2), packId, motionId);
    if (EnemyDispCommon::field_0x14) {
        _stMtnPlayWork *motion = EnemyDispCommon::field_0x14->fn_802CD420();
        if (motion != 0) {
            fn_80415808(motion, 0xC9E, fn_8028821C, this);
        }
    }
}

void GunBigfoot::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
}

void GunBigfoot::fn_8019B3A8(float dt) {
    EnemyWalkerCommon::fn_8019B3A8(dt);
    if (field_0x2A1) {
        if (field_0x2BC.field_0x0 == NULL) {
            field_0x2BC = fn_8019A908(this, 0x6022, true);
        }
    } else {
        field_0x2BC.fn_801D455C();
    }
    field_0x2A1 = false;
}

void GunBigfoot::fn_8019B408(EnemyMotionEventArg &event) {
    EnemyDispCommon::fn_8019B408(event);
    if (event.field_0x0 == 0x5000) {
        // As in EggShadowAndroid, the model's 0x5000 events are assumed to carry a payload.
        const int *data = static_cast<const int *>(event.field_0x4);
        if (data[0] == 2 && data[1] == m_setData.weaponType) {
            fn_80287AB4();
        }
    }
}

void GunBigfoot::fn_80287AB4() {
    switch (m_setData.weaponType) {
    case 0:
        fn_802879A0();
        break;
    case 1:
        fn_802875D8();
        break;
    }
}

void GunBigfoot::fn_802879A0() {
    Fn8040Matrix34 *frame = fn_8019448C(0xC9F);
    if (frame) {
        Fn8040Vector3 position;
        fn_8040FAA0(&position, frame);
        Fn8040Vector3 direction(0.0f, 0.0f, -1.0f);
        direction = fn_8040B618(*frame, direction);
        UnkParams_80051D10 params(boost::weak_ptr<CharInfo>(fn_8017D014(m_enemy)), 1, position,
                                  direction, lbl_805E07A0);
        fn_80051C34(s_weaponKinds[m_setData.weaponType], params);
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x200C, &position, 0, 1);
    }
}

void GunBigfoot::fn_802875D8() {
    Fn8040Matrix34 *frame = fn_8019448C(field_0x29C + 0xCD0);
    if (frame) {
        Fn8040Vector3 position;
        fn_8040FAA0(&position, frame);
        Fn8040Vector3 direction(0.0f, 0.0f, -1.0f);
        direction = fn_8040B618(*frame, direction);
        boost::shared_ptr<Weapon::LockonTarget> target =
            boost::shared_ptr<Weapon::LockonTarget>(new Weapon::LockonTarget());
        if (target) {
            boost::weak_ptr<CharInfo> targetInfo =
                fn_800A8A7C(UnkManager_80074194::Instance(), fn_8017C690(this));
            boost::shared_ptr<CharInfo> character = targetInfo.lock();
            if (character) {
                boost::shared_ptr<Player::PlayerBase> player =
                    boost::dynamic_pointer_cast<Player::PlayerBase>(character);
                if (player && player->field_0x24C != 0) {
                    target->fn_80061054(player->field_0x24C->fn_80206574());
                    target->fn_80060F70();
                    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x201D, 0, NULL);
                }
            }
            UnkParams_80051D10 params(boost::weak_ptr<CharInfo>(fn_8017D014(m_enemy)), target, 1,
                                      position, direction, lbl_805E07A0);
            lbl_8051DDB4.create(&params);
        }
        if (++field_0x29C >= 8) {
            field_0x29C = 0;
        }
    }
}

void GunBigfoot::fn_802875C8() {
    field_0x29C &= 4;
}

bool GunBigfoot::fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {
    if (EnemyDispCommon::fn_8019B40C(event)) {
        return true;
    }
    switch (event->field_0x0) {
    case 0x12:
        fn_8000D8EC(UnkManager_80009548::Instance(), 0.5f, 0, 0);
        fn_8034DE08(8, fn_8017C690(this), -2);
        fn_8019AA40(this, 0x601F, true);
        return true;
    case 0x11:
        fn_8019AA40(this, 0x6020, true);
        fn_8017CA2C();
        return true;
    case 0x10:
        fn_8019AA40(this, 0x6021, true);
        return true;
    case 0x1A:
        field_0x2A1 = true;
        return true;
    }
    return false;
}

float GunBigfoot::fn_8019B4E8() const {
    return m_setData.weaponType <= 0 ? 18.0f : 30.0f;
}

int GunBigfoot::fn_8017E14C() const {
    return field_0x2A0 ? 4 : 0;
}

int GunBigfoot::fn_8017EE98() {
    return 2;
}

int GunBigfoot::fn_8019B4C8() {
    return 3;
}

int GunBigfoot::fn_8018019C() const {
    return fn_8017B6F8() == 4 ? 5 : 0;
}

int GunBigfoot::fn_8017FA78() {
    return 7;
}

int GunBigfoot::fn_8019B4D0() const {
    return field_0x2A0 ? 10 : 9;
}

int GunBigfoot::fn_80180C58() const {
    return field_0x2A0 ? 10 : 11;
}

void GunBigfoot::fn_801A8020(AttackCallbackParam *param) {
    EnemyStatusCommon::fn_801A8020(param);
}

int GunBigfoot::fn_80191A58() {
    int id = 0x56;
    if (m_setData.weaponType <= 0) {
        id = 0x55;
    }
    return id;
}

GunBigfootTask::GunBigfootTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : EnemyTemplate<GunBigfoot, GunBigfootAI>(parent, owner) {
    m_enemy = this;
    m_name = s_name;
}

GunBigfootTask::~GunBigfootTask() {}

} // namespace GunBigfoot

/* Label callback of the AppearType, WeaponType and OffsetPos_Y entries: the labels of the two
 * types (recording the appear type), the entry's own name for OffsetPos_Y with the DROP appear
 * type, and "MoveWidth" for it with the two hovering types. */
extern "C" const char *fn_80287014(UnkParamCursor_800CBC20 *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 7:
        // m_value indexes the labels unchecked: it assumes the editor keeps the value in range.
        s_appearType = cursor->m_value;
        return GunBigfoot::s_appearTypeLabels[cursor->m_value];
    case 8:
        return GunBigfoot::s_weaponTypeLabels[cursor->m_value];
    case 9:
        if (s_appearType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        if (s_appearType == 1 || s_appearType == 4) {
            return "MoveWidth";
        }
        break;
    }
    return "";
}

extern "C" void fn_80286FB4() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(RESOURCE_GUN_BIGFOOT,
                        new ResourceOneFile("enemy/GunBigfootData.one", false));
}

extern "C" void fn_80286F8C() {
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_GUN_BIGFOOT);
}

void GunBigfoot::GunBigfootTask::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new GunBigfootTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), owner);
}

bool GunBigfoot::GunBigfoot::fn_801A84AC() {
    return false;
}
