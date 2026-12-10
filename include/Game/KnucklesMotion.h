#ifndef GAME_KNUCKLESMOTION_H
#define GAME_KNUCKLESMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Knuckles {
class MotionImpl;
} // namespace Knuckles
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates the Knuckles NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (placeholder name). */
Player::Npc::Knuckles::MotionImpl *fn_8020D394(Task *parent,
                                               const boost::shared_ptr<Player::Npc::Npc> &owner);
}

#endif
