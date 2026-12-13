/* Player::Behavior::Throw (class name from RTTI): player throw behaviour. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorThrow.h"
#include "Game/Player.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "boost/bind.hpp"

extern "C" void fn_800B7BCC(const boost::shared_ptr<Player::PlayerBase> &player);

namespace Player {
namespace Behavior {

static const char *s_name = "Throw";

Throw::Throw(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0xA) {}

Throw::~Throw() {}

bool Throw::fn_802EB530(int, const InitializeArgs &args) {
    const InitializeArgsThrow &throwArgs = dynamic_cast<const InitializeArgsThrow &>(args);
    if (throwArgs.m_target.expired() && m_player->fn_80073604().expired()) {
        return false;
    }
    return true;
}

void Throw::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsThrow &throwArgs = dynamic_cast<const InitializeArgsThrow &>(args);
    if (!throwArgs.m_target.expired()) {
        m_player->fn_800735F8(throwArgs.m_target);
    }
    fn_8007922C(m_player.get());
    m_player->field_0x230->fn_8006CB7C(0x18, 0.0f);
    fn_8007B470(&m_player->field_0x74,
                MotionEventCallback(boost::bind(&Throw::fn_8008FA9C, this, _1)));
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x3D);
    m_state = 0;
    m_flags.Clear();
}

void Throw::fn_802EB454(int) {
    m_player->fn_800735FC();
    fn_8007AFE8(&m_player->field_0x74);
    fn_800791BC(m_player.get());
}

void Throw::fn_80072420(CharCommand *) {}

void Throw::Update(float) {
    switch (m_state) {
    case 0:
        if (m_flags.Test(0)) {
            fn_800B7BCC(m_player);
            m_state++;
        }
        break;
    }
    if (fn_800A9E1C(m_player)) {
        fn_800B7BCC(m_player);
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(0));
    }
}

void Throw::fn_8008FA9C(MotionEventArgs &event) {
    switch (event.field_0x0) {
    case 0x5000:
        switch (*static_cast<int *>(event.field_0x4)) {
        case 3:
            m_flags.Set(0);
            break;
        }
        break;
    }
}

void Throw::fn_80076CA4() {}

Behavior *Throw::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Throw(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_8008FA4C(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0F44 = {Player::Behavior::Throw::Create,
                                                                   fn_8008FA4C, 0};
