/* Player::Behavior::HomingAttack (class name from RTTI): player homing-attack behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorHomingAttack.h"
#include "Game/CharaColliAttack.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerBehaviorHomingJump.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/Target.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8004962C.h"
#include "Game/fn_802285A0.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

static const char *s_name = "HomingAttack";

HomingAttack::HomingAttack(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::HomingAttack) {}

HomingAttack::~HomingAttack() {}

bool HomingAttack::CanInitialize(Type::Id, const InitializeArgs &) {
    return lbl_804F1834[m_player->GetCharacter()].field_0x8;
}

void HomingAttack::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsHomingAttack *homingArgs =
        dynamic_cast<const InitializeArgsHomingAttack *>(&args);
    m_target = homingArgs->field_0x8;
    fn_80085170();
    m_turnRate = 8.0f;
    m_player->m_status.Set(PlayerStatus::HomingAttack);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_SPIN, 0.0f);
    m_player->m_collisionEventHandler = boost::bind(&HomingAttack::fn_80084E5C, this, _1);
    m_player->m_sound->PlaySound(5);
    fn_800A2D54(m_player->m_effect, 5.0f);
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    m_player->m_attack->Start(Attack::KIND_HOMING_ATTACK);
    m_player->m_attack->SetCallback(boost::bind(&HomingAttack::fn_80085344, this, _1));
    m_state = 0;
    m_timer = 0.0f;
}

void HomingAttack::Finalize(Type::Id nextId) {
    m_player->m_status.Reset(PlayerStatus::HomingAttack);
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_player->m_collisionEventHandler.Clear();
    fn_800A2D30(m_player->m_effect);
    if (nextId != Type::HomingJump) {
        m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
        m_player->m_attack->End();
    }
    m_player->m_attack->ClearCallback();
}

void HomingAttack::Update(float dt) {
    switch (m_state) {
    case 0:
        break;
    case 1:
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    case 2:
        m_player->m_executer->ChangeBehavior(InitializeArgsHomingJump(m_player->m_worldUp, false));
        return;
    case 3:
        m_player->m_executer->ChangeBehavior(InitializeArgsHomingJump(m_player->m_worldUp, true));
        return;
    }

    m_turnRate += 10.0f * dt;
    if (m_target.expired() || !(m_target.lock()->m_flags & 1)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }

    m_timer += dt;
    if (m_timer > 10.0f) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }

    fn_80084EB0(dt);
    Vector3 forward(m_player->GetForward());
    m_player->field_0x24 += forward * 1000.0f;
    m_player->field_0x18 = forward * m_player->field_0x18.Length();
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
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
            targetInfo->ReceiveCommand(
                new AnnounceAttackCommand(boost::weak_ptr<CharInfo>(m_player), 0, 4));
        }
    }
}

void HomingAttack::fn_80084EB0(float dt) {
    Vector3 toTarget(
        (m_target.lock()->fn_801E73EC(&m_player->m_position) - m_player->m_position).Normalized());
    Vector3 targetRight(Cross(toTarget, m_player->m_normal).Normalized());
    Vector3 targetUp(Cross(targetRight, toTarget).Normalized());
    UnkRotation3 targetRot = fn_8040F364(toTarget, targetUp);

    Vector3 forward(m_player->GetForward());
    Vector3 curRight(Cross(forward, m_player->m_normal).Normalized());
    Vector3 curUp(Cross(curRight, forward).Normalized());
    UnkRotation3 curRot = fn_8040F364(forward, curUp);

    UnkRotation3 newRot;
    newRot.x = StepAngle(curRot.x, targetRot.x, m_turnRate * dt);
    newRot.y = StepAngle(curRot.y, targetRot.y, m_turnRate * dt);
    newRot.z = StepAngle(curRot.z, targetRot.z, m_turnRate * dt);

    Vector3 newForward(0.0f, 0.0f, -1.0f);
    Vector3 newUp(0.0f, 1.0f, 0.0f);
    newForward = fn_80410098(newForward, &newRot, 2);
    newUp = fn_80410098(newUp, &newRot, 2);
    m_player->m_rotation = GetFacingRotation(m_player, newForward, newUp);
}

void HomingAttack::fn_80084E5C(CollisionEventArgs &args) {
    if (!Sonicteam::System::Singleton<
             UnkWorld_80021B08, Sonicteam::System::CreateStatic<UnkWorld_80021B08> >::Instance()
             ->fn_800C3ED4(args.result)) {
        if (m_state == 0) {
            m_state = 1;
        }
    }
}

Behavior *HomingAttack::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new HomingAttack(player);
}

void HomingAttack::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_homingAttackBehaviorDesc = {HomingAttack::Create,
                                                 HomingAttack::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
