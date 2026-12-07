/* Player::Behavior::Landing (class name from RTTI): landing behaviour. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorLanding.h"
#include "Game/Player.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"

namespace Player {
namespace Behavior {

Landing::Landing(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, "Landing", 0x3) {}

Landing::~Landing() {}

bool Landing::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Landing::fn_802EB4B8(int, const InitializeArgs &) {
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x3E);
    m_player->field_0xA0.Reset(0);
    m_player->field_0xA0.Set(5);
    m_player->field_0xA0.Set(7);
    m_player->field_0x230->fn_8006CB7C(4, 5.0f);
    m_timer = 0.1f;
    m_landed = false;
}

void Landing::fn_802EB454(int) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x3E);
    m_player->field_0xA0.Reset(1);
    m_player->field_0xA0.Reset(5);
    m_player->field_0xA0.Reset(6);
    m_player->field_0xA0.Reset(7);
}

void Landing::Update(float dt) {
    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);
    if (fn_800A9E1C(m_player)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(0));
        return;
    }

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
        if (!m_landed) {
            m_landed = true;
            if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
                fn_8040CE60(&m_player->field_0x18);
            }
        }
        m_timer -= dt;
        m_player->field_0xA0.Set(6);
        m_player->field_0xA0.Set(1);
        if ((m_timer <= 0.0f && fn_8040CF2C(m_player->field_0x18) > 2500.0f) ||
            fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgsGround(false));
        }
    }
}

Behavior *Landing::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Landing(player);
}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0858 = {
    Player::Behavior::Landing::Create, 0, 0};
