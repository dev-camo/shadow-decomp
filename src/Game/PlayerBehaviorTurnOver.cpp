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

TurnOver::TurnOver(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::TurnOver) {}

TurnOver::~TurnOver() {}

bool TurnOver::CanInitialize(Type::Id, const InitializeArgs &args) {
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

void TurnOver::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsTurnOver &turnArgs = dynamic_cast<const InitializeArgsTurnOver &>(args);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_TURN_OVER, 5.0f);
    m_player->m_motionEventHandler = boost::bind(&TurnOver::fn_80090698, this, _1);
    boost::shared_ptr<Target> target = turnArgs.m_target.lock();
    m_targetInfo = target->m_info.lock();
    fn_800905D0();
    m_flags.Clear();
    m_state = 0;
}

void TurnOver::Finalize(Type::Id) {
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_motionEventHandler.Clear();
    if (!m_flags.Test(1)) {
        fn_800903D8();
    }
    m_targetInfo.reset();
}

void TurnOver::OnCommand(CharCommand *command) {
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
        if (IsMotionEnd(m_player)) {
            m_flags.Set(4);
        }
    } else if (m_targetInfo.expired()) {
        m_flags.Set(4);
    } else {
        boost::shared_ptr<CharInfo> info = m_targetInfo.lock();
        switch (m_state) {
        case 0:
            if (IsMotionEnd(m_player)) {
                m_state++;
            }
            break;
        case 1:
            if (m_flags.Test(3)) {
                fn_800904FC();
                m_player->m_motion->SetMotionParameter(1.0f);
                m_state++;
            }
            break;
        case 2:
            if (IsMotionEnd(m_player)) {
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
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
    }
}

void TurnOver::fn_80090698(MotionEventArgs &event) {
    switch (event.eventId) {
    case 0x5000:
        switch (*static_cast<const int *>(event.payload)) {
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
        info->ReceiveCommand(new ReadyCommand(m_player->m_self));
    }
}

void TurnOver::fn_800904FC() {
    boost::shared_ptr<CharInfo> info = m_targetInfo.lock();
    if (info.get() != 0) {
        info->ReceiveCommand(new UseCommand(m_player->m_self));
    }
    m_flags.Set(1);
}

void TurnOver::fn_800903D8() {
    boost::shared_ptr<CharInfo> info = m_targetInfo.lock();
    if (info.get() != 0) {
        info->ReceiveCommand(new CancelCommand(m_player->m_self));
    }
}

void TurnOver::PrintDebug() {}

Behavior *TurnOver::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new TurnOver(player);
}

void TurnOver::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_turnOverBehaviorDesc = {TurnOver::Create, TurnOver::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
