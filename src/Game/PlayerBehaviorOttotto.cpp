/* Player::Behavior::Ottotto (class name from RTTI): ledge-teeter behaviour. File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorOttotto.h"
#include "Game/Player.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"

namespace Player {
namespace Behavior {

Ottotto::Ottotto(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, "Ottotto", 0x4) {}

Ottotto::~Ottotto() {}

bool Ottotto::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Ottotto::fn_802EB4B8(int, const InitializeArgs &) {
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 2);
    m_player->field_0x230->fn_8006CB7C(0xB, 0.0f);
    m_state = 0;
}

void Ottotto::fn_802EB454(int) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0);
}

void Ottotto::Update(float) {
    switch (m_state) {
    case 0:
        m_player->field_0x240->fn_80305CA8(0x15);
        m_state++;
        break;
    }

    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);
    if (fn_800A9E1C(m_player)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(0));
    }
}

Behavior *Ottotto::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Ottotto(player);
}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0988 = {
    Player::Behavior::Ottotto::Create, 0, 0};
