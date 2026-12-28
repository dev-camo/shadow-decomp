/* Player::Npc::FlyType::FlyTypeExecuter (class name from RTTI): the executer of a flying NPC.
 * The file name is inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The player's command handler is a boost::function object built with
 * boost::bind(&FlyTypeExecuter::OnCommand, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/FlyTypeExecuter.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharCommonCommand.h"
#include "Game/PlayerBehavior.h"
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
 * - Each command but AccelerateInputCommand (1) and AccelerateCommand (6) is passed on to
 *   PlayerBase::AddHistoryCommand. A GetItemCommand (0x11B) goes to the player that the NPC follows
 *   (GetFollowTarget), when there is one, and is marked.
 * - The current behaviour's OnCommand.
 * - Player::Executer's OnCommand.
 * - DamageCommand (7) asks for Damage, which changes nothing: FlyTypeBehaviorFactory does not make
 *   that behaviour. CancelBehaviorCommand (0x101) and DeadCommand (8) do nothing. All three are
 *   marked.
 * - The command's own function (fn_801D9CFC), with the NPC. */
void FlyTypeExecuter::OnCommand(CharCommand &command) {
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
    case 7: {
        DamageCommand &damage = dynamic_cast<DamageCommand &>(command);
        ChangeBehavior(Behavior::InitializeArgsDamage(damage.field_0x18));
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case 8:
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    command.fn_801D9CFC(m_player->m_self);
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

/* The handler that boost/throw_exception.hpp leaves to the program when exceptions are off.
 * The game ignores the error: callers go on after it returns (fn_801C778C's bad_alloc at USA
 * (GUPE8P) 0x801C7800). Defined last here so that it is emitted first, at USA 0x801EC2B4,
 * directly before this file's other code; a file of its own would have the same layout. */
void throw_exception(std::exception const &) {}

} // namespace boost
