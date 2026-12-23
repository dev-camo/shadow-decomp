/* BkChaos, the BK_CHAOS enemy (class names from RTTI); original filename unknown. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The chibis' command handler and attack callbacks are boost::function objects built with
 * boost::bind(&BkChibiChaos::method, this, _1); their managers, invokers and copy functions come
 * from the boost headers. */
/* Matching workaround: CharaColliBaseCharInfo.h and TNumEdit.h are included only for the RTTI
 * records that their never-called stand-in functions emit (see the notes there); no code in this
 * file uses them. CharaColliBaseCharInfo.h comes first, in the order their names appear in the
 * unit's .rodata (USA (GUPE8P) 0x804FD518: CharaColliBase, then TNumEdit). Revisit when the
 * original inline functions or their real callers are recovered. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/TNumEdit.h"
#include "Game/BkChaos.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/EffectElement.h"
#include "Game/AngleConversion.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyMotionEventArg.h"
#include "Game/EnemyVacuumObject.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MinMax.h"
#include "Game/PlayerCommands.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkRegistry_8010A458.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/EnemyRender.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/Target.h"
#include "Game/UnkCylinder_80034854.h"
#include "Game/UnkSphere_80035CEC.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8012773C.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8041116C_matrix_stack.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

#include <cstdio>

namespace BkChaos {

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). */
const UnkEnemyParaEntry_800C9178 lbl_805F88C0[1] = {
    {3, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F88C8[1] = {
    {3, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F88D0[1] = {
    {2, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F88D8[1] = {
    {1, -1, -1, 10, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804FD558[4] = {
    {lbl_805F88C0, 1, -3},
    {lbl_805F88C8, 1, -3},
    {lbl_805F88D0, 1, -3},
    {lbl_805F88D8, 1, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F88E0 = {lbl_804FD558, 4};

/* Scales field_0x2A4 into the distance within which fn_802AFC0C picks AttackRolling (name
 * inferred). Built at startup by the unit's static initializer. */
static UnkStartupFloat_800E2570 s_rollingRange(50.0f);

/* Removes the chibi from its owner's list. */
BkChibiChaos::~BkChibiChaos() {
    m_owner->field_0x2C0.remove(this);
}

Fn8040Vector3 BkChibiChaos::fn_802B1D20() {
    Fn8040Vector3 position(fn_8040EC80(10.0f, fn_8018346C(m_owner)), 0.0f, 0.0f);
    position = fn_8040D0AC(position, fn_8040EC80(0.0f, 2.0f * lbl_805FAD38));
    position.x += m_owner->Enemy::field_0x48.x;
    position.y = fn_8040EC80(m_owner->field_0x268, m_owner->field_0x26C);
    position.z += m_owner->Enemy::field_0x48.z;
    return position;
}

void BkChibiChaos::fn_802B1C94() {
    field_0xC->m_position = fn_802B1D20();
    Fn8040Vector2 angles = fn_8040F760(field_0xC->m_position - *fn_80198BD8(m_owner));
    field_0xC->m_rotation.x = angles.x;
    field_0xC->m_rotation.y = angles.y;
}

/* The chibi's model parts: the part index and its parent frame id (-1 for none). */
const Unk801A35ACEntry lbl_804FD578[3] = {
    {9, -1},
    {10, 2000},
    {6, 2000},
};

/* Creates the character info (type 0xA3) with fn_802B1178 as its command handler at the owner's
 * position, the model (resource key 0x11), and, with the collision data 0xD of that key, the
 * collision probe with fn_802B1418 and fn_802B2D3C as the attack callbacks and fn_802B1320 as
 * the hit callback, then the target, and adds itself to the owner's list. With the owner's
 * shape type CHIBI it starts in state 0 at a random point around the owner (fn_802B1C94); with
 * OYA it starts joined to the owner (state 3, hidden, collision and target off). */
BkChibiChaos::BkChibiChaos(BkChaos *owner) : m_owner(owner), field_0x2C(0) {
    field_0xC = fn_801A0030(0xA3);
    field_0xC->fn_8019FD64(CharCommandHandler(boost::bind(&BkChibiChaos::fn_802B1178, this, _1)));
    /* Matching workaround: using .get()-> loads m_owner before field_0xC for the
     * Fn8040Vector3::operator= call, matching the original order. Measured ordinary forms
     * (field_0xC->m_position, const Fn8040Vector3 &pos, const Fn8040Vector3 *pos,
     * BkChaos *parent = m_owner, Fn8040Vector3 pos, and owner->Enemy::field_0x48) all load
     * field_0xC first or copy through a temporary. Revisit if boost::shared_ptr::operator-> or an
     * original position accessor produces that load order directly. */
    field_0xC.get()->m_position = m_owner->Enemy::field_0x48;
    field_0x1C = fn_802CD8E4(RESOURCE_BK_CHAOS, Unk801A35ACDescriptor(lbl_804FD578, 3));
    if (field_0x1C) {
        field_0x1C->fn_802CD768(field_0xC->m_position, field_0xC->m_rotation);
        field_0x1C->fn_802CD7E8();
    }
    void *collision = fn_8019A890(RESOURCE_BK_CHAOS, 0xD);
    if (field_0x1C && field_0xC && collision != 0) {
        field_0x14 = fn_800C81F4(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(field_0xC),
                                 collision, 5, 0);
        field_0x14->SetField0x2C(1);

        boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attackWeak =
            fn_800C4374(WorldSingleton::Instance(), field_0x14);
        if (boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
                attackWeak.lock()) {
            attack->fn_80054DD0(1, 1.0f, 1,
                                AttackCallback(boost::bind(&BkChibiChaos::fn_802B1418, this, _1)),
                                AttackCallback(boost::bind(&BkChibiChaos::fn_802B2D3C, this, _1)));
            attack->fn_80096B64(1,
                                AttackCallback(boost::bind(&BkChibiChaos::fn_802B1320, this, _1)));
        }
    }
    field_0x24 = fn_801E7128(boost::weak_ptr<CharInfo>(field_0xC), 0x20C80);
    m_owner->field_0x2C0.push_back(this);
    if (m_owner->m_setData.shapeType == 0) {
        field_0x0 = 0;
        fn_802B1C94();
        field_0x30 = Fn8040Vector3(fn_8040EC80(10.0f, fn_8018346C(m_owner)), 0.0f, 0.0f);
        field_0x30 = fn_8040D0AC(field_0x30, fn_8040EC80(0.0f, 2.0f * lbl_805FAD38));
        field_0x30.y = fn_8040EC80(m_owner->field_0x268, m_owner->field_0x26C);
        field_0x14->UnkSlot1(-1);
        field_0x24->SetFlags(1);
        field_0x1C->fn_802CD5F0();
    } else {
        field_0x0 = 3;
        field_0x14->UnkSlot2(-1);
        field_0x24->ClearFlags(1);
        field_0x1C->fn_802CD5CC();
        m_owner->field_0x2CC++;
    }
}

/* The chibi's update (behaviour inferred). Bit 2 of field_0x2C (a vacuum took it) deletes it.
 * State 0 drifts around the owner near field_0x30, kept apart from the other chibis, within
 * fn_8018346C of the owner and between its two heights; bit 1 of field_0x2C (set by
 * BkChaos::fn_802AFA44) moves it to state 1. State 1 flies to the owner's frame 0x1773 within
 * the set data's CombineTime; on arrival the chibi is hidden, its collision and target are
 * turned off, the owner counts it in field_0x2CC and it waits in state 3. In state 3 bit 0
 * (BkChaos::fn_802AF8E0) releases it at frame 0x1773 towards a new point (state 2), from which
 * it slows into state 0 near that point. State 4 (hit) ends it with effect 0x2D0. */
void BkChibiChaos::fn_802B14A4(float dt) {
    if (field_0x2C & 4) {
        delete this;
        return;
    }
    switch (field_0x0) {
    case 0: {
        float turn = dt * DegreesToRadians(0.5f);
        field_0x30 = fn_8040D0AC(field_0x30, fn_8040EC80(-turn, turn));
        field_0x30.y =
            0.8f * field_0x30.y + 0.2f * fn_8040EC80(m_owner->field_0x268, m_owner->field_0x26C);
        Fn8040Vector3 target(m_owner->Enemy::field_0x48);
        target.x += field_0x30.x;
        target.y = field_0x30.y;
        target.z += field_0x30.z;
        field_0xC->field_0x24 = target - field_0xC->m_position;
        field_0xC->field_0x24 *= fn_8040EC80(0.0f, 1.0f);
        for (std::list<BkChibiChaos *>::iterator it = m_owner->field_0x2C0.begin();
             it != m_owner->field_0x2C0.end();) {
            BkChibiChaos *other = *it++;
            if (other == this) {
                continue;
            }
            Fn8040Vector3 offset(field_0xC->m_position - other->field_0xC->m_position);
            float distance = fn_8040CF50(offset);
            if (distance > 0.1f && distance < 50.0f) {
                AddVector(&field_0xC->field_0x24, fn_8040CEE8(offset) * 10.0f / distance);
            }
        }
        fn_804103E8(&field_0xC->m_position, &field_0xC->field_0x18, &field_0xC->field_0x24, 0.1f,
                    dt);
        Fn8040Vector2 angles = fn_8040F760(field_0xC->field_0x18);
        field_0xC->m_rotation.x = fn_8040F314(field_0xC->m_rotation.x, angles.x, 0.1f);
        field_0xC->m_rotation.y = fn_8040F314(field_0xC->m_rotation.y, angles.y, 0.1f);
        Fn8040Vector3 fromOwner(field_0xC->m_position - m_owner->Enemy::field_0x48);
        fromOwner.y = 0.0f;
        if (fn_8040CF50(fromOwner) > fn_8018346C(m_owner)) {
            Fn8040Vector3 position(fn_8040CEE8(fromOwner) * fn_8018346C(m_owner) +
                                   m_owner->Enemy::field_0x48);
            field_0xC->m_position.x = position.x;
            field_0xC->m_position.z = position.z;
        }
        if (field_0xC->m_position.y < m_owner->field_0x268) {
            field_0xC->m_position.y = m_owner->field_0x268;
            field_0xC->field_0x18.y = 0.0f;
        }
        if (m_owner->field_0x26C < field_0xC->m_position.y) {
            field_0xC->m_position.y = m_owner->field_0x26C;
            field_0xC->field_0x18.y = 0.0f;
        }
        if (field_0x2C & 2) {
            field_0x0 = 1;
        }
        break;
    }
    case 1: {
        Fn8040Vector3 toOwner(m_owner->fn_802AF888() - field_0xC->m_position);
        Fn8040Vector3 velocity(fn_8040CEE8(toOwner) * fn_8018346C(m_owner) /
                               m_owner->m_setData.combineTime);
        field_0xC->field_0x18 = velocity;
        fn_804103E8(&field_0xC->m_position, &field_0xC->field_0x18, &lbl_805E07A0, 0.1f, dt);
        Fn8040Vector2 angles = fn_8040F760(field_0xC->field_0x18);
        field_0xC->m_rotation.x = fn_8040F314(field_0xC->m_rotation.x, angles.x, 0.1f);
        field_0xC->m_rotation.y = fn_8040F314(field_0xC->m_rotation.y, angles.y, 0.1f);
        if (fn_8040CF50(toOwner) < dt * fn_8040CF50(velocity)) {
            field_0x14->UnkSlot2(-1);
            field_0x24->ClearFlags(1);
            field_0x1C->fn_802CD5CC();
            field_0x0 = 3;
            m_owner->field_0x2CC++;
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x606E,
                        &field_0xC->m_position, 0, 1);
        }
        break;
    }
    case 2: {
        Fn8040Vector3 toPoint(field_0x30 - field_0xC->m_position);
        float distance = fn_8040CF50(toPoint);
        if (distance > 0.01f) {
            float speed = distance / 0.9f;
            float combineTime = m_owner->m_setData.combineTime;
            speed = Min(speed, fn_8018346C(m_owner) / combineTime);
            Fn8040Vector3 velocity(toPoint * speed / distance);
            if (!fn_8000B044(dt)) {
                field_0xC->field_0x24 = (velocity - field_0xC->field_0x18) / dt;
            } else {
                fn_8040CE60(&field_0xC->field_0x24);
            }
        } else {
            fn_8040CE60(&field_0xC->field_0x24);
        }
        fn_804103E8(&field_0xC->m_position, &field_0xC->field_0x18, &field_0xC->field_0x24, 0.1f,
                    dt);
        Fn8040Vector2 angles = fn_8040F760(field_0xC->field_0x18);
        field_0xC->m_rotation.x = fn_8040F314(field_0xC->m_rotation.x, angles.x, 0.1f);
        field_0xC->m_rotation.y = fn_8040F314(field_0xC->m_rotation.y, angles.y, 0.1f);
        if (distance < 5.0f) {
            field_0x0 = 1;
        }
        break;
    }
    case 3:
        if (field_0x2C & 1) {
            field_0x2C &= ~1;
            field_0x14->UnkSlot1(-1);
            field_0x24->SetFlags(1);
            field_0x1C->fn_802CD5F0();
            m_owner->field_0x2CC--;
            field_0xC->m_position = m_owner->fn_802AF888();
            field_0x30 = fn_802B1D20();
            field_0x0 = 2;
            break;
        }
        return;
    case 4:
        fn_801A1F1C(&field_0xC->m_position, 0x2D0);
        delete this;
        return;
    }
    field_0x1C->fn_802CD638(m_owner->field_0xEC);
    field_0x1C->fn_802CD768(field_0xC->m_position, field_0xC->m_rotation);
    field_0x1C->fn_802CD7E8();
    fn_800CCE38(field_0x24.get(), field_0xC->m_position);
}

/* Stores the hit position relative to the attacker's position in field_0x34. */
void BkChibiChaos::fn_802B1418(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> attacker = param.field_0x0.lock()->m_owner.lock();
    param.field_0x34 = param.field_0x18 - attacker->m_position;
}

/* A hit with damage (field_0x50 above zero) counts the chibi as taken (the owner's field_0x2D0),
 * damages the owner through fn_802AFD80 and sets the chibi's state to 4; field_0x54 gets 1 for
 * such a hit, 8 otherwise. */
void BkChibiChaos::fn_802B1320(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    if (param.field_0x50 > 0.0f) {
        param.field_0x54 = 1;
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
            param.field_0x0.lock();
        if (attack.get() != 0) {
            boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock();
            m_owner->field_0x2D0++;
            m_owner->fn_802AFD80(attacker);
            m_owner->fn_802AFA44();
        }
        field_0x0 = 4;
    } else {
        param.field_0x54 = 8;
    }
}

/* For a vacuum command (0x14) the model, when there is one, is pulled in by an
 * EnemyVacuumObject, the vacuum's owner damages the BkChaos through fn_802AFD80, and bit 2 of
 * field_0x2C is set. Other commands get a weak pointer to the chibi's character info (the
 * command's fn_801D9CFC); one still not received after that is marked received and reported. */
void BkChibiChaos::fn_802B1178(CharCommand &command) {
    switch (command.m_type) {
    case 0x14: {
        VacuumCommand &vacuum = static_cast<VacuumCommand &>(command);
        if (field_0x1C.get() != 0) {
            fn_8028CFC4(&vacuum, field_0x1C, &field_0xC->m_position, &field_0xC->m_rotation, true);
            boost::shared_ptr<CharInfo> attacker = fn_801DADFC(&vacuum).lock();
            m_owner->fn_802AFD80(attacker);
            m_owner->fn_802AFA44();
            field_0x2C |= 4;
        }
        command.m_flags |= 2;
        break;
    }
    }
    if (!(command.m_flags & 2)) {
        command.fn_801D9CFC(boost::weak_ptr<CharInfo>(field_0xC));
    }
    if (!(command.m_flags & 2)) {
        command.m_flags |= 2;
        printf("Command isn't Received ! : (%d)%s\n", command.m_type, command.fn_801D9CA8());
    }
}

/* Motion callback of model frame 0x1773 (registered by fn_801919C0 with &field_0x2A4): scales
 * the current matrix by the size factor. */
static void fn_802B112C(_stMtnCallbackParam *data) {
    float size = *static_cast<float *>(data->argument);
    Fn8040Vector3 scale(size, size, size);
    MatrixStack *stack = lbl_805F13A8;
    fn_8040B790(&stack->matrices[stack->top], scale);
}

/* Motion callback of model frame 0xFA0 (registered with the motion control): moves the frame to
 * the translation of frame 0xBB8. */
static void fn_802B10C4(_stMtnCallbackParam *data) {
    MotionTransform *transform = fn_80415E70(static_cast<_stMtnPlayWork *>(data->argument), 0xBB8);
    Fn8040Vector3 translation;
    fn_804114D0(&translation, &transform->matrix);
    data->matrix->values[0][3] = translation.x;
    data->matrix->values[1][3] = translation.y;
    data->matrix->values[2][3] = translation.z;
}

/* Motion callback of the two eye frames 0x1776 and 0x1774 (behaviour inferred; registered with
 * the enemy). While the display's state is 1 the eye turns towards field_0x6C, within 40 degrees
 * left, 80 right and 60 up or down. The farther the target is beyond 50 times field_0x2A4, the
 * more the eye's scale along z grows (only while field_0x2FC counts down).
 *
 * Not matching: the floating-point registers of the ratio, yaw, pitch and target scale are
 * numbered differently, the eye index is compared with cmpwi where the original has cmplwi, and
 * the yaw is copied in a different order. */
static void fn_802B0DC8(_stMtnCallbackParam *data) {
    BkChaos *chaos = static_cast<BkChaos *>(data->argument);
    Fn8040Matrix34 node;
    fn_80016370(&node, data->matrix);
    float targetScale = 1.0f;
    float yaw = 0.0f;
    float pitch = 0.0f;
    Fn8040Vector3 offset(fn_8040CD74(&chaos->Enemy::field_0x6C, fn_8017C690(chaos)));
    float distance = fn_8040CF50(offset);
    float range = 50.0f * chaos->field_0x2A4;
    float ratio = 1.0f;
    if (distance > range) {
        ratio = distance / range;
    }
    int eyeIndex = data->nodeId != 0x1774 ? 1 : 0;
    if (chaos->fn_8017CC74()->fn_801A4494() == 1) {
        Fn8040Vector3 local(fn_8040B67C(fn_8040BEF8(&node), chaos->Enemy::field_0x6C));
        Fn8040Vector3 direction(fn_8040CEE8(local));
        Fn8040Vector2 angles = fn_8040F760(direction);
        yaw = angles.x;
        pitch = angles.y;
        float tilt = (1.0f - ratio) * (eyeIndex ? 0.0012f : -0.0012f);
        pitch += tilt;
        float limit = 60.0f * (lbl_805FAD38 / 180.0f);
        if (pitch > limit) {
            pitch = limit;
        } else if (pitch < -limit) {
            pitch = -limit;
        }
        if (yaw > 40.0f * (lbl_805FAD38 / 180.0f)) {
            yaw = 40.0f * (lbl_805FAD38 / 180.0f);
        } else if (yaw < -80.0f * (lbl_805FAD38 / 180.0f)) {
            yaw = -80.0f * (lbl_805FAD38 / 180.0f);
        }
        if (chaos->field_0x2FC > 0) {
            targetScale = ratio;
            chaos->field_0x2FC--;
        }
    }
    float turnStep = 10.0f * fn_8017C3B0(chaos);
    /* Moves the scale towards the target at six times ratio per unit of frame time, so the
     * time taken depends on the starting scale and the target. */
    float scaleStep = ratio / (1.0f / 6.0f) * fn_8017C3B0(chaos);
    chaos->field_0x2DC[eyeIndex].y = fn_8012773C(pitch, chaos->field_0x2DC[eyeIndex].y, turnStep);
    chaos->field_0x2DC[eyeIndex].x = fn_8012773C(yaw, chaos->field_0x2DC[eyeIndex].x, turnStep);
    chaos->field_0x2DC[eyeIndex].z = fn_8012773C(0.0f, chaos->field_0x2DC[eyeIndex].z, turnStep);
    float scale = chaos->field_0x2F4[eyeIndex];
    if (targetScale > scale) {
        scale += scaleStep;
        if (scale > targetScale) {
            scale = targetScale;
        }
    } else if (targetScale < scale) {
        scale -= scaleStep;
        if (scale < targetScale) {
            scale = targetScale;
        }
    } else {
        scale = targetScale;
    }
    chaos->field_0x2F4[eyeIndex] = scale;
    Fn8040Matrix34 turn;
    fn_8040B6F8(&turn);
    fn_8001E070(&turn, &chaos->field_0x2DC[eyeIndex], 1);
    fn_8040B720(&turn, 1.0f, 1.0f, chaos->field_0x2F4[eyeIndex]);
    fn_8040BAC4(&node, turn);
    fn_800163F4(data->matrix, &node);
}

/* Registers the body and chibi drop UV animations of the enemy's resources under their names. */
BkChaos::BkChaos() : EnemyFlyerCommon(ENEMY_BK_CHAOS), field_0x268(0.0f), field_0x26C(0.0f) {
    m_enemy = this;
    fn_8019B4BC(&lbl_805F88E0);
    field_0x2CC = 0;
    field_0x2D0 = 0;
    field_0x2D4 = 0.0f;
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    void *bodyAnimation = resources->GetData(m_resourceKey, 4);
    UnkRegistry_8010A458::Instance()->fn_801EB660(std::string("CHAOSBODY_UVA"), bodyAnimation);
    void *dropAnimation = resources->GetData(m_resourceKey, 6);
    UnkRegistry_8010A458::Instance()->fn_801EB660(std::string("CHIBIDROP_UVA"), dropAnimation);
    fn_8040E970(&field_0x2DC[0]);
    fn_8040E970(&field_0x2DC[1]);
    field_0x2F4[0] = 1.0f;
    field_0x2F4[1] = 1.0f;
    field_0x2FC = 0;
    field_0x300 = false;
}

/* Each chibi removes itself from field_0x2C0 when it is deleted.
 *
 * Not matching: the original calls EnemyFlyerCommon's destructor (USA (GUPE8P) 0x801905EC) out of
 * line, where ours expands it. Declaring that destructor out of line fixes this function but makes
 * BkWingSmallBase's destructor expand FlyerCommonBase's; defining TEnemyCommonBase's destructor
 * in the class (its copy follows EnemyWalkerCommon's at 0x8018E8D4) fixes it too but adds weak
 * copies and type data to four matched files. */
BkChaos::~BkChaos() {
    if (!field_0x304.expired()) {
        field_0x304.lock()->RequestStop();
        field_0x304.reset();
    }
    field_0x30C.fn_801D455C();
    field_0x328.fn_801D455C();
    while (field_0x2C0.size() != 0) {
        delete field_0x2C0.front();
    }
    if (EnemyDispCommon::field_0x14) {
        _stMtnPlayWork *motion = EnemyDispCommon::field_0x14->fn_802CD420();
        if (motion != 0) {
            fn_80415808(motion, 0x1773, 0, 0);
            fn_80415808(motion, 0xFA0, 0, 0);
            fn_80415808(motion, 0x1776, 0, 0);
            fn_80415808(motion, 0x1774, 0, 0);
        }
    }
    UnkRegistry_8010A458::Instance()->fn_801EB550(std::string("CHIBIDROP_UVA"));
    UnkRegistry_8010A458::Instance()->fn_801EB550(std::string("CHAOSBODY_UVA"));
}

void BkChaos::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
}

/* Reads the set data, keeps the movement band (MoveHeight either side of the set height, raised
 * by MoveHeightOffset) and picks the starting shape: 2 when not a chibi, otherwise 0 with a
 * countdown of CombineStartTime, or 1 when that is not positive.
 *
 * Not matching: the original loads one set data field before copying the owner pointer
 * (mr); ours copies it first. */
void BkChaos::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &m_setData, sizeof(m_setData));
    float height = m_setData.moveHeight;
    float offset = m_setData.moveHeightOffset;
    float y = fn_8017C690(this)->y;
    field_0x26C = offset + (y + height);
    field_0x268 = offset + (y - height);
    if (m_setData.shapeType == 0) {
        if (m_setData.combineStartTime > 0.0f) {
            field_0x2D8 = 0;
            field_0x2D4 = m_setData.combineStartTime;
        } else {
            field_0x2D8 = 1;
        }
    } else {
        field_0x2D8 = 2;
    }
    field_0x2A4 = field_0x2CC / 5.0f;
}

void BkChaos::fn_801A7FA0() {
    m_status->fn_8017B718(0);
    m_status->fn_8017B710(1);
}

/* The model parts and the model resource indices. */
const Unk801A35ACEntry lbl_804FD6FC[3] = {
    {8, -1},
    {4, -1},
    {7, 0x1388},
};

/* Creates the model and registers the motion callbacks: the size scale (0x1773), the frame that
 * follows frame 0xBB8 (0xFA0) and the two eyes (0x1776 and 0x1774). */
void BkChaos::fn_801919C0() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = m_resourceKey;
    unsigned int resourceId = resources->GetPackId(key, 11);
    u32 resourceValue = resources->GetMotionId(key, 14);
    EnemyDispCommon::field_0x14 =
        fn_802CDB08(key, Unk801A35ACDescriptor(lbl_804FD6FC, 3), resourceId, resourceValue);
    _stMtnPlayWork *motion = EnemyDispCommon::field_0x14->fn_802CD420();
    if (motion != 0) {
        fn_80415808(motion, 0x1773, fn_802B112C, &field_0x2A4);
        fn_80415808(motion, 0xFA0, fn_802B10C4, motion);
        fn_80415808(motion, 0x1776, fn_802B0DC8, this);
        fn_80415808(motion, 0x1774, fn_802B0DC8, this);
    }
}

void BkChaos::fn_801A86A8(float dt) {
    EnemyStatusCommon::fn_801A86A8(dt);
    if (field_0x2A4 > 0.0f) {
        EnemyStatusCommon::field_0x8.fn_801A9540(0x1F40);
        EnemyStatusCommon::field_0x8.fn_801A95B4(15.0f * field_0x2A4);
    } else {
        EnemyStatusCommon::field_0x8.fn_801A9508(0x1F40);
    }
    switch (field_0x2D8) {
    case 0:
        if ((field_0x2D4 -= dt) < 0.0f) {
            fn_802AFA44();
        }
        break;
    case 1:
        if (field_0x30C.field_0x0 != 0) {
            field_0x30C.fn_801D455C();
        }
        break;
    case 2:
        if (field_0x30C.field_0x0 == 0) {
            field_0x30C = fn_8019A908(this, 0x6070, true);
        }
        break;
    }
}

/* Creates ChibiNum chibis; each one adds itself to field_0x2C0. */
void BkChaos::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    for (int i = 0; i < m_setData.chibiNum; i++) {
        new BkChibiChaos(this);
    }
}

/* The chibis are updated through a copy of the iterator, so a chibi may leave the list during its
 * own update. */
void BkChaos::fn_8019B3A8(float dt) {
    fn_802AF7D4();
    EnemyDispCommon::fn_8019B3A8(dt);
    if (field_0x2A4 > 0.2f) {
        if (field_0x304.expired()) {
            field_0x304 = fn_801A1E48(fn_8019448C(0x1F40), 0x2AB);
        }
    } else if (!field_0x304.expired()) {
        field_0x304.lock()->RequestStop();
        field_0x304.reset();
    }
    if (field_0x300) {
        field_0x300 = false;
        if (field_0x328.field_0x0 == 0) {
            field_0x328 = fn_8019A908(this, 0x6073, true);
        }
    } else {
        field_0x328.fn_801D455C();
    }
    field_0x2A8.Update();
    std::list<BkChibiChaos *>::iterator it = field_0x2C0.begin();
    while (it != field_0x2C0.end()) {
        (*it++)->fn_802B14A4(dt);
    }
}

/* Motion event 0xD000 starts an attack while field_0x2A4 is positive, centred between model
 * frames 0x177A and 0x1784: payload word 1 selects a sphere (1, which also adds 2 to field_0x2FC)
 * or an upright cylinder (0), both sized by field_0x2A4.
 *
 * Not matching: the original builds each shape as a temporary inside the call, after the owner
 * conversion, and copies it into the by-value argument; ours stores the local before the call.
 * Such a temporary needs a constructor on UnkRangeShape_80037668, which would stop
 * EnemyAttack::CreateCollision from copying its range list from a static template. The
 * registers of this and the event payload are also swapped. */
void BkChaos::fn_8019B408(EnemyMotionEventArg &event) {
    EnemyDispCommon::fn_8019B408(event);
    if (field_0x2A4 > 0.0f && event.field_0x0 == 0xD000) {
        const int *data = static_cast<const int *>(event.field_0x4);
        Fn8040Vector3 first(fn_800496F8(*fn_8019448C(0x177A)));
        Fn8040Vector3 second(fn_800496F8(*fn_8019448C(0x1784)));
        Fn8040Vector3 center((first + second) * 0.5f);
        switch (data[1]) {
        case 1: {
            field_0x2FC += 2;
            UnkSphere_80035CEC sphere(lbl_805E07A0, 10.0f * (0.5f * field_0x2A4));
            UnkRangeShape_80037668 shape;
            shape.kind = 0;
            shape.data = &sphere;
            field_0x2A8.Request(EnemyAttackParams(data[1], 1, shape, fn_8017D014(this)), &center);
            break;
        }
        case 0: {
            field_0x300 = true;
            UnkRotation3 rotation(0.0f, 0.0f, 0.0f);
            rotation.x = DegreesToRadians(90.0f);
            UnkCylinder_80034854 cylinder(&lbl_805E07A0, &rotation, 0, field_0x2A4 * 5.0f,
                                          field_0x2A4 * 30.0f);
            UnkRangeShape_80037668 shape;
            shape.kind = 3;
            shape.data = &cylinder;
            field_0x2A8.Request(EnemyAttackParams(data[1], 1, shape, fn_8017D014(this)), &center);
            break;
        }
        }
    }
}

bool BkChaos::fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {
    if (EnemyDispCommon::fn_8019B40C(event)) {
        return true;
    }
    switch (event->field_0x0) {
    case 0x1C:
        fn_8019AA40(this, 0x6072, true);
        break;
    }
    return true;
}

void BkChaos::fn_801834D4() {
    Fn8040Matrix34 *matrix = fn_8019448C(0x1388);
    if (matrix != 0) {
        fn_801A1ED8(matrix, 0x72);
    }
    matrix = fn_8019448C(0x1F40);
    if (matrix != 0) {
        fn_801A1ED8(matrix, 0x1F3);
    }
    fn_8019AA40(this, 0x6007, true);
}

void BkChaos::fn_802AFD80(boost::shared_ptr<CharInfo> attacker) {
    field_0x7C -= fn_802AFD14();
    if (field_0x7C <= 0.0f) {
        field_0x76 = 1;
        if (attacker) {
            fn_801A85B4(attacker);
            if (fn_8021C958(attacker)) {
                field_0x80.Set(12);
            }
        }
    }
}

float BkChaos::fn_802AFD14() const {
    int remaining = m_setData.chibiNum - field_0x2D0;
    if (remaining > 0) {
        return fn_8017B844() / remaining;
    }
    return m_setData.moveSpeedRatio;
}

float BkChaos::fn_8019B4E8() const {
    return m_setData.moveSpeedRatio;
}

int BkChaos::fn_8017E14C() const {
    return 0;
}

int BkChaos::fn_8017EE98() {
    return fn_8017E14C();
}

int BkChaos::fn_8018019C() const {
    return fn_8017E14C();
}

int BkChaos::fn_8019B4D0() const {
    return 1;
}

/* True when the target is within 20 of the enemy's height and, measured flat, closer than
 * s_rollingRange times field_0x2A4. */
bool BkChaos::fn_802AFC0C() {
    Fn8040Vector3 target(*m_enemy->m_control->fn_8017C3C8());
    if (fn_8000A980(target.y) < 20.0f) {
        target.y = 0.0f;
        if (fn_8019B298(this, &target) < s_rollingRange.value * field_0x2A4) {
            return true;
        }
    }
    return false;
}

int BkChaos::fn_8017FA78() {
    return fn_802AFC0C() ? 2 : 3;
}

void BkChaos::fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param) {
    EnemyStatusCommon::fn_801A8020(param);
    if (field_0x76) {
        for (std::list<BkChibiChaos *>::iterator it = field_0x2C0.begin(); it != field_0x2C0.end();
             ++it) {
            (*it)->field_0x0 = 4;
        }
    } else {
        fn_802AFA44();
        fn_802AF8E0();
    }
}

int BkChaos::fn_80191A58() {
    return 0x61;
}

/* Passes the attacker on once per chibi (ChibiNum times).
 *
 * Not matching: the original copies this (mr r29,r3) before loading the attacker's pointer;
 * ours loads the pointer first. */
void BkChaos::fn_801A85B4(const boost::shared_ptr<CharInfo> &attacker) {
    if (attacker) {
        for (int i = 0; i < m_setData.chibiNum; i++) {
            EnemyStatusCommon::fn_801A85B4(attacker);
        }
    }
}

void BkChaos::fn_802AFA44() {
    field_0x2D8 = 2;
    for (std::list<BkChibiChaos *>::iterator it = field_0x2C0.begin(); it != field_0x2C0.end();
         ++it) {
        (*it)->field_0x2C |= 2;
    }
}

void BkChaos::fn_802AF8E0() {
    for (std::list<BkChibiChaos *>::iterator it = field_0x2C0.begin(); it != field_0x2C0.end();
         ++it) {
        BkChibiChaos *chibi = *it;
        if (chibi->field_0x0 == 3) {
            chibi->field_0x2C |= 1;
        }
    }
    fn_8019AA40(this, 0x606D, true);
}

Fn8040Vector3 BkChaos::fn_802AF888() {
    Fn8040Matrix34 *matrix = EnemyDispCommon::field_0x14->fn_802CD560(0x1773);
    if (matrix != 0) {
        return fn_800496F8(*matrix);
    }
    return lbl_805E07A0;
}

void BkChaos::fn_802AF7D4() {
    float target = field_0x2CC / 5.0f;
    if (target >= field_0x2A4) {
        if ((field_0x2A4 += 3.0f * fn_8017C3B0(this)) > target) {
            field_0x2A4 = target;
        }
    } else {
        if ((field_0x2A4 -= 4.0f * fn_8017C3B0(this)) < target) {
            field_0x2A4 = target;
        }
    }
}

const char *BkChaosTask::s_name = "BkChaos";

BkChaosTask::BkChaosTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : EnemyTemplate<BkChaos, BkChaosAI>(parent, owner) {
    m_enemy = this;
    m_name = s_name;
}

BkChaosTask::~BkChaosTask() {}

/* The two shape type labels (the ShapeType entry's values 0 and 1). */
static const char *s_shapeTypeNames[2] = {"ShapeType : CHIBI", "ShapeType : OYA"};

/* Label callback of the ShapeType and CombineStartTime entries. ShapeType shows its value's name
 * and remembers the value; CombineStartTime shows "Not Combine !" for a negative time while the
 * remembered shape type is CHIBI, and its own name otherwise. */
extern "C" const char *fn_802AF3E0(UnkParamCursor_800CBC20 *cursor) {
    static int shapeType = 0;
    switch (cursor->m_index) {
    case 7:
        shapeType = cursor->m_value;
        return s_shapeTypeNames[cursor->m_value];
    case 11:
        if (shapeType == 0) {
            if (cursor->m_floatValue < 0.0f) {
                return "Not Combine !";
            }
            return cursor->m_params[cursor->m_index].name;
        }
    default:
        return "";
    }
}

extern "C" void fn_802AF380() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(RESOURCE_BK_CHAOS, new ResourceOneFile("enemy/BkChaosData.one", false));
}

extern "C" void fn_802AF358() {
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_BK_CHAOS);
}

void BkChaosTask::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new BkChaosTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MaxLife", 0, 0, 0, 20.0f, 1.0f, 65536.0f, fn_800CBC20, 0},
    {1, "ShapeType", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_802AF3E0, 0},
    {1, "ChibiNum", 2, 2, 65536, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {4, "MoveHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "CombineStartTime", 0, 0, 0, 1.0f, -65536.0f, 65536.0f, fn_802AF3E0, 0},
    {4, "CombineTime", 0, 0, 0, 1.0f, 0.1f, 65536.0f, fn_800CBC20, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

GadgetTypeInfo lbl_80555FA8 = {
    "BK_CHAOS", fn_802AF380, fn_802AF358, BkChaosTask::Create, 0, 0, 0x92, 2, 0, 5, s_paramInfo,
};

} // namespace BkChaos
