#ifndef GAME_SONICTYPEEXECUTER_H
#define GAME_SONICTYPEEXECUTER_H

#include "Game/Npc.h"
#include "Game/NpcSonicType.h"
#include "Game/PlayerExecuter.h"
#include "Game/Task.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Npc {
namespace SonicType {

/* Player::Npc::SonicType::SonicTypeExecuter (class name from RTTI): the executer of the Sonic-type
 * NPCs, 0x58 bytes. Its constructor makes OnCommand the handler of the NPC's command unit. Nothing
 * takes the handler out of the unit again, so the unit must not get a command after the executer is
 * gone (unchecked). The names of the functions are inferred. */
class SonicTypeExecuter : public Executer {
  public:
    SonicTypeExecuter(Task *parent, const boost::shared_ptr<Npc> &npc);
    virtual ~SonicTypeExecuter();
    /* Calls the NPC's own update (fn_80073AD0) and then UpdatePlayer. dt is not read. */
    virtual void Update(float dt);

    /* The command handler (see the definition). */
    void OnCommand(CharCommand &command);

    /* The NPC that the constructor is given (the same object as m_player). */
    /* 0x50 */ boost::shared_ptr<Npc> m_npc;
};
CHECK_SIZEOF(SonicTypeExecuter, 0x58);

} // namespace SonicType
} // namespace Npc
} // namespace Player

#endif
