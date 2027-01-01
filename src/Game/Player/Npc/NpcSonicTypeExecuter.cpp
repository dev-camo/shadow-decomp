/* Player::Npc::SonicType::SonicTypeExecuter (class name from RTTI; USA (GUPE8P)
 * 0x80072030..0x80072E68): the executer of a SonicType NPC. The file name is inferred from the
 * class, with the prefix Npc (see NpcBehaviorFirstMeet.cpp). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * The player's command handler is a boost::function object built with
 * boost::bind(&SonicTypeExecuter::OnCommand, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/Player/Npc/NpcSonicTypeExecuter.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerCommand.h"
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
 * - Each command but AccelerateInputCommand and AccelerateCommand is passed on to
 *   PlayerBase::AddHistoryCommand. A GetItemCommand goes to the player that the NPC follows
 *   (GetFollowTarget), when there is one, and is marked.
 * - The current behaviour's OnCommand.
 * - Player::Executer's OnCommand.
 * - DamageCommand changes to Damage, unless the status bit Invincible or InvincibleForTime is set
 *   or the behaviour is Damage already. JumpDashCommand changes to JumpDash. CancelBehaviorCommand
 *   and DeadCommand do nothing. All of these are marked.
 * - The command's own Execute, with the NPC.
 *
 * The NPC must have a behaviour when a DamageCommand comes (unchecked). */
void SonicTypeExecuter::OnCommand(CharCommand &command) {
    if (command.m_type != CharCommand::TYPE_ACCELERATE_INPUT &&
        command.m_type != CharCommand::TYPE_ACCELERATE) {
        m_player->AddHistoryCommand(command);
    }
    switch (command.m_type) {
    case PlayerCommand::TYPE_GET_ITEM:
        if (!m_npc->GetFollowTarget().expired()) {
            command.Execute(m_npc->GetFollowTarget());
            command.m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    if (m_behavior) {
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
    case PlayerCommand::TYPE_CANCEL_BEHAVIOR:
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_DAMAGE:
        if (!m_player->m_status.Test(PlayerStatus::Invincible) &&
            !m_player->m_status.Test(PlayerStatus::InvincibleForTime) &&
            m_behavior->m_id != Behavior::Type::Damage) {
            DamageCommand &damage = dynamic_cast<DamageCommand &>(command);
            ChangeBehavior(Behavior::InitializeArgsDamage(damage.m_direction));
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_DEAD:
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_JUMP_DASH:
        ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::JumpDash));
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    command.Execute(m_player->m_self);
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
