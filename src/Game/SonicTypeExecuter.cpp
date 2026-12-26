/* Player::Npc::SonicType::SonicTypeExecuter (class name from RTTI; USA (GUPE8P)
 * 0x80072030..0x80072E68): the executer of a SonicType NPC. The file name is inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The player's command handler is a boost::function object built with
 * boost::bind(&SonicTypeExecuter::OnCommand, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/SonicTypeExecuter.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/Player.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerCommands.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

namespace Player {
namespace Npc {
namespace SonicType {

SonicTypeExecuter::SonicTypeExecuter(Task *parent, const boost::shared_ptr<Npc> &npc)
    : Executer(parent, npc), m_npc(npc) {
    m_name = "Npc::SonicTypeExecuter";
    m_player->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&SonicTypeExecuter::OnCommand, this, _1));
}

SonicTypeExecuter::~SonicTypeExecuter() {}

void SonicTypeExecuter::Update(float) {
    m_npc->fn_80073AD0();
    UpdatePlayer();
}

/* Handles a command in steps, returning before each step after the first when the command is marked
 * as received:
 * - for every command except ids 1 and 6 it first calls PlayerBase::AddHistoryCommand for the
 *   player, and for id 0x11B, when the weak pointer that the NPC's fn_8007363C returns has not
 *   expired, it calls the command's fn_801D9CFC with that pointer and marks it;
 * - the current behaviour's OnCommand, when there is a current behaviour;
 * - Player::Executer's OnCommand;
 * - ids 7, 8, 0x101 and 0x108 mark the command: id 7 (DamageCommand) first passes ChangeBehavior
 *   InitializeArgsDamage (id 0x1E) with the command's vector at 0x18 when the status bits
 *   Invincible and InvincibleForTime are clear and m_behavior->m_id != 0x1E; id 0x108 passes
 *   ChangeBehavior InitializeArgs(6);
 * - the command's fn_801D9CFC with the player's m_self.
 * A command with id 7 that passes the flag and behaviour-id checks must be a DamageCommand or
 * derived from it: the handler casts it with a reference dynamic_cast (__dynamic_cast with its
 * reference flag, called at USA (GUPE8P) 0x80072244) whose result it uses without a test. */
void SonicTypeExecuter::OnCommand(CharCommand &command) {
    if (command.m_type != 1 && command.m_type != 6) {
        m_player->AddHistoryCommand();
    }
    switch (command.m_type) {
    case 0x11B:
        if (!m_npc->fn_8007363C().expired()) {
            command.fn_801D9CFC(m_npc->fn_8007363C());
            command.m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    if (m_behavior.get() != 0) {
        boost::shared_ptr<Behavior::Behavior> behavior = m_behavior;
        behavior->OnCommand(&command);
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    Executer::OnCommand(&command);
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    switch (command.m_type) {
    case 0x101:
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 7:
        if (!m_player->m_status.Test(PlayerStatus::Invincible) &&
            !m_player->m_status.Test(PlayerStatus::InvincibleForTime) &&
            m_behavior->m_id != Behavior::Type::Damage) {
            DamageCommand &damage = dynamic_cast<DamageCommand &>(command);
            ChangeBehavior(Behavior::InitializeArgsDamage(damage.field_0x18));
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 8:
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x108:
        ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::JumpDash));
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    command.fn_801D9CFC(m_player->m_self);
    /* Every step is followed by the same test, the last one included (USA (GUPE8P)
     * 0x8007230C-0x80072310), matching FlyTypeExecuter and ShadowExecuter. */
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }
}

Executer *CreateExecuter(Task *parent, const boost::shared_ptr<Npc> &npc) {
    return new SonicTypeExecuter(parent, npc);
}

} // namespace SonicType
} // namespace Npc
} // namespace Player
