#ifndef GAME_PLAYER_NPC_NPCDOOMSEYEMOTION_H
#define GAME_PLAYER_NPC_NPCDOOMSEYEMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace DoomsEye {
class MotionImpl;

/* Creates the DoomsEye NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (name inferred). */
MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner);
} // namespace DoomsEye
} // namespace Npc
} // namespace Player

#endif
