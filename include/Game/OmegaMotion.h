#ifndef GAME_OMEGAMOTION_H
#define GAME_OMEGAMOTION_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
namespace Omega {
class MotionImpl;
} // namespace Omega
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates the Omega NPC's motion task for owner under parent and returns it, or null when the
 * allocation fails (placeholder name). */
Player::Npc::Omega::MotionImpl *fn_802142A4(Task *parent,
                                            const boost::shared_ptr<Player::Npc::Npc> &owner);
}

#endif
