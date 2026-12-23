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

/* Player::Npc::SonicType::SonicTypeExecuter (class name from RTTI, with Task and Player::Executer
 * as its bases): the executer of a SonicType NPC, 0x58 bytes. Its constructor names the task
 * "Npc::SonicTypeExecuter" and installs fn_80072080 as the handler of the player's command unit at
 * 0x21C. Its Update calls the NPC's fn_80073AD0 and then Player::Executer's fn_800A7D78. The
 * method names are placeholders.
 *
 * The executer tests none of the following (addresses are USA (GUPE8P) ones): the NPC must be
 * live, with its command unit at 0x21C (loaded at 0x80072980 in the constructor); Update and the
 * handler's id 0x11B use m_npc (loaded at 0x80072524, 0x800720C4 and 0x800720F0), and fn_8007363C
 * reads the object at 0x290 of the NPC; fn_80078D10, which the handler calls for most ids
 * (0x800720B0), uses the player's history at 0x250; and id 7 reads m_behavior->m_id without a null
 * check (0x80072220) when PlayerStatus::Invincible and bit 0x18 of m_player->field_0xA8 are clear.
 *
 * The handler is registered with a raw this: the constructor assigns a boost::function bound to
 * this and fn_80072080 to the function object at 0x4 of the NPC's command unit (call at
 * 0x80072988). Neither the destructor (0x80072548) nor Player::Executer's removes it, so commands
 * must stop reaching the unit, or its handler must be replaced, before the executer is destroyed;
 * otherwise the unit calls a destroyed executer. */
class SonicTypeExecuter : public Executer {
  public:
    SonicTypeExecuter(Task *parent, const boost::shared_ptr<Npc> &npc);
    virtual ~SonicTypeExecuter();
    /* Calls the NPC's fn_80073AD0 and Player::Executer's fn_800A7D78; dt is not read. */
    virtual void Update(float dt);

    /* The command handler (see the definition). */
    void fn_80072080(CharCommand &command);

    /* The NPC that the constructor is given (the same object as m_player). */
    /* 0x50 */ boost::shared_ptr<Npc> m_npc;
};
CHECK_SIZEOF(SonicTypeExecuter, 0x58);

} // namespace SonicType
} // namespace Npc
} // namespace Player

#endif
