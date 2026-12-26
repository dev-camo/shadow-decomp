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

bool Hide::fn_802EB530(int previousId, const InitializeArgs &) {
    return previousId != 0x23;
}

void Hide::Initialize(int, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::Hidden);
    m_player->m_status.Set(PlayerStatus::NoCollision);
}

void Hide::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::Hidden);
    m_player->m_status.Reset(PlayerStatus::NoCollision);
}

void Hide::fn_80072420(CharCommand *) {}

void Hide::Update(float) {}

Behavior *Hide::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Hide(player);
}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804D30E8 = {Player::Behavior::Hide::Create,
                                                                   0, 0};
