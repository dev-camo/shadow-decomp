/* Game/NpcCommand.cpp (file name inferred from Player::Npc::NpcCommand, HideCommand, ShowCommand,
 * and EnemyDeadByPlayerCommand from RTTI; USA (GUPE8P) 0x80072E68..0x800735D0). */
#include "Game/Npc.h"
#include "Game/CharCommonCommand.h"
#include "Game/NpcCommand.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerController.h"
#include "Game/NpcMessage.h"
#include <cstdio>

namespace Player {
namespace Npc {

NpcCommand::NpcCommand(u16 id, int priority) : CharCommand(id, priority) {}

NpcCommand::~NpcCommand() {}

HideCommand::HideCommand() : NpcCommand(0x401, 4) {}

HideCommand::~HideCommand() {}

/* Assumes a locked receiver is an Npc (dynamic_pointer_cast result is dereferenced unchecked). */
void HideCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(info);
        if (npc->IsActive()) {
            npc->SetActive(false);
            npc->Disappear();
        }
        m_flags |= FLAG_RECEIVED;
    }
}

const char *HideCommand::fn_801D9CA8() const {
    return "Hide";
}

ShowCommand::ShowCommand(Reason reason, int priority)
    : NpcCommand(0x402, priority), m_reason(reason) {}

ShowCommand::~ShowCommand() {}

/* Assumes a locked receiver is an Npc with non-null m_controller (both dereferenced unchecked). */
void ShowCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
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

const char *ShowCommand::fn_801D9CA8() const {
    return "Show";
}

EnemyDeadByPlayerCommand::EnemyDeadByPlayerCommand(EnemyGroup group, int count)
    : NpcCommand(0x403, 4), m_group(group), m_count(count) {}

EnemyDeadByPlayerCommand::~EnemyDeadByPlayerCommand() {}

/* Passes the dynamic_pointer_cast<Npc> result directly to CallMessageEnemyDeadByPlayer, which
 * dereferences it unchecked when (m_count - 1) % 3 == 0. */
void EnemyDeadByPlayerCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(info);
        CallMessageEnemyDeadByPlayer(npc, m_group, m_count);
        m_flags |= FLAG_RECEIVED;
    }
}

const char *EnemyDeadByPlayerCommand::fn_801D9CA8() const {
    return "EnemyDeadByPlayer";
}

std::string EnemyDeadByPlayerCommand::fn_801D9CB0() const {
    char buf[0x40];
    sprintf(buf, " Group %d Count %d", m_group, m_count);
    return CharCommand::fn_801D9CB0() + buf;
}

} // namespace Npc
} // namespace Player
