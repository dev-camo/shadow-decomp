/* EggPierrot, the EGG_PIERROT enemy: the enemy part, its ball, its bombs and its gadget task
 * (class names from RTTI); original filename unknown. Functions are defined in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/EggPierrot.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CommonBomb.h"
#include "Game/EnemyCharInfo.h"
#include "Game/EnemyTarget.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/SharedConstants.h"
#include "Game/Target.h"
#include "Game/ThrowBomb.h"
#include "Game/EnemyRender.h"
#include "Game/UnkEnemyParaData_8017B8E4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_801A1FA0.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040C908.h"
#include "Game/fn_8040CAB4.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/bind.hpp"
#include "rw/rwcore.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

extern "C" {
const char *fn_80289928(UnkParamCursor_800CBC20 *cursor);
void fn_80289818();
void fn_802897E8();
}

namespace EggPierrot {

const UnkEnemyParaEntry_800C9178 lbl_805F83E8[1] = {
    {1, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F83F0[1] = {
    {6, -1, -1, 5, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F83F8[1] = {
    {2, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804F8E70[2] = {
    {3, -1, -1, 30, 2},
    {5, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8400[1] = {
    {4, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8408[1] = {
    {7, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F8410[1] = {
    {4, -1, -1, 0, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804F8E80[7] = {
    {lbl_805F83E8, 1, -3}, {lbl_805F83F0, 1, -3}, {lbl_805F83F8, 1, -3}, {lbl_804F8E70, 2, -3},
    {lbl_805F8400, 1, -3}, {lbl_805F8408, 1, -3}, {lbl_805F8410, 1, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F8418 = {lbl_804F8E80, 7};

/* The resource file variant fn_80289818 registered (-1 before the first registration and after
 * fn_802897E8): 0 pierro, 1 horror, 2 busou. It indexes the sound tables below. */
static int s_variant = -1;

/* The frames of the enemy's display model that hold the three bombs. */
static unsigned int s_bombFrames[3] = {3000, 4000, 5000};

const char *EggPierrotTask::s_name = "EggPierrot";

static const char *s_appearTypeLabels[2] = {
    "AppearType : WANDER",
    "AppearType : OFFSET",
};

