/* Player::Behavior::Damage (class name from RTTI): player damage/knockback behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorDamage.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Damage";

/* The knockback speed used when the status bit SuperFlight is set (name inferred from that use). */
static const float s_flag25KnockbackSpeed = MetersToUnits(70.0f);

Damage::Damage(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x1E) {}

Damage::~Damage() {}

void Damage::fn_80072420(CharCommand *) {}

bool Damage::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Damage::Initialize(int, const InitializeArgs &args) {
    const InitializeArgsDamage &damageArgs = dynamic_cast<const InitializeArgsDamage &>(args);
    m_player->DropHeldObject();
    m_player->m_status.Set(PlayerStatus::Damage);
    m_player->m_status.Set(PlayerStatus::NoTarget);
    m_player->m_charaColli->Disable();

    if (!(damageArgs.field_0x8.x * damageArgs.field_0x8.x +
              damageArgs.field_0x8.y * damageArgs.field_0x8.y +
              damageArgs.field_0x8.z * damageArgs.field_0x8.z <
          0.0001f)) {
        fn_80093BA0(m_player, -damageArgs.field_0x8, 1.0f);
    }

    if (m_player->m_status.Test(PlayerStatus::SuperFlight)) {
        m_player->m_motion->fn_8006CB7C(0x2D, 5.0f);
        m_player->m_status.Reset(PlayerStatus::OnGround);
        m_player->field_0x18 = m_player->GetForward() * -s_flag25KnockbackSpeed;
    } else {
        m_player->m_status.Set(PlayerStatus::Gravity);
        m_player->m_motion->fn_8006CB7C(0x29, 5.0f);
        m_player->m_status.Reset(PlayerStatus::OnGround);
        m_player->field_0x18 = m_player->GetUp() * 100.0f - m_player->GetForward() * 100.0f;
        fn_800B7D48(m_player, 10);
    }

    m_player->m_sound->PlaySound(0xF);
    fn_8034DF48(4, m_player->field_0x54);
    m_state = 0;
    m_subState = 0;
    m_timer = 0.0f;
}

void Damage::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::Damage);
    m_player->m_status.Reset(PlayerStatus::NoTarget);
    m_player->SetInvincibleTime(2.0f);
}

void Damage::Update(float dt) {
    m_timer += dt;
    switch (m_state) {
    case 0:
        m_state = 1;
        m_subState = 0;
        break;
    case 1:
        if (!m_player->m_status.Test(PlayerStatus::SuperFlight) &&
            !m_player->m_status.Test(PlayerStatus::OnGround) && m_timer >= 1.5f) {
            m_player->m_executer->fn_800A7F14(InitializeArgs(2));
        } else if (fn_800A9E1C(m_player)) {
            m_state = 2;
            m_subState = 0;
        }
        break;
    case 2:
        fn_8007C9F4();
        break;
    }

    m_player->UpdatePosition();
    fn_8009728C(m_player, 0);
}

void Damage::fn_8007C9F4() {
    if (m_player->m_status.Test(PlayerStatus::SuperFlight)) {
        m_player->m_executer->fn_800A7F14(InitializeArgs(0x22));
    } else {
        m_player->SetInvincibleTime(2.0f);
        switch (m_subState) {
        case 0: {
            m_player->m_status.Reset(PlayerStatus::OnGround);
            m_player->field_0x18 += m_player->m_up * 130.0f;
            Vector3 groundVel(m_player->GetRideVelocity());
            if (Dot(groundVel, m_player->field_0x18) >= 0.0f) {
                m_player->field_0x18 += groundVel;
            }
            m_player->m_motion->fn_8006CB7C(0xC, 15.0f);
            m_subState++;
            break;
        }
        case 1:
            if (fn_800B7B58(m_player) || m_player->m_status.Test(PlayerStatus::OnGround)) {
                m_player->m_executer->fn_800A7F14(InitializeArgs(2));
                m_subState++;
            }
            break;
        }
    }
}

Behavior *Damage::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Damage(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_8007C9A8(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFA7C = {Player::Behavior::Damage::Create,
                                                                   fn_8007C9A8, 0};
