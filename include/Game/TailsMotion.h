#ifndef GAME_TAILSMOTION_H
#define GAME_TAILSMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Tails {
class MotionImpl;
} // namespace Tails
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates the Tails NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (placeholder name). */
Player::Npc::Tails::MotionImpl *fn_80212E0C(Task *parent,
                                            const boost::shared_ptr<Player::Npc::Npc> &owner);
}

#endif
