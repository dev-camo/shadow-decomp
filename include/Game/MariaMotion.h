#ifndef GAME_MARIAMOTION_H
#define GAME_MARIAMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Maria {
class MotionImpl;
} // namespace Maria
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates the Maria NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (placeholder name). */
Player::Npc::Maria::MotionImpl *fn_80211AA4(Task *parent,
                                            const boost::shared_ptr<Player::Npc::Npc> &owner);
}

#endif
