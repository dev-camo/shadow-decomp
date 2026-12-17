/* Player::Behavior::HomingAttack (class name from RTTI): player homing-attack behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorHomingAttack.h"
#include "Game/CharaColliAttack.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerBehaviorHomingJump.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/Target.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8004962C.h"
#include "Game/fn_800979E8.h"
#include "Game/fn_802285A0.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

static const char *s_name = "HomingAttack";

HomingAttack::HomingAttack(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0x8) {}

HomingAttack::~HomingAttack() {}

/* Matching workaround: the second optimization pass removes the result temporary of
 * shared_ptr::operator-> before register allocation. The player and table then trade r3 and r4
 * in five instructions. Revisit if the original character-table accessor is recovered. */
#pragma opt_dead_assignments off
bool HomingAttack::fn_802EB530(int, const InitializeArgs &) {
    return lbl_804F1834[m_player->field_0x64].field_0x8;
}
#pragma opt_dead_assignments reset

void HomingAttack::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsHomingAttack *homingArgs =
        dynamic_cast<const InitializeArgsHomingAttack *>(&args);
    m_target = homingArgs->field_0x8;
    fn_80085170();
    m_turnRate = 8.0f;
    m_player->field_0xA8.Set(6);
    m_player->field_0xA8.Set(0x38);
    m_player->field_0x230->fn_8006CB7C(0xC, 0.0f);
    fn_80086228(&m_player->field_0x68,
                CollisionEventCallback(boost::bind(&HomingAttack::fn_80084E5C, this, _1)));
    m_player->field_0x240->fn_80305CA8(5);
    fn_800A2D54(m_player->field_0x23C, 5.0f);
    m_player->field_0xA8.Set(0x31);
    m_player->field_0xA8.Set(0x35);
    fn_80077950(m_player->field_0x234, 7);
    fn_800778DC(m_player->field_0x234, boost::bind(&HomingAttack::fn_80085344, this, _1));
    m_state = 0;
    m_timer = 0.0f;
}

void HomingAttack::fn_802EB454(int nextId) {
    m_player->field_0xA8.Reset(6);
    m_player->field_0xA8.Reset(0x31);
    m_player->field_0xA8.Reset(0x38);
    fn_800858B0(&m_player->field_0x68);
    fn_800A2D30(m_player->field_0x23C);
    if (nextId != 9) {
        m_player->field_0xA8.Reset(0x35);
        fn_8007792C(m_player->field_0x234);
    }
    fn_800778B8(m_player->field_0x234);
}

void HomingAttack::Update(float dt) {
    switch (m_state) {
    case 0:
        break;
    case 1:
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    case 2:
        m_player->field_0x22C->fn_800A7F14(InitializeArgsHomingJump(m_player->field_0xE8, false));
        return;
    case 3:
        m_player->field_0x22C->fn_800A7F14(InitializeArgsHomingJump(m_player->field_0xE8, true));
        return;
    }

    m_turnRate += 10.0f * dt;
    if (m_target.expired() || !(m_target.lock()->m_flags & 1)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }

    m_timer += dt;
    if (m_timer > 10.0f) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }

    fn_80084EB0(dt);
    Fn8040Vector3 forward(fn_800796DC(m_player.get()));
    AddVector(&m_player->field_0x24, forward * 1000.0f);
    m_player->field_0x18 = forward * fn_8040CF50(m_player->field_0x18);
    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);
}

void HomingAttack::fn_80085344(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> other =
        param.field_0x8.lock();
    if (other->field_0x3C == 2) {
        boost::shared_ptr<Target> target = m_target.lock();
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
            param.field_0x8.lock();
        if (target.get() != 0 && attack.get() != 0) {
            boost::shared_ptr<CharInfo> targetInfo = target->m_info.lock();
            boost::shared_ptr<CharInfo> attackInfo = attack->m_owner.lock();
            if (targetInfo == attackInfo) {
                m_state = 3;
            }
        }
    } else if (param.field_0x54 & 1) {
        m_state = 2;
    } else {
        m_state = 1;
    }
}

/* Steps current angle toward target by at most maxStep radians using wrapped difference (name
 * inferred). */
static float StepAngle(float current, float target, float maxStep) {
    float diff = fn_8040E99C(target - current);
    if (fn_8000A980(diff) <= maxStep) {
        return target;
    }
    current += diff * fn_8000A980(maxStep / diff);
    return current;
}

void HomingAttack::fn_80085170() {
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> targetInfo = m_target.lock()->m_info.lock();
        if (targetInfo.get() != 0) {
            targetInfo->fn_801DC980(
                new AnnounceAttackCommand(boost::weak_ptr<CharInfo>(m_player), 0, 4));
        }
    }
}

void HomingAttack::fn_80084EB0(float dt) {
    Fn8040Vector3 toTarget(
        fn_8040CEE8(m_target.lock()->fn_801E73EC(&m_player->m_position) - m_player->m_position));
    Fn8040Vector3 targetRight(fn_8040CEE8(fn_8040CFB8(toTarget, m_player->field_0x1C8)));
    Fn8040Vector3 targetUp(fn_8040CEE8(fn_8040CFB8(targetRight, toTarget)));
    UnkRotation3 targetRot = fn_8040F364(toTarget, targetUp);

    Fn8040Vector3 forward(fn_800796DC(m_player.get()));
    Fn8040Vector3 curRight(fn_8040CEE8(fn_8040CFB8(forward, m_player->field_0x1C8)));
    Fn8040Vector3 curUp(fn_8040CEE8(fn_8040CFB8(curRight, forward)));
    UnkRotation3 curRot = fn_8040F364(forward, curUp);

    UnkRotation3 newRot(0.0f, 0.0f, 0.0f);
    newRot.x = StepAngle(curRot.x, targetRot.x, m_turnRate * dt);
    newRot.y = StepAngle(curRot.y, targetRot.y, m_turnRate * dt);
    newRot.z = StepAngle(curRot.z, targetRot.z, m_turnRate * dt);

    Fn8040Vector3 newForward(0.0f, 0.0f, -1.0f);
    Fn8040Vector3 newUp(0.0f, 1.0f, 0.0f);
    newForward = fn_80410098(newForward, &newRot, 2);
    newUp = fn_80410098(newUp, &newRot, 2);
    m_player->m_rotation = fn_80093D34(m_player, newForward, newUp);
}

void HomingAttack::fn_80084E5C(CollisionEventArgs &args) {
    if (!fn_800C3ED4(
            Sonicteam::System::Singleton<
                UnkWorld_80021B08, Sonicteam::System::CreateStatic<UnkWorld_80021B08> >::Instance(),
            args.field_0x8)) {
        if (m_state == 0) {
            m_state = 1;
        }
    }
}

Behavior *HomingAttack::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new HomingAttack(player);
}

void HomingAttack::fn_80084E10(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B03E0 = {
    Player::Behavior::HomingAttack::Create, Player::Behavior::HomingAttack::fn_80084E10, 0};
