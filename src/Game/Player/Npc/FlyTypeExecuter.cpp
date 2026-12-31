/* Player::Npc::FlyType::FlyTypeExecuter (class name from RTTI): the executer of a flying NPC.
 * The file name is inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The player's command handler is a boost::function object built with
 * boost::bind(&FlyTypeExecuter::OnCommand, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/Player/Npc/FlyTypeExecuter.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerCommand.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

namespace Player {
namespace Npc {
namespace FlyType {

FlyTypeExecuter::FlyTypeExecuter(Task *parent, const boost::shared_ptr<Npc> &npc)
    : Executer(parent, npc), m_npc(npc) {
    m_name = "Npc::FlyTypeExecuter";
    m_player->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&FlyTypeExecuter::OnCommand, this, _1));
}

FlyTypeExecuter::~FlyTypeExecuter() {}

void FlyTypeExecuter::Update(float) {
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
 * - DamageCommand asks for Damage, which changes nothing: FlyTypeBehaviorFactory does not make that
 *   behaviour. CancelBehaviorCommand and DeadCommand do nothing. All three are marked.
 * - The command's own Execute, with the NPC. */
void FlyTypeExecuter::OnCommand(CharCommand &command) {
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
    case CharCommand::TYPE_DAMAGE: {
        DamageCommand &damage = dynamic_cast<DamageCommand &>(command);
        ChangeBehavior(Behavior::InitializeArgsDamage(damage.m_direction));
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case CharCommand::TYPE_DEAD:
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    command.Execute(m_player->m_self);
    /* Every step is followed by the same test, the last one included: the original loads the
     * flags and tests the bit after the last call too (USA (GUPE8P) 0x801EC504-0x801EC508), with
     * nothing left to skip. Player::Shadow::ShadowExecuter's handler has the same shape (the test
     * after its last call at USA 0x800AF8C8). */
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }
}

Executer *CreateExecuter(Task *parent, const boost::shared_ptr<Npc> &npc) {
    return new FlyTypeExecuter(parent, npc);
}

} // namespace FlyType
} // namespace Npc
} // namespace Player

namespace boost {

/* The handler that boost/throw_exception.hpp leaves to the program when exceptions are off. The
 * game ignores the error: callers go on after it returns (the bad_alloc of a shared pointer to a
 * CollisionResult at USA (GUPE8P) 0x801C7800). Defined last here so that it is emitted first, at
 * USA 0x801EC2B4, directly before this file's other code; a file of its own would have the same
 * layout. */
void throw_exception(std::exception const &) {}

} // namespace boost
