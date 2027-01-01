#ifndef GAME_PLAYER_NPC_NPCEGGMONITORMOTION_H
#define GAME_PLAYER_NPC_NPCEGGMONITORMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace EggMonitor {
class MotionImpl;

/* Creates the EggMonitor NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (name inferred). */
MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner);
} // namespace EggMonitor
} // namespace Npc
} // namespace Player

#endif
