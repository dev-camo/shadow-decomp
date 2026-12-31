/* NpcCommand.cpp (file name inferred from Player::Npc::NpcCommand, HideCommand, ShowCommand,
 * and EnemyDeadByPlayerCommand from RTTI; USA (GUPE8P) 0x80072E68..0x800735D0). */
#include "Game/Player/Npc/Npc.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/Npc/NpcCommand.h"
#include "Game/Player/PlayerControl.h"
#include "Game/Player/PlayerController.h"
#include "Game/Gadget/Common/NpcMessage.h"
#include <cstdio>

namespace Player {
namespace Npc {

NpcCommand::NpcCommand(u16 type, int priority) : CharCommand(type, priority) {}

NpcCommand::~NpcCommand() {}

HideCommand::HideCommand() : NpcCommand(TYPE_HIDE, 4) {}

HideCommand::~HideCommand() {}

/* Assumes a locked receiver is an Npc (dynamic_pointer_cast result is dereferenced unchecked). */
void HideCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(info);
        if (npc->IsActive()) {
            npc->SetActive(false);
            npc->Disappear();
        }
        m_flags |= FLAG_RECEIVED;
    }
}

const char *HideCommand::GetName() const {
    return "Hide";
}

ShowCommand::ShowCommand(Reason reason, int priority)
    : NpcCommand(TYPE_SHOW, priority), m_reason(reason) {}

ShowCommand::~ShowCommand() {}

/* Assumes a locked receiver is an Npc with non-null m_controller (both dereferenced unchecked). */
void ShowCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(info);
        switch (m_reason) {
        case REASON_PLACED:
            npc->m_controller->ChangeControl(Control::InitializeArgs(Control::Type::Npc));
            npc->Appear();
            break;
        case REASON_MISSION_SELECTED:
            if (!npc->IsActive() && npc->HasMetPlayer()) {
                npc->SetActive(true);
                npc->m_controller->ChangeControl(Control::InitializeArgs(Control::Type::Restart));
                CallMessageShowNpc(boost::weak_ptr<PlayerBase>(npc));
            }
            break;
        case REASON_CONTINUED:
            if (npc->HasMetPlayer()) {
                npc->SetActive(true);
                npc->m_controller->ChangeControl(Control::InitializeArgs(Control::Type::Restart));
            }
            break;
        }
        m_flags |= FLAG_RECEIVED;
    }
}

const char *ShowCommand::GetName() const {
    return "Show";
}

EnemyDeadByPlayerCommand::EnemyDeadByPlayerCommand(EnemyGroup group, int count)
    : NpcCommand(TYPE_ENEMY_DEAD_BY_PLAYER, 4), m_group(group), m_count(count) {}

EnemyDeadByPlayerCommand::~EnemyDeadByPlayerCommand() {}

/* Passes the dynamic_pointer_cast<Npc> result directly to CallMessageEnemyDeadByPlayer, which
 * dereferences it unchecked when (m_count - 1) % 3 == 0. */
void EnemyDeadByPlayerCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(info);
        CallMessageEnemyDeadByPlayer(npc, m_group, m_count);
        m_flags |= FLAG_RECEIVED;
    }
}

const char *EnemyDeadByPlayerCommand::GetName() const {
    return "EnemyDeadByPlayer";
}

std::string EnemyDeadByPlayerCommand::GetDescription() const {
    char buf[0x40];
    sprintf(buf, " Group %d Count %d", m_group, m_count);
    return CharCommand::GetDescription() + buf;
}

} // namespace Npc
} // namespace Player