static GadgetParamInfo s_paramInfo[] = {
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_80289928, 0},
    {1, "NOT_USE", 0, 0, 0, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {4, "BakudanTime", 0, 0, 0, 5.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "OffsetPos_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80289928, 0},
    {4, "OffsetPos_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80289928, 0},
    {4, "OffsetPos_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80289928, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

GadgetTypeInfo lbl_80550810 = {
    "EGG_PIERROT", fn_80289818, fn_802897E8, EggPierrotTask::Create, 0, 0, 0x78, 2, 0, 5,
    s_paramInfo,
};

BakudanManager::BakudanManager(EggPierrot *owner) : m_owner(owner) {
    m_state = 0;
}

// Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T> out of
// line and emits this destructor at its definition; with the stock GC/2.7 compiler and -inline
// noauto that needs auto_inline here. A tooling constraint, not a claim about the original source;
// revisit if a destructor called from checked_delete turns out to be inlined in the original.
#pragma auto_inline on
BakudanManager::~BakudanManager() {
    field_0x20.fn_801D455C();
    m_owner = 0;
    fn_8028C42C();
}
#pragma auto_inline reset

void BakudanManager::fn_8028C5D8() {
    fn_8028C010();
    switch (m_state) {
    case 0:
        fn_8028C284();
        m_state = 1;
        break;
    case 1:
        fn_8028C284();
        break;
    case 2: {
        if (boost::shared_ptr<ThrowBomb> bomb = m_bombs[2].lock()) {
            Unk801A4430 *frames = m_owner->fn_8017CC74();
            if (frames != 0 && frames->fn_801A46E4(s_bombFrames[2]) != 0) {
                Fn8040Vector3 start(fn_800496F8(*frames->fn_801A46E4(s_bombFrames[2])));
                Fn8040Vector3 toTarget(fn_8040CD74(m_owner->m_control->fn_8017C3C8(), &start));
                // Throws only when the target lies ahead: the dot product of the (unnormalized)
                // offset to it and the enemy's facing must exceed 0.5.
                if (fn_8040CF90(toTarget, fn_8040D0AC(Fn8040Vector3(0.0f, 0.0f, -1.0f),
                                                      fn_8017C684(m_owner)->y)) > 0.5f) {
                    float distance = fn_8040CF50(toTarget);
                    if (distance < 100.0f) {
                        distance = 100.0f;
                    }
                    Fn8040Vector3 velocity(0.0f, distance, -distance);
                    float yaw = fn_8017C684(m_owner)->y;
                    velocity =
                        fn_8040D0AC(velocity, yaw + DegreesToRadians(fn_8040EC80(-10.0f, 10.0f)));
                    velocity = fn_8040D118(velocity, DegreesToRadians(fn_8040EC80(-5.0f, 5.0f)));
                    UnkParams_80145B58 params(start, velocity, m_owner->m_setData.bakudanTime,
                                              false);
                    bomb->fn_8020BFBC(&params);
                    m_bombs[2].reset();
                    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6037, &start, 0,
                                true);
                }
            }
        }
        m_state = 0;
        break;
    }
    case 3:
        fn_8028C100();
        break;
    case 4:
        /* Nothing in this file or EggPierrotAI stores 4, but the original switch tests for it. */
        break;
    }
}

void BakudanManager::fn_8028C4E8() {
    for (int i = 0; i < 3; i++) {
        boost::weak_ptr<ThrowBomb> &slot = m_bombs[i];
        if (slot.expired()) {
            slot = fn_80209908(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), 1);
            if (boost::shared_ptr<ThrowBomb> bomb = slot.lock()) {
                bomb->fn_8020BF94(0.0f);
            }
        }
    }
    fn_8028C010();
}

void BakudanManager::fn_8028C42C() {
    for (int i = 0; i < 3; i++) {
        if (boost::shared_ptr<ThrowBomb> bomb = m_bombs[i].lock()) {
            bomb->fn_8020BF9C();
            m_bombs[i].reset();
        }
    }
    if (field_0x20.field_0x0 != 0) {
        field_0x20.fn_801D455C();
    }
}

void BakudanManager::fn_8028C284() {
    for (int i = 0; i < 3; i++) {
        if (boost::shared_ptr<ThrowBomb> bomb = m_bombs[i].lock()) {
            float alpha = bomb->fn_8020BF8C() + fn_8017C3B0(m_owner);
            if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            bomb->fn_8020BF94(alpha);
        } else {
            m_bombs[i] = fn_80209908(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), 1);
            if (boost::shared_ptr<ThrowBomb> created = m_bombs[i].lock()) {
                created->fn_8020BF94(0.0f);
            }
        }
    }
    if (field_0x20.field_0x0 == 0) {
        field_0x20 = fn_8019A908(m_owner, 0x6047, true);
    }
}

void BakudanManager::fn_8028C100() {
    for (int i = 0; i < 3; i++) {
        if (boost::shared_ptr<ThrowBomb> bomb = m_bombs[i].lock()) {
            float alpha = bomb->fn_8020BF8C() - fn_8017C3B0(m_owner);
            if (alpha < 0.0f) {
                bomb->fn_8020BF9C();
                m_bombs[i].reset();
            } else {
                bomb->fn_8020BF94(alpha);
            }
        }
    }
    if (field_0x20.field_0x0 != 0) {
        field_0x20.fn_801D455C();
    }
}

void BakudanManager::fn_8028C010() {
    for (int i = 0; i < 3; i++) {
        if (boost::shared_ptr<ThrowBomb> bomb = m_bombs[i].lock()) {
            Unk801A4430 *frames = m_owner->fn_8017CC74();
            if (frames != 0 && frames->fn_801A46E4(s_bombFrames[i]) != 0) {
                bomb->fn_8020C194(frames->fn_801A46E4(s_bombFrames[i]));
            }
        }
    }
}

void PierrotBall::fn_8028C00C(AttackCallbackParam &param) {}

/* Not matching: for the probe, the original loads field_0x2C into f31 before the calls to
 * fn_8017C690 and UnkWorld_80021B08's Instance() and saves f31 in the frame (16 bytes more);
 * this build loads it after them. */
PierrotBall::PierrotBall(EggPierrot *owner)
    : m_owner(owner), field_0x4(0.0f, 0.0f, 0.0f), field_0x2C(12.0f), field_0x38(1.0f) {
    field_0x34 = 0;
    field_0x28 = 6.0f;
    field_0x58.Clear();
    fn_8040E970(&field_0x4);

    field_0x18 = fn_800C7EA8(WorldSingleton::Instance(), *fn_8017C690(m_owner), field_0x2C,
                             g_unk_805F56D0[0], 4, 0,
                             boost::weak_ptr<CharInfo>(fn_8017D014(m_owner)), lbl_805E07A0);
    if (field_0x18) {
        boost::weak_ptr<CharaColliAttack> attackRef =
            fn_800C4374(WorldSingleton::Instance(), field_0x18);
        if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
            attack->fn_80054DD0(1, 1.0f, 1,
                                AttackCallback(boost::bind(&PierrotBall::fn_8028AF94, this, _1)),
                                AttackCallback(boost::bind(&PierrotBall::fn_8028C00C, this, _1)));
            attack->fn_80096B64(1,
                                AttackCallback(boost::bind(&PierrotBall::fn_8028AF14, this, _1)));
        }
    }
    m_model.fn_801A3CA4(m_owner->m_resourceKey, 2, 0);
    fn_8028AE94(*fn_8017C690(m_owner), *fn_8017C684(m_owner));
    field_0x10 = fn_801E7128(boost::weak_ptr<CharInfo>(fn_8017D014(m_owner)), 0x40800);
}

