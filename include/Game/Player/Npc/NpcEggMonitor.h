#ifndef GAME_PLAYER_NPC_NPCEGGMONITOR_H
#define GAME_PLAYER_NPC_NPCEGGMONITOR_H

#include "boost/weak_ptr.hpp"

class CharInfo;

namespace Player {
namespace Npc {
namespace EggMonitor {

/* Creates the EggMonitor non-player character, registers it and returns its character info (name
 * inferred; Player::Npc::Spawn calls it for CHARACTER_EGG_MONITOR). The allocation is unchecked:
 * when it fails, the creation reads through a null pointer before the result could be tested. */
boost::weak_ptr<CharInfo> Spawn();

} // namespace EggMonitor
} // namespace Npc
} // namespace Player

#endif
