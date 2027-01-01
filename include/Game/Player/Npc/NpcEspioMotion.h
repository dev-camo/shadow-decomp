#ifndef GAME_PLAYER_NPC_NPCESPIOMOTION_H
#define GAME_PLAYER_NPC_NPCESPIOMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Espio {
class MotionImpl;

/* Creates the Espio NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (name inferred). */
MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner);
} // namespace Espio
} // namespace Npc
} // namespace Player

#endif
