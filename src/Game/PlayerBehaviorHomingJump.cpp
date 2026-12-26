/* Player::Behavior::HomingJump (class name from RTTI): homing-jump behaviour. File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorHomingJump.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/fn_80169BB0.h"

namespace Player {
namespace Behavior {

static const char *s_name = "HomingJump";

HomingJump::HomingJump(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0x9) {}

HomingJump::~HomingJump() {}

bool HomingJump::fn_802EB530(int previousId, const InitializeArgs &) {
    return previousId != 0x9;
}

void HomingJump::Initialize(int, const InitializeArgs &args) {
    const InitializeArgsHomingJump &homingArgs =
        dynamic_cast<const InitializeArgsHomingJump &>(args);
    Vector3 direction(homingArgs.field_0x8);
    if (direction.x * direction.x + direction.y * direction.y + direction.z * direction.z <
        0.0001f) {
        direction = m_player->field_0xE8;
    }
    if (homingArgs.field_0x14) {
        m_timer = 0.75f;
        m_player->field_0x18 = direction * 200.0f;
        m_accel = direction * 180.0f;
    } else {
        m_timer = 0.75f;
        m_player->field_0x18 = direction * 150.0f;
        m_accel = direction * 100.0f;
    }
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_abilities.Set(PlayerAbility::HomingAttack);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    fn_80077950(m_player->field_0x234, 4);
    m_player->field_0x230->fn_8006CB7C(0x1D, 2.0f);
    m_state = 0;
    fn_8034DF48(1, m_player->field_0x54);
}

void HomingJump::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_abilities.Reset(PlayerAbility::HomingAttack);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    fn_8007792C(m_player->field_0x234);
}

void HomingJump::fn_80072420(CharCommand *) {}

void HomingJump::Update(float dt) {
    switch (m_state) {
    case 0:
        m_timer -= dt;
        if (m_timer < 0.0f) {
            m_state++;
        } else {
            m_player->field_0x24 += m_accel;
        }
        break;
    }

    m_player->fn_80079720();
    fn_8009728C(m_player, 0);
    if (fn_800B7B58(m_player)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }
    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(3));
    }
}

Behavior *HomingJump::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new HomingJump(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_80086798(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B04CC = {
    Player::Behavior::HomingJump::Create, fn_80086798, 0};
