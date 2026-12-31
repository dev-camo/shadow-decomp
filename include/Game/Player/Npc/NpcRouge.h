#ifndef GAME_PLAYER_NPC_NPCROUGE_H
#define GAME_PLAYER_NPC_NPCROUGE_H

#include "boost/weak_ptr.hpp"

class CharInfo;

namespace Player {
namespace Npc {
namespace Rouge {

/* Creates the Rouge non-player character, registers it and returns its character info (name
 * inferred; Player::Npc::Spawn calls it for CHARACTER_ROUGE). The allocation is unchecked: when it
 * fails, the creation reads through a null pointer before the result could be tested. */
boost::weak_ptr<CharInfo> Spawn();

} // namespace Rouge
} // namespace Npc
} // namespace Player

#endif
