#ifndef GAME_PLAYER_NPC_NPCWATCH_H
#define GAME_PLAYER_NPC_NPCWATCH_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
} // namespace Npc
} // namespace Player

namespace NpcWatch {

/* Creates the task that takes npc out of the list of NpcManager when it is destroyed (name
 * inferred). The NPCs put it under the Controller root and store it in m_watchTask. */
Task *Create(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &npc);

} // namespace NpcWatch

#endif