// Matching workaround: auto_inline around this destructor, as for BakudanManager's.
#pragma auto_inline on
PierrotBall::~PierrotBall() {
    if (field_0x18) {
        fn_800C78B0(WorldSingleton::Instance(), &field_0x18);
    }
    field_0x3C.fn_801D455C();
}
#pragma auto_inline reset

void PierrotBall::fn_8028B364() {
    fn_8028B0C8();
    Fn8040Vector3 center(*fn_8017C690(m_owner) + Fn8040Vector3(0.0f, field_0x2C, 0.0f));
    switch (field_0x34) {
    case 0:
        field_0x10->SetFlags(1);
        // fall through
    case 1: {
        Fn8040Vector3 velocity(*fn_80181F0C(m_owner));
        if (!fn_8000A950(fn_8017C3B0(m_owner))) {
            fn_8040CE38(&velocity, 1.0f / fn_8017C3B0(m_owner));
            if (fn_8040CF2C(velocity) > 1.0f) {
                if (field_0x28 <= 2.0f) {
                    if (field_0x3C.field_0x0 == 0 || field_0x3C.field_0x4 != 0x604B) {
                        field_0x3C.fn_801D455C();
                        field_0x3C = fn_8019A908(m_owner, 0x604B, true);
                    }
                } else if (field_0x3C.field_0x0 == 0) {
                    // s_variant is not checked here (the attack sound is): this relies on
                    // fn_80289818 having registered the variant; fn_802897E8 resets it to -1.
                    static const unsigned short s_rollSounds[3] = {0x6048, 0x6049, 0x604A};
                    field_0x3C = fn_8019A908(m_owner, s_rollSounds[s_variant], true);
                }
            } else if (field_0x3C.field_0x0 != 0) {
                field_0x3C.fn_801D455C();
            }
        }
        Fn8040Vector3 axis(lbl_805E07A0);
        float radius = field_0x2C;
        if (radius > 0.0f) {
            axis = fn_8040CFB8(Fn8040Vector3(0.0f, 1.0f, 0.0f), velocity) * 1.5f * (1.0f / radius);
        }
        Fn8040Vector4 current(fn_804102F4(&field_0x4, 2));
        Fn8040Vector4 spin(axis.x, axis.y, axis.z, 0.0f);
        float dt = fn_8017C3B0(m_owner);
        current += spin * current * 0.5f * dt;
        fn_8040C958(&current);
        field_0x4 = fn_80410204(current, 2);
        fn_8028AE94(center, field_0x4);
        break;
    }
    }
    if (field_0x18) {
        field_0x18->SetPosition(center);
        field_0x18->SetRotation(field_0x4);
        field_0x18->SetSize(field_0x2C, -2, 0.0f, 0.0f);
    }
    if (field_0x10) {
        fn_800CCE38(field_0x10.get(), center);
    }
    m_model.fn_801A39E0(m_owner->fn_80181038()->fn_802CD614());
}

void PierrotBall::fn_8028B268() {
    int vibration;
    int level = 2;
    if (field_0x28 < 2.0f) {
        level = 0;
    } else if (field_0x28 < 5.0f) {
        level = 1;
    }
    const Fn8040Vector3 &center = *fn_8017C690(m_owner) + Fn8040Vector3(0.0f, field_0x2C, 0.0f);
    fn_801DD0BC(&center, level, 3, 1.0f);
    fn_8000D8EC(UnkManager_80009548::Instance(), 0.5f, level == 2 ? 1 : 0, 0);
    vibration = 8;
    if (level == 2) {
        vibration = 7;
    }
    fn_8034DE08(vibration, fn_8017C690(m_owner), -2);
    fn_8019AA40(m_owner, 0x604F, true);
}

