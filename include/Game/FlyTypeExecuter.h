#ifndef GAME_FLYTYPEEXECUTER_H
#define GAME_FLYTYPEEXECUTER_H

#include "Game/Npc.h"
#include "Game/PlayerExecuter.h"
#include "Game/Task.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Npc {
namespace FlyType {

/* Player::Npc::FlyType::FlyTypeExecuter (class name from RTTI, with Task and Player::Executer as
 * its bases): the executer of a flying NPC, 0x58 bytes. Its constructor names the task
 * "Npc::FlyTypeExecuter" and makes fn_801EC308 the handler of the player's command unit at 0x21C.
 * Its Update calls the NPC's fn_80073AD0 and then Player::Executer's fn_800A7D78. The method
 * names are placeholders.
 *
 * The executer tests none of the following (addresses are USA (GUPE8P) ones): the NPC must be
 * live, with its command unit at 0x21C (loaded at 0x801EC9E4 in the constructor); Update and the
 * handler's id 0x11B use m_npc (loaded at 0x801EC590, 0x801EC34C and 0x801EC378), and
 * fn_8007363C reads the object at 0x290 of the NPC; and fn_80078D10, which the handler calls for
 * most ids (0x801EC338), uses the player's history at 0x250.
 *
 * The handler is registered with a raw this: the constructor assigns a boost::function bound to
 * this and fn_801EC308 to the function object at 0x4 of the NPC's command unit (call at
 * 0x801EC9EC). Neither the destructor (0x801EC5B4) nor Player::Executer's, which clears the
 * player's executer pointer at 0x22C, removes it, so commands must stop reaching the unit, or its
 * handler must be replaced, before the executer is destroyed; otherwise the unit calls a destroyed
 * executer. */
class FlyTypeExecuter : public Executer {
  public:
    FlyTypeExecuter(Task *parent, const boost::shared_ptr<Npc> &npc);
    virtual ~FlyTypeExecuter();
    /* Calls the NPC's fn_80073AD0 and Player::Executer's fn_800A7D78; dt is not read. */
    virtual void Update(float dt);

    /* The command handler (see the definition). */
    void fn_801EC308(CharCommand &command);

    /* The NPC that the constructor is given (the same object as m_player). */
    /* 0x50 */ boost::shared_ptr<Npc> m_npc;
};
CHECK_SIZEOF(FlyTypeExecuter, 0x58);

} // namespace FlyType
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates a Player::Npc::FlyType::FlyTypeExecuter for npc under parent and returns it
 * (placeholder name; the result type is inferred). */
Player::Executer *fn_801EC2B8(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &npc);
}

#endif
