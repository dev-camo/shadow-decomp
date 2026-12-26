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

void Landing::Initialize(int, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_status.Set(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Reset(PlayerAbility::StickToGround);
    m_player->m_abilities.Set(PlayerAbility::SpinDash);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_player->field_0x230->fn_8006CB7C(4, 5.0f);
    m_timer = 0.1f;
    m_landed = false;
}

void Landing::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_abilities.Reset(PlayerAbility::SpinDash);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
}

void Landing::Update(float dt) {
    m_player->fn_80079720();
    fn_8009728C(m_player, 0);
    if (fn_800A9E1C(m_player)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(0));
        return;
    }

    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        if (!m_landed) {
            m_landed = true;
            if (!m_player->m_status.Test(PlayerStatus::HasInput)) {
                m_player->field_0x18.Clear();
            }
        }
        m_timer -= dt;
        m_player->m_abilities.Set(PlayerAbility::Attack);
        m_player->m_abilities.Set(PlayerAbility::Jump);
        if ((m_timer <= 0.0f && m_player->field_0x18.LengthSquared() > 2500.0f) ||
            m_player->m_status.Test(PlayerStatus::HasInput)) {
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
