/* Player::Behavior::HomingJump (class name from RTTI): the player rebounds after a homing attack.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorHomingJump.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerAttack.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Math/NearZero.h"
#include "Game/Peripheral/VibrationRequest.h"

namespace Player {
namespace Behavior {

static const char *s_name = "HomingJump";

HomingJump::HomingJump(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::HomingJump) {}

HomingJump::~HomingJump() {}

bool HomingJump::CanInitialize(Type::Id previousId, const InitializeArgs &) {
    return previousId != Type::HomingJump;
}

void HomingJump::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsHomingJump &homingArgs =
        dynamic_cast<const InitializeArgsHomingJump &>(args);
    Vector3 direction(homingArgs.m_direction);
    if (IsNearZero(direction)) {
        direction = m_player->m_worldUp;
    }
    if (homingArgs.m_isHighJump) {
        m_timer = 0.75f;
        m_player->m_velocity = direction * 200.0f;
        m_accel = direction * 180.0f;
    } else {
        m_timer = 0.75f;
        m_player->m_velocity = direction * 150.0f;
        m_accel = direction * 100.0f;
    }
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_abilities.Set(PlayerAbility::HomingAttack);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    m_player->m_attack->Start(Attack::KIND_JUMP);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_HOMING_JUMP, 2.0f);
    m_mode = MODE_ACCELERATE;
    Vibration::Start(1, m_player->GetUserID());
}

void HomingJump::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_abilities.Reset(PlayerAbility::HomingAttack);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    m_player->m_attack->End();
}

void HomingJump::OnCommand(CharCommand *) {}

void HomingJump::Update(float dt) {
    switch (m_mode) {
    case MODE_ACCELERATE:
        m_timer -= dt;
        if (m_timer < 0.0f) {
            m_mode++;
        } else {
            m_player->m_acceleration += m_accel;
        }
        break;
    }

    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    if (IsPlayerFalling(m_player)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Landing));
    }
}

Behavior *HomingJump::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new HomingJump(player);
}

void HomingJump::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_homingJumpBehaviorDesc = {HomingJump::Create, HomingJump::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
