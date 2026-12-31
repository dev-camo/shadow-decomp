#ifndef GAME_PLAYER_NPC_NPCVECTOR_H
#define GAME_PLAYER_NPC_NPCVECTOR_H

#include "boost/weak_ptr.hpp"

class CharInfo;

namespace Player {
namespace Npc {
namespace Vector {

/* Creates the Vector non-player character, registers it and returns its character info (name
 * inferred; Player::Npc::Spawn calls it for CHARACTER_VECTOR). The allocation is unchecked: when it
 * fails, the creation reads through a null pointer before the result could be tested. */
boost::weak_ptr<CharInfo> Spawn();

} // namespace Vector
} // namespace Npc
} // namespace Player

#endif
