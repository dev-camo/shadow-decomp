#ifndef GAME_PLAYER_NPC_NPCKNUCKLESMOTION_H
#define GAME_PLAYER_NPC_NPCKNUCKLESMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Knuckles {
class MotionImpl;

/* Creates the Knuckles NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (name inferred). */
MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner);
} // namespace Knuckles
} // namespace Npc
} // namespace Player

#endif
