/* Player::Behavior::Stream (class name from RTTI): stream/fan-blown behaviour. File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorStream.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Stream";

Stream::Stream(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x18) {}

Stream::~Stream() {}

bool Stream::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Stream::Initialize(int, const InitializeArgs &) {
    m_player->m_motion->fn_8006CB7C(0x27, 0.0f);
    m_player->m_status.Set(PlayerStatus::Stream);
    m_player->DropHeldObject();
}

void Stream::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::Stream);
}

void Stream::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x122:
        if (static_cast<StreamCommand *>(command)->m_arg0 == 0) {
            m_player->m_executer->fn_800A7F14(InitializeArgs(2));
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void Stream::Update(float) {
    m_player->field_0x24 += m_player->m_inputVector * 220.0f;
    m_player->UpdatePosition();
    m_player->m_status.Reset(PlayerStatus::OnGround);
    fn_8009728C(m_player, 0);
}

Behavior *Stream::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Stream(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_8008F7C8(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0DF8 = {Player::Behavior::Stream::Create,
                                                                   fn_8008F7C8, 0};