float PierrotBall::fn_8028B260() const {
    return field_0x2C;
}

void PierrotBall::fn_8028B204() {
    m_model.fn_801A3AA0();
    field_0x10->ClearFlags(1);
    field_0x18->UnkSlot2(-1);
}

void PierrotBall::fn_8028B1A8() {
    m_model.fn_801A3AFC();
    field_0x10->SetFlags(1);
    field_0x18->UnkSlot1(-1);
}

void PierrotBall::fn_8028B0C8() {
    float target;
    if (field_0x28 <= 0.0f) {
        target = 0.0f;
    } else if (field_0x28 <= 2.0f) {
        target = 4.0f;
    } else {
        target = 12.0f * (field_0x28 / 6.0f);
    }
    if (field_0x2C != target) {
        float step = 8.0f * field_0x38 * fn_8017C3B0(m_owner);
        float radius = field_0x2C;
        float next;
        if (target > radius) {
            next = radius + step;
            if (next > target) {
                next = target;
            }
        } else if (target < radius) {
            next = radius - step;
            if (next < target) {
                next = target;
            }
        } else {
            next = target;
        }
        field_0x2C = next;
    }
}

void PierrotBall::fn_8028AF94(AttackCallbackParam &param) {
    // The attack object is locked without a test: this relies on it living through the callback.
    boost::shared_ptr<CharInfo> attacker = param.field_0x0.lock()->m_owner.lock();
    if (attacker) {
        param.field_0x34 = fn_8040CD74(&param.field_0x18, &attacker->m_position);
    } else {
        param.field_0x34 = lbl_805E07A0;
    }
    if (m_owner->fn_801A8494()) {
        boost::shared_ptr<CharInfo> target = param.field_0x8.lock()->m_owner.lock();
        if (target && target->field_0x5C == 1) {
            param.field_0x30 = 1;
        }
    }
}

void PierrotBall::fn_8028AF14(AttackCallbackParam &param) {
    field_0x58.Set(0);
    param.field_0x54 = 1;
    field_0x38 += 0.5f;
    if ((field_0x28 -= param.field_0x50) < 0.0f) {
        field_0x58.Set(1);
        field_0x28 = 0.0f;
    }
}

void PierrotBall::fn_8028AE94(const Fn8040Vector3 &position, const UnkRotation3 &rotation) {
    Fn8040Matrix34 matrix;
    fn_8040C148(&matrix, &lbl_805E0720);
    fn_8040B59C(&matrix, position);
    fn_8040B848(&matrix, rotation.y);
    fn_8040B884(&matrix, rotation.x);
    fn_8040B80C(&matrix, rotation.z);
    fn_8028AD78(matrix);
}

void PierrotBall::fn_8028AD78(const Fn8040Matrix34 &matrix) {
    RwFrame *frame = m_model.fn_801A3704(3000);
    if (frame != 0) {
        RwMatrix transform;
        transform.right.x = matrix.values[0][0];
        transform.right.y = matrix.values[1][0];
        transform.right.z = matrix.values[2][0];
        transform.up.x = matrix.values[0][1];
        transform.up.y = matrix.values[1][1];
        transform.up.z = matrix.values[2][1];
        transform.at.x = matrix.values[0][2];
        transform.at.y = matrix.values[1][2];
        transform.at.z = matrix.values[2][2];
        transform.pos.x = matrix.values[0][3];
        transform.pos.y = matrix.values[1][3];
        transform.pos.z = matrix.values[2][3];
        transform.pad3 = 0;
        transform.pad2 = 0;
        transform.pad1 = 0;
        transform.flags = 0;
        fn_8047EBA0(&transform);
        fn_804876E8(frame, &transform, 0);
        float scale = field_0x2C / 12.0f;
        RwV3d scaling = {scale, scale, scale};
        fn_8048764C(frame, &scaling, 1);
        fn_8048722C(frame);
    }
}

EggPierrot::EggPierrot() : EnemyWalkerCommon(ENEMY_EGG_PIERROT) {
    m_enemy = this;
    fn_8019B4BC(&lbl_805F8418);
    field_0x2A4 = false;
    field_0x2A5 = false;
}

