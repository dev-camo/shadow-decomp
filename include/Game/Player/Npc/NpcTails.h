#ifndef GAME_PLAYER_NPC_NPCTAILS_H
#define GAME_PLAYER_NPC_NPCTAILS_H

#include "boost/weak_ptr.hpp"

class CharInfo;

namespace Player {
namespace Npc {
namespace Tails {

/* Creates the Tails non-player character, registers it and returns its character info (name
 * inferred; Player::Npc::Spawn calls it for CHARACTER_TAILS). The allocation is unchecked: when it
 * fails, the creation reads through a null pointer before the result could be tested. */
boost::weak_ptr<CharInfo> Spawn();

} // namespace Tails
} // namespace Npc
} // namespace Player

#endif
