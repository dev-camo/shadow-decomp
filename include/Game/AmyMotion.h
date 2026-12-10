#ifndef GAME_AMYMOTION_H
#define GAME_AMYMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Amy {
class MotionImpl;
} // namespace Amy
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates the Amy NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (placeholder name). */
Player::Npc::Amy::MotionImpl *fn_8021A184(Task *parent,
                                          const boost::shared_ptr<Player::Npc::Npc> &owner);
}

#endif
