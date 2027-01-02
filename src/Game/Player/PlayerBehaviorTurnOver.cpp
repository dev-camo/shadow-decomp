/* Player::Behavior::TurnOver (class name from RTTI): the player takes hold of an object and turns
 * it over. File name inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorTurnOver.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Common/Target.h"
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
    if (target->GetInfo().expired()) {
        return false;
    }
    return true;
}

void TurnOver::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsTurnOver &turnArgs = dynamic_cast<const InitializeArgsTurnOver &>(args);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_TURN_OVER, 5.0f);
    m_player->m_motionEventHandler = boost::bind(&TurnOver::OnMotionEvent, this, _1);
    boost::shared_ptr<Target> target = turnArgs.m_target.lock();
    m_targetInfo = target->GetInfo().lock();
    SendReadyCommand();
    m_flags.Clear();
    m_mode = MODE_START;
}

void TurnOver::Finalize(Type::Id) {
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_motionEventHandler.Clear();
    if (!m_flags.Test(FLAG_USED)) {
        SendCancelCommand();
    }
    m_targetInfo.reset();
}

void TurnOver::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case PlayerCommand::TYPE_START_JUMP:
        if (m_flags.Test(FLAG_ACTION)) {
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    case PlayerCommand::TYPE_START_ACTION:
    case PlayerCommand::TYPE_APPROACH_CONTROL:
        m_flags.Set(FLAG_ACTION);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void TurnOver::Update(float) {
    if (m_flags.Test(FLAG_USED)) {
        if (IsMotionEnd(m_player)) {
            m_flags.Set(FLAG_FINISHED);
        }
    } else if (m_targetInfo.expired()) {
        m_flags.Set(FLAG_FINISHED);
    } else {
        boost::shared_ptr<CharInfo> info = m_targetInfo.lock();
        switch (m_mode) {
        case MODE_START:
            if (IsMotionEnd(m_player)) {
                m_mode++;
            }
            break;
        case MODE_READY:
            if (m_flags.Test(FLAG_ACTION)) {
                SendUseCommand();
                m_player->m_motion->SetMotionParameter(1.0f);
                m_mode++;
            }
            break;
        case MODE_TURN_OVER:
            if (IsMotionEnd(m_player)) {
                m_flags.Set(FLAG_FINISHED);
            }
            break;
        }
        if (m_flags.Test(FLAG_CANCEL)) {
            SendCancelCommand();
            m_flags.Set(FLAG_FINISHED);
        }
    }

    if (m_flags.Test(FLAG_FINISHED)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
    }
}

void TurnOver::OnMotionEvent(MotionEventArgs &event) {
    switch (event.eventId) {
    case MOTION_EVENT_ATTRIBUTE:
        switch (*static_cast<const int *>(event.payload)) {
        case MOTION_ATTRIBUTE_ACTION:
            m_flags.Set(FLAG_GRAB);
            break;
        }
        break;
    }
}

void TurnOver::SendReadyCommand() {
    boost::shared_ptr<CharInfo> info = m_targetInfo.lock();
    if (info) {
        info->ReceiveCommand(new ReadyCommand(m_player->m_self));
    }
}

void TurnOver::SendUseCommand() {
    boost::shared_ptr<CharInfo> info = m_targetInfo.lock();
    if (info) {
        info->ReceiveCommand(new UseCommand(m_player->m_self));
    }
    m_flags.Set(FLAG_USED);
}

void TurnOver::SendCancelCommand() {
    boost::shared_ptr<CharInfo> info = m_targetInfo.lock();
    if (info) {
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
