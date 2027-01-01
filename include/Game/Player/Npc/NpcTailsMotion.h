#ifndef GAME_PLAYER_NPC_NPCTAILSMOTION_H
#define GAME_PLAYER_NPC_NPCTAILSMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Tails {
class MotionImpl;

/* Creates the Tails NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (name inferred). */
MotionImpl *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner);
} // namespace Tails
} // namespace Npc
} // namespace Player

#endif
