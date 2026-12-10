#ifndef GAME_DOOMSEYEMOTION_H
#define GAME_DOOMSEYEMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace DoomsEye {
class MotionImpl;
} // namespace DoomsEye
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates the DoomsEye NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (placeholder name). */
Player::Npc::DoomsEye::MotionImpl *fn_801ECC98(Task *parent,
                                               const boost::shared_ptr<Player::Npc::Npc> &owner);
}

#endif
