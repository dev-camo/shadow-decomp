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

/* Player::Npc::FlyType::FlyTypeExecuter (class name from RTTI): the executer of the flying NPCs,
 * 0x58 bytes. Its constructor makes OnCommand the handler of the NPC's command unit. Nothing takes
 * the handler out of the unit again, so the unit must not get a command after the executer is gone
 * (unchecked). The names of the functions are inferred. */
class FlyTypeExecuter : public Executer {
  public:
    FlyTypeExecuter(Task *parent, const boost::shared_ptr<Npc> &npc);
    virtual ~FlyTypeExecuter();
    /* Calls the NPC's own update (fn_80073AD0) and then UpdatePlayer. dt is not read. */
    virtual void Update(float dt);

    /* The command handler (see the definition). */
    void OnCommand(CharCommand &command);

    /* The NPC that the constructor is given (the same object as m_player). */
    /* 0x50 */ boost::shared_ptr<Npc> m_npc;
};
CHECK_SIZEOF(FlyTypeExecuter, 0x58);

/* Creates a Player::Npc::FlyType::FlyTypeExecuter for npc under parent and returns it (name and
 * result type inferred). */
Executer *CreateExecuter(Task *parent, const boost::shared_ptr<Npc> &npc);

} // namespace FlyType
} // namespace Npc
} // namespace Player

#endif
