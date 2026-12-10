#ifndef GAME_VECTORMOTION_H
#define GAME_VECTORMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Vector {
class MotionImpl;
} // namespace Vector
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates the Vector NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (placeholder name). */
Player::Npc::Vector::MotionImpl *fn_80216934(Task *parent,
                                             const boost::shared_ptr<Player::Npc::Npc> &owner);
}

#endif
