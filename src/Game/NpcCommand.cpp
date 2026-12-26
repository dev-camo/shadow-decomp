/* Game/NpcCommand.cpp (file name inferred from Player::Npc::NpcCommand, HideCommand, ShowCommand,
 * and EnemyDeadByPlayerCommand from RTTI; USA (GUPE8P) 0x80072E68..0x800735D0). */
#include "Game/Npc.h"
#include "Game/PlayerCommands.h"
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
        if (npc->fn_80073708()) {
            npc->fn_80073730(false);
            npc->fn_80073964();
        }
        m_flags |= FLAG_RECEIVED;
    }
}

const char *HideCommand::fn_801D9CA8() const {
    return "Hide";
}

ShowCommand::ShowCommand(int arg0, int priority) : NpcCommand(0x402, priority), field_0x14(arg0) {}

ShowCommand::~ShowCommand() {}

/* Assumes a locked receiver is an Npc with non-null m_controller (both dereferenced unchecked). */
void ShowCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(info);
        switch (field_0x14) {
        case 0:
            npc->m_controller->ChangeControl(Control::InitializeArgs(Control::Type::Npc));
            npc->fn_8007393C();
            break;
        case 1:
            if (!npc->fn_80073708() && npc->fn_800736E4()) {
                npc->fn_80073730(true);
                npc->m_controller->ChangeControl(Control::InitializeArgs(Control::Type::Restart));
                CallMessageShowNpc(boost::weak_ptr<PlayerBase>(npc));
            }
            break;
        case 2:
            if (npc->fn_800736E4()) {
                npc->fn_80073730(true);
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

EnemyDeadByPlayerCommand::EnemyDeadByPlayerCommand(int arg0, int arg1)
    : NpcCommand(0x403, 4), field_0x14(arg0), field_0x18(arg1) {}

EnemyDeadByPlayerCommand::~EnemyDeadByPlayerCommand() {}

/* Passes the dynamic_pointer_cast<Npc> result directly to CallMessageEnemyDeadByPlayer, which
 * dereferences it unchecked when (field_0x18 - 1) % 3 == 0. */
void EnemyDeadByPlayerCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(info);
        CallMessageEnemyDeadByPlayer(npc, field_0x14, field_0x18);
        m_flags |= FLAG_RECEIVED;
    }
}

const char *EnemyDeadByPlayerCommand::fn_801D9CA8() const {
    return "EnemyDeadByPlayer";
}

std::string EnemyDeadByPlayerCommand::fn_801D9CB0() const {
    char buf[0x40];
    sprintf(buf, " Group %d Count %d", field_0x14, field_0x18);
    return CharCommand::fn_801D9CB0() + buf;
}

} // namespace Npc
} // namespace Player