/* Matching workaround: auto_inline around this destructor. The original's EggPierrotTask destructor
 * calls EnemyTemplate's, which calls this one. With the stock GC/2.7 compiler and -inline noauto,
 * EggPierrotTask's expands EnemyTemplate's (61 words against 36) unless auto_inline is on here.
 * Defining this destructor inline gives the same code but moves it out of the original's function
 * order. A tooling constraint, not a claim about the original source; revisit if the original's
 * inline settings for this file are established. */
#pragma auto_inline on
EggPierrot::~EggPierrot() {
    if (m_bakudan.get() != 0) {
        m_bakudan.reset();
    }
}
#pragma auto_inline reset

void EggPierrot::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
}

void EggPierrot::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &m_setData, sizeof(m_setData));
    if (m_setData.appearType == 1) {
        fn_8017C690(this)->x += m_setData.offsetX;
        fn_8017C690(this)->y += m_setData.offsetY;
        fn_8017C690(this)->z += m_setData.offsetZ;
    }
}

void EggPierrot::fn_8017B718(unsigned char value) {
    EnemyStatusCommon::fn_8017B718(value);
    if (value) {
        if (m_ball) {
            m_ball->fn_8028B204();
        }
        if (m_bakudan) {
            m_bakudan->fn_8028C42C();
        }
    } else {
        if (m_ball) {
            m_ball->fn_8028B1A8();
        }
        if (m_bakudan) {
            m_bakudan->fn_8028C4E8();
        }
    }
}

void EggPierrot::fn_801A7FA0() {
    if (m_setData.appearType == 1 && !m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
        m_status->fn_8017B718(1);
        m_status->fn_8017B710(0);
    } else {
        m_status->fn_8017B718(0);
        m_status->fn_8017B710(1);
    }
}

void EggPierrot::fn_801919C0() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = m_resourceKey;
    unsigned int packId = resources->GetPackId(key, 7);
    unsigned int motionId = resources->GetMotionId(key, 8);
    static const Unk801A35ACEntry s_modelParts[1] = {
        {4, -1},
    };
    EnemyDispCommon::field_0x14 =
        fn_802CDB08(key, Unk801A35ACDescriptor(s_modelParts, 1), packId, motionId);
}

void EggPierrot::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    m_ball = boost::shared_ptr<PierrotBall>(new PierrotBall(this));
    m_bakudan = boost::shared_ptr<BakudanManager>(new BakudanManager(this));
    m_bakudan->fn_8028C4E8();
    fn_8040CE60(&field_0x2B8);
    field_0x2C4 = fn_8019AADC(this, &lbl_805E07A0, 1.0f);
    fn_8040CE60(&field_0x2D0);
    field_0x2DC = 0.0f;
}

void EggPierrot::fn_801A86A8(float dt) {
    EnemyStatusCommon::fn_801A86A8(dt);
    if (!m_ball && m_targets && m_targets->GetTarget(0) &&
        !m_targets->GetTarget(0)->TestFlags(0x800)) {
        m_targets->GetTarget(0)->SetFlagWord(m_targets->GetTarget(0)->GetFlags() | 0x800);
    }
}

void EggPierrot::fn_8019B3A4(float dt) {
    if (m_ball) {
        *fn_8017C690(this) += Fn8040Vector3(0.0f, 2.0f * m_ball->fn_8028B260(), 0.0f);
    }
    EnemyDispCommon::fn_8019B3A4(dt);
    if (m_ball) {
        SubtractVector(fn_8017C690(this), Fn8040Vector3(0.0f, 2.0f * m_ball->fn_8028B260(), 0.0f));
    }
}

void EggPierrot::fn_8019B3A8(float dt) {
    Fn8040Vector3 position(*fn_8017C690(this));
    if (m_ball) {
        *fn_8017C690(this) += Fn8040Vector3(0.0f, 2.0f * m_ball->fn_8028B260(), 0.0f);
    }
    EnemyWalkerCommon::fn_8019B3A8(dt);
    *fn_8017C690(this) = position;
    if (m_boundary.fn_801A6944(*m_control->fn_8017C3C8())) {
        field_0x2A4 = true;
    } else {
        field_0x2A4 = false;
    }
    if (m_bakudan.get() != 0) {
        m_bakudan->fn_8028C5D8();
    }
    if (m_ball.get() != 0) {
        m_ball->fn_8028B364();
        if (m_ball->field_0x2C <= 0.1f) {
            m_ball.reset();
        }
    }
}

