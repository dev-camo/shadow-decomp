/* Player::Behavior::Landing (class name from RTTI): the player lands. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Player/PlayerBehaviorLanding.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"

namespace Player {
namespace Behavior {

Landing::Landing(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, "Landing", Type::Landing) {}

Landing::~Landing() {}

bool Landing::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Landing::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_status.Set(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Reset(PlayerAbility::StickToGround);
    m_player->m_abilities.Set(PlayerAbility::SpinDash);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_LANDING, 5.0f);
    m_timer = 0.1f;
    m_landed = false;
}

void Landing::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_abilities.Reset(PlayerAbility::SpinDash);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
}

void Landing::Update(float dt) {
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    if (IsMotionEnd(m_player)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
        return;
    }

    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        if (!m_landed) {
            m_landed = true;
            if (!m_player->m_status.Test(PlayerStatus::HasInput)) {
                m_player->m_velocity.Clear();
            }
        }
        m_timer -= dt;
        m_player->m_abilities.Set(PlayerAbility::Attack);
        m_player->m_abilities.Set(PlayerAbility::Jump);
        if ((m_timer <= 0.0f && m_player->m_velocity.LengthSquared() > 2500.0f) ||
            m_player->m_status.Test(PlayerStatus::HasInput)) {
            m_player->m_executer->ChangeBehavior(InitializeArgsGround(false));
            return;
        }
    }
}

Behavior *Landing::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Landing(player);
}

const BehaviorDesc g_landingBehaviorDesc = {Landing::Create, 0, 0};

} // namespace Behavior
} // namespace Player
