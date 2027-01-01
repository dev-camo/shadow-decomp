#ifndef GAME_PLAYER_NPC_NPCOMEGAMOTION_H
#define GAME_PLAYER_NPC_NPCOMEGAMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Omega {
class MotionImpl;

/* Creates the Omega NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (name inferred). */
MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner);
} // namespace Omega
} // namespace Npc
} // namespace Player

#endif
