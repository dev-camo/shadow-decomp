#ifndef GAME_ESPIOMOTION_H
#define GAME_ESPIOMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Espio {
class MotionImpl;
} // namespace Espio
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates the Espio NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (placeholder name). */
Player::Npc::Espio::MotionImpl *fn_8021559C(Task *parent,
                                            const boost::shared_ptr<Player::Npc::Npc> &owner);
}

#endif
