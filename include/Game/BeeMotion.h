#ifndef GAME_BEEMOTION_H
#define GAME_BEEMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Bee {
class MotionImpl;
} // namespace Bee
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates the Bee NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (placeholder name). */
Player::Npc::Bee::MotionImpl *fn_80218FD0(Task *parent,
                                          const boost::shared_ptr<Player::Npc::Npc> &owner);
}

#endif
