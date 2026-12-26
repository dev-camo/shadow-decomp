/* Player::Behavior::Hide (class name from RTTI): hide behaviour. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerBehaviorHide.h"
#include "Game/Player.h"

namespace Player {
namespace Behavior {

const char *Hide::s_name = "Hide";

Hide::Hide(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x23) {}

Hide::~Hide() {}

bool Hide::CanInitialize(int previousId, const InitializeArgs &) {
    return previousId != 0x23;
}

void Hide::Initialize(int, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::Hidden);
    m_player->m_status.Set(PlayerStatus::NoCollision);
}

void Hide::Finalize(int) {
    m_player->m_status.Reset(PlayerStatus::Hidden);
    m_player->m_status.Reset(PlayerStatus::NoCollision);
}

void Hide::OnCommand(CharCommand *) {}

void Hide::Update(float) {}

Behavior *Hide::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Hide(player);
}

const BehaviorDesc g_hideBehaviorDesc = {Hide::Create, 0, 0};

} // namespace Behavior
} // namespace Player
