/* Player::Npc::FlyType::FlyTypeExecuter (class name from RTTI): the executer of a flying NPC.
 * The file name is inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The player's command handler is a boost::function object built with
 * boost::bind(&FlyTypeExecuter::fn_801EC308, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/FlyTypeExecuter.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerCommands.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

namespace Player {
namespace Npc {
namespace FlyType {

FlyTypeExecuter::FlyTypeExecuter(Task *parent, const boost::shared_ptr<Npc> &npc)
    : Executer(parent, npc), m_npc(npc) {
    m_name = "Npc::FlyTypeExecuter";
    m_player->field_0x21C->m_handler =
        CharCommandHandler(boost::bind(&FlyTypeExecuter::fn_801EC308, this, _1));
}

FlyTypeExecuter::~FlyTypeExecuter() {}

void FlyTypeExecuter::Update(float) {
    m_npc->fn_80073AD0();
    fn_800A7D78();
}

/* Handles a command in steps, and before each step after the first returns when the command is
 * marked as received:
 * - for every command except ids 1 and 6 it first calls fn_80078D10 for the player, and for id
 *   0x11B, when the weak pointer that the NPC's fn_8007363C returns has not expired, it calls the
 *   command's fn_801D9CFC with that pointer and marks it;
 * - the current behaviour's fn_80072420, when there is a current behaviour;
 * - Player::Executer's fn_800A78FC;
 * - ids 7, 8 and 0x101 mark the command; id 7 (DamageCommand) first passes fn_800A7F14
 *   InitializeArgsDamage (id 0x1E) with the command's vector at 0x18;
 * - the command's fn_801D9CFC with the player's weak pointer at 0x260.
 * Commands with other ids are not marked by the last switch and reach the last step unless they
 * were marked on arrival or by an earlier step.
 * A command with id 7 that gets to the last switch must be a DamageCommand or derived from it: the
 * id does not establish its dynamic type, and the handler casts it with a reference dynamic_cast
 * (__dynamic_cast with its reference flag, called at USA (GUPE8P) 0x801EC480) whose result it uses
 * without a test. When the cast fails, the runtime throws (__throw at 0x803A0CF4) and the handler
 * does not catch it. */
void FlyTypeExecuter::fn_801EC308(CharCommand &command) {
    if (command.m_type != 1 && command.m_type != 6) {
        m_player->fn_80078D10();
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
        behavior->fn_80072420(&command);
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    fn_800A78FC(&command);
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    switch (command.m_type) {
    case 0x101:
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 7: {
        DamageCommand &damage = dynamic_cast<DamageCommand &>(command);
        fn_800A7F14(Behavior::InitializeArgsDamage(damage.field_0x18));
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

    command.fn_801D9CFC(m_player->field_0x260);
    /* Every step is followed by the same test, the last one included: the original loads the
     * flags and tests the bit after the last call too (USA (GUPE8P) 0x801EC504-0x801EC508), with
     * nothing left to skip. Player::Shadow::ShadowExecuter's handler has the same shape (the test
     * after its last call at USA 0x800AF8C8). */
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }
}

} // namespace FlyType
} // namespace Npc
} // namespace Player

Player::Executer *fn_801EC2B8(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &npc) {
    return new Player::Npc::FlyType::FlyTypeExecuter(parent, npc);
}

namespace boost {

/* The handler that boost/throw_exception.hpp leaves to the program when exceptions are off.
 * The game ignores the error: callers go on after it returns (fn_801C778C's bad_alloc at USA
 * (GUPE8P) 0x801C7800). Defined last here so that it is emitted first, at USA 0x801EC2B4,
 * directly before this file's other code; a file of its own would have the same layout. */
void throw_exception(std::exception const &) {}

} // namespace boost
