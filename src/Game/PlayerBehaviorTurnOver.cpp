/* Player::Behavior::TurnOver (class name from RTTI): player turn-over behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorTurnOver.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/Target.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

static const char *s_name = "TurnOver";

TurnOver::TurnOver(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0xB) {}

TurnOver::~TurnOver() {}

bool TurnOver::fn_802EB530(int, const InitializeArgs &args) {
    const InitializeArgsTurnOver &turnArgs = dynamic_cast<const InitializeArgsTurnOver &>(args);
    if (turnArgs.m_target.expired()) {
        return false;
    }
    boost::shared_ptr<Target> target = turnArgs.m_target.lock();
    if (target->m_info.expired()) {
        return false;
    }
    return true;
}

void TurnOver::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsTurnOver &turnArgs = dynamic_cast<const InitializeArgsTurnOver &>(args);
    m_player->field_0xA0.Set(1);
    m_player->field_0x230->fn_8006CB7C(0x1C, 5.0f);
    fn_8007B470(&m_player->field_0x74,
                MotionEventCallback(boost::bind(&TurnOver::fn_80090698, this, _1)));
    boost::shared_ptr<Target> target = turnArgs.m_target.lock();
    m_targetInfo = target->m_info.lock();
    fn_800905D0();
    m_flags.Clear();
    m_state = 0;
}

void TurnOver::fn_802EB454(int) {
    m_player->field_0xA0.Reset(1);
    fn_8007AFE8(&m_player->field_0x74);
    if (!m_flags.Test(1)) {
        fn_800903D8();
    }
    m_targetInfo.reset();
}

void TurnOver::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x104:
        if (m_flags.Test(3)) {
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    case 0x106:
    case 0x11C:
        m_flags.Set(3);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void TurnOver::Update(float) {
    if (m_flags.Test(1)) {
        if (fn_800A9E1C(m_player)) {
            m_flags.Set(4);
        }
    } else if (m_targetInfo.expired()) {
        m_flags.Set(4);
    } else {
        boost::shared_ptr<CharInfo> info = m_targetInfo.lock();
        switch (m_state) {
        case 0:
            if (fn_800A9E1C(m_player)) {
                m_state++;
            }
            break;
        case 1:
            if (m_flags.Test(3)) {
                fn_800904FC();
                m_player->field_0x230->fn_800AA7B8(1.0f);
                m_state++;
            }
            break;
        case 2:
            if (fn_800A9E1C(m_player)) {
                m_flags.Set(4);
            }
            break;
        }
        if (m_flags.Test(2)) {
            fn_800903D8();
            m_flags.Set(4);
        }
    }

    if (m_flags.Test(4)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(0));
    }
}

void TurnOver::fn_80090698(MotionEventArgs &event) {
    switch (event.field_0x0) {
    case 0x5000:
        switch (*static_cast<const int *>(event.field_0x4)) {
        case 1:
            m_flags.Set(0);
            break;
        }
        break;
    }
}

void TurnOver::fn_800905D0() {
    boost::shared_ptr<CharInfo> info = m_targetInfo.lock();
    if (info.get() != 0) {
        info->ReceiveCommand(new ReadyCommand(m_player->field_0x260));
    }
}

void TurnOver::fn_800904FC() {
    boost::shared_ptr<CharInfo> info = m_targetInfo.lock();
    if (info.get() != 0) {
        info->ReceiveCommand(new UseCommand(m_player->field_0x260));
    }
    m_flags.Set(1);
}

void TurnOver::fn_800903D8() {
    boost::shared_ptr<CharInfo> info = m_targetInfo.lock();
    if (info.get() != 0) {
        info->ReceiveCommand(new CancelCommand(m_player->field_0x260));
    }
}

void TurnOver::fn_80076CA4() {}

Behavior *TurnOver::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new TurnOver(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_80090388(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B10B8 = {
    Player::Behavior::TurnOver::Create, fn_80090388, 0};
