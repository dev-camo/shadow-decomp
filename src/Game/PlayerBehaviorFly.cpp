/* Player::Behavior::Fly (class name from RTTI): NPC fly behaviour. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerBehaviorFly.h"
#include "Game/Npc.h"
#include "Game/Player.h"
#include "Game/PlayerMotion.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

const char *Fly::s_name = "Fly";

Fly::Fly(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0) {
    m_npc = boost::dynamic_pointer_cast<Npc::Npc>(m_player);
}

Fly::~Fly() {}

bool Fly::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Fly::Initialize(int, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->field_0x230->fn_8006CB7C(0, 5.0f);
}

void Fly::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
}

void Fly::fn_80072420(CharCommand *) {}

void Fly::Update(float dt) {
    m_player->field_0x24 += m_player->field_0xB8 * 1200.0f;
    m_player->m_status.Set(PlayerStatus::OnGround);
    m_player->fn_80079720();
    m_player->m_status.Reset(PlayerStatus::OnGround);
    fn_8009728C(m_player, 0);

    UnkRotation3 rot = m_player->m_rotation;
    if (m_player->field_0x18.LengthSquared() >= 40000.0f) {
        rot = fn_8040F364(m_player->field_0x18, m_player->field_0xE8);
    } else if (m_npc) {
        boost::shared_ptr<PlayerBase> target = m_npc->fn_8007363C().lock();
        if (target) {
            Vector3 diff(target->m_position - m_npc->m_position);
            fn_8040F990(0, &diff, diff, target->field_0xE8);
            if (diff.LengthSquared() > 25.0f) {
                Vector3 up(target->field_0xE8);
                rot = fn_8040F364(diff.Normalized(), up);
            }
        }
    }

    m_player->m_rotation = fn_8040F16C(&m_player->m_rotation, &rot, 2, 4.0f * dt);

    float speed = m_player->field_0x18.Length();
    float rate;
    if (speed < 20.0f) {
        rate = speed / 20.0f;
    } else if (speed < 40.0f) {
        rate = (speed - 20.0f) / 20.0f;
        rate += 1.0f;
    } else if (speed < 100.0f) {
        rate = (speed - 40.0f) / 60.0f;
        rate += 2.0f;
    } else {
        rate = 3.0f;
    }
    m_player->field_0x230->fn_800AA7B8(rate);
}

Behavior *Fly::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Fly(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_801F2C6C(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804D30A8 = {Player::Behavior::Fly::Create,
                                                                   fn_801F2C6C, 0};
