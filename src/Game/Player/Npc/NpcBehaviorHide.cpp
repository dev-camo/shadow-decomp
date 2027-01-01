/* Player::Behavior::Hide (class name from RTTI): an NPC is hidden. The file name is inferred from
 * the class, with the prefix Npc (see NpcBehaviorFirstMeet.cpp). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Player/Npc/NpcBehaviorHide.h"
#include "Game/Player/Player.h"

namespace Player {
namespace Behavior {

const char *Hide::s_name = "Hide";

Hide::Hide(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, Type::Hide) {}

Hide::~Hide() {}

bool Hide::CanInitialize(Type::Id previousId, const InitializeArgs &) {
    return previousId != Type::Hide;
}

void Hide::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::Hidden);
    m_player->m_status.Set(PlayerStatus::NoCollision);
}

void Hide::Finalize(Type::Id) {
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
