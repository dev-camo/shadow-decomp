#ifndef GAME_PLAYER_NPC_NPCBEEMOTION_H
#define GAME_PLAYER_NPC_NPCBEEMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Bee {
class MotionImpl;

/* Creates the Bee NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (name inferred). */
MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner);
} // namespace Bee
} // namespace Npc
} // namespace Player

#endif
