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
#include "Game/CharCommonCommand.h"
#include "Game/Player.h"
#include "Game/PlayerBehavior.h"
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
    m_npc->Update();
    UpdatePlayer();
}

/* Handles a command that was sent to the NPC, in these steps. The command is done once a step has
 * marked it as received:
 * - Each command but AccelerateInputCommand (1) and AccelerateCommand (6) is passed on to
 *   PlayerBase::AddHistoryCommand. A GetItemCommand (0x11B) goes to the player that the NPC follows
 *   (GetFollowTarget), when there is one, and is marked.
 * - The current behaviour's OnCommand.
 * - Player::Executer's OnCommand.
 * - DamageCommand (7) changes to Damage, unless the status bit Invincible or InvincibleForTime is
 *   set or the behaviour is Damage already. JumpDashCommand (0x108) changes to JumpDash.
 *   CancelBehaviorCommand (0x101) and DeadCommand (8) do nothing. All of these are marked.
 * - The command's own function (fn_801D9CFC), with the NPC.
 *
 * The NPC must have a behaviour when a DamageCommand comes (unchecked). */
void SonicTypeExecuter::OnCommand(CharCommand &command) {
    if (command.m_type != 1 && command.m_type != 6) {
        m_player->AddHistoryCommand();
    }
    switch (command.m_type) {
    case 0x11B:
        if (!m_npc->GetFollowTarget().expired()) {
            command.fn_801D9CFC(m_npc->GetFollowTarget());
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