void EggPierrot::fn_8019B408(EnemyMotionEventArg &event) {
    EnemyDispCommon::fn_8019B408(event);
    if (event.field_0x0 == 0x5000 && static_cast<const int *>(event.field_0x4)[0] == 2 &&
        field_0x2A5) {
        m_bakudan->SetState(2);
    }
}

bool EggPierrot::fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {
    if (EnemyDispCommon::fn_8019B40C(event)) {
        return true;
    }
    switch (event->field_0x0) {
    case 0xC:
        fn_8034DE08(10, fn_8017C690(this), -2);
        if (s_variant != -1) {
            static const unsigned short s_attackSounds[3] = {0x6056, 0x6057, 0x6058};
            fn_8019AA40(this, s_attackSounds[s_variant], true);
        }
        return true;
    case 0xB:
        if (!m_ball) {
            fn_8019AA40(this, 0x605C, true);
            fn_8017CA2C();
        }
        return true;
    }
    return true;
}

float EggPierrot::fn_8019B4E8() const {
    return 4.0f;
}

int EggPierrot::fn_8017E14C() const {
    return fn_8018019C();
}

int EggPierrot::fn_8017EE98() {
    return 1;
}

int EggPierrot::fn_8019B4C8() {
    return 3;
}

int EggPierrot::fn_8018019C() const {
    return fn_80289CA4() ? 4 : 0;
}

int EggPierrot::fn_8017FA78() {
    return field_0x2A4 ? 2 : 0;
}

int EggPierrot::fn_8019B4D0() const {
    return 5;
}

int EggPierrot::fn_80180C58() const {
    return 6;
}

void EggPierrot::fn_801A8020(AttackCallbackParam *param) {
    EnemyStatusCommon::fn_801A8020(param);
}

int EggPierrot::fn_80191A58() {
    return fn_801A2030() ? 0x6C : 0x66;
}

void EggPierrot::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    fn_80289D08();
    if (m_ball.get() != 0) {
        m_ball->fn_8028B268();
        m_ball.reset();
    }
}

void EggPierrot::fn_80289D08() {
    m_bakudan->SetState(3);
}

void EggPierrot::fn_80289CD4() {
    m_bakudan->SetState(0);
}

bool EggPierrot::fn_80289CA4() const {
    if (m_ball.get() != 0 && m_ball->field_0x28 <= 2.0f) {
        return true;
    }
    return false;
}

EggPierrotTask::EggPierrotTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : EnemyTemplate<EggPierrot, EggPierrotAI>(parent, owner) {
    m_enemy = this;
    m_name = s_name;
}

EggPierrotTask::~EggPierrotTask() {}

} // namespace EggPierrot

/* Label callback of the AppearType and OffsetPos entries: the label of the appear type (recording
 * it), and the entry's own name for the three offsets with the OFFSET appear type (1). */
extern "C" const char *fn_80289928(UnkParamCursor_800CBC20 *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 7:
        // m_value indexes the labels unchecked: it assumes the editor keeps the value in range.
        s_appearType = cursor->m_value;
        return EggPierrot::s_appearTypeLabels[cursor->m_value];
    case 10:
    case 11:
    case 12:
        if (s_appearType == 1) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    }
    return "";
}

/* Registers the resource file of the stage's variant (stages 300 and 301: horror; 501 and 602:
 * busou; others: pierro) and records the variant for the sound tables. */
/* Not matching: the three resource file names are at .rodata+0x438, +0x458 and +0x478 in this
 * build against +0x4F8, +0x518 and +0x538 in the original, so three addi offsets differ; the
 * shorter .rodata is described in configure.py. */
extern "C" void fn_80289818() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    switch (lbl_8057D6A0.field_0xA8.field_0x0) {
    case 300:
    case 301:
        EggPierrot::s_variant = 1;
        resources->Register(RESOURCE_EGG_PIERROT,
                            new ResourceOneFile("enemy/EggPierrotData_horror.one", false));
        break;
    case 501:
    case 602:
        EggPierrot::s_variant = 2;
        resources->Register(RESOURCE_EGG_PIERROT,
                            new ResourceOneFile("enemy/EggPierrotData_busou.one", false));
        break;
    default:
        EggPierrot::s_variant = 0;
        resources->Register(RESOURCE_EGG_PIERROT,
                            new ResourceOneFile("enemy/EggPierrotData_pierro.one", false));
        break;
    }
}

extern "C" void fn_802897E8() {
    EggPierrot::s_variant = -1;
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_EGG_PIERROT);
}

void EggPierrot::EggPierrotTask::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new EggPierrotTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), owner);
}
