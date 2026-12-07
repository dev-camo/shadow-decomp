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
 * call in Idle::Update (USA 0x80086CAC) out of line under -inline noauto,level=1,deferred, as in
 * the original. The original inline helper (likely on Fn8040Vector3) is not yet identified.
 * Revisit when it is identified. */
static inline bool IsNearZero(const Fn8040Vector3 &v) {
    return v.x * v.x + v.y * v.y + v.z * v.z < 0.0001f;
}

Idle::Idle(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x0) {}

Idle::~Idle() {}

void Idle::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x132:
        m_idleCount++;
        if (m_idleCount >= 5 && !fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E)) {
            m_idleCount = 0;
            m_player->field_0x230->fn_800AA7B8(-2.0f);
            command->m_flags |= 0x2;
        } else {
            m_player->field_0x230->fn_800AA7B8(-1.0f);
        }
        break;
    }
}

bool Idle::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Idle::fn_802EB4B8(int, const InitializeArgs &) {
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x3E);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0);
    m_player->field_0xA0.Reset(0);
    m_player->field_0xA0.Set(1);
    m_player->field_0xA0.Set(3);
    m_player->field_0xA0.Set(5);
    m_player->field_0xA0.Set(6);
    m_player->field_0xA0.Set(7);
    m_player->field_0xA0.Set(9);
    m_player->field_0x230->fn_800AA700(true);
    m_player->field_0x230->fn_8006CB7C(0, 5.0f);
    m_idleCount = 0;
}

void Idle::fn_802EB454(int) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x3E);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 1);
    m_player->field_0xA0.Reset(1);
    m_player->field_0xA0.Reset(3);
    m_player->field_0xA0.Reset(5);
    m_player->field_0xA0.Reset(6);
    m_player->field_0xA0.Reset(7);
    m_player->field_0xA0.Reset(9);
    m_player->field_0x230->fn_800AA700(false);
}

void Idle::Update(float) {
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x47)) {
        return;
    }

    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);

    if (fn_8009330C(m_player) && !fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B) &&
        IsNearZero(m_player->field_0x18) && fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
        fn_80076CA8(m_player->field_0xA8.field_0x0, 1);
    } else {
        fn_80076CC8(m_player->field_0xA8.field_0x0, 1);
    }

    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }

    if (fn_8040CF2C(m_player->field_0x18) > 25.0f ||
        fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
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
