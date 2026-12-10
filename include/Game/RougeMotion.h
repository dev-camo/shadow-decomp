#ifndef GAME_ROUGEMOTION_H
#define GAME_ROUGEMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Rouge {
class MotionImpl;
} // namespace Rouge
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates the Rouge NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (placeholder name). */
Player::Npc::Rouge::MotionImpl *fn_80217CCC(Task *parent,
                                            const boost::shared_ptr<Player::Npc::Npc> &owner);
}

#endif
