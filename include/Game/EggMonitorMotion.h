#ifndef GAME_EGGMONITORMOTION_H
#define GAME_EGGMONITORMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace EggMonitor {
class MotionImpl;
} // namespace EggMonitor
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates the EggMonitor NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (placeholder name). */
Player::Npc::EggMonitor::MotionImpl *fn_801FD67C(Task *parent,
                                                 const boost::shared_ptr<Player::Npc::Npc> &owner);
}

#endif
