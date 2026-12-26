/* Player::Behavior::Idle (class name from RTTI): idle behaviour. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerBehaviorIdle.h"
#include "Game/CharCommand.h"
#include "Game/Player.h"
#include "Game/PlayerBehaviorLanding.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Idle";

/* Matching workaround: a local inline helper at inline depth 1 keeps the smart-pointer operator->
 * call in Idle::Update (USA 0x80086CAC) out of line, as in the original. The original inline helper
 * (likely on Vector3) is not yet identified. Revisit when it is identified. */
static inline bool IsNearZero(const Vector3 &v) {
    return v.x * v.x + v.y * v.y + v.z * v.z < 0.0001f;
}

Idle::Idle(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x0) {}

Idle::~Idle() {}

void Idle::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x132:
        m_idleCount++;
        if (m_idleCount >= 5 && !m_player->m_status.Test(PlayerStatus::HoldObject)) {
            m_idleCount = 0;
            m_player->field_0x230->fn_800AA7B8(-2.0f);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        } else {
            m_player->field_0x230->fn_800AA7B8(-1.0f);
        }
        break;
    }
}

bool Idle::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Idle::Initialize(int, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::UpFollowsGround);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_abilities.Reset(PlayerAbility::StickToGround);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_abilities.Set(PlayerAbility::LightDash);
    m_player->m_abilities.Set(PlayerAbility::SpinDash);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_player->m_abilities.Set(PlayerAbility::WaitTalking);
    m_player->field_0x230->fn_800AA700(true);
    m_player->field_0x230->fn_8006CB7C(0, 5.0f);
    m_idleCount = 0;
}

void Idle::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::UpFollowsGround);
    m_player->m_status.Reset(PlayerStatus::StandStill);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_abilities.Reset(PlayerAbility::LightDash);
    m_player->m_abilities.Reset(PlayerAbility::SpinDash);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_abilities.Reset(PlayerAbility::WaitTalking);
    m_player->field_0x230->fn_800AA700(false);
}

void Idle::Update(float) {
    if (!m_player->m_status.Test(PlayerStatus::Loaded2)) {
        return;
    }

    m_player->fn_80079720();
    fn_8009728C(m_player, 0);

    if (fn_8009330C(m_player) && !m_player->m_status.Test(PlayerStatus::HasInput) &&
        IsNearZero(m_player->field_0x18) && m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_status.Set(PlayerStatus::StandStill);
    } else {
        m_player->m_status.Reset(PlayerStatus::StandStill);
    }

    if (!m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }

    if (m_player->field_0x18.LengthSquared() > 25.0f ||
        m_player->m_status.Test(PlayerStatus::HasInput)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgsGround(false));
    }
}

Behavior *Idle::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Idle(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_80086BF4(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0518 = {Player::Behavior::Idle::Create,
                                                                   fn_80086BF4, 0};
