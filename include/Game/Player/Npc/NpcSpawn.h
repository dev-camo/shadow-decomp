#ifndef GAME_PLAYER_NPC_NPCSPAWN_H
#define GAME_PLAYER_NPC_NPCSPAWN_H

#include "boost/weak_ptr.hpp"

class CharInfo;

namespace Player {
namespace Npc {

/* Creates the NPC of a character from CHARACTER_SONIC to CHARACTER_DOOMS_EYE through the Spawn
 * function of its own file, for example Player::Npc::Sonic::Spawn, and returns it. For any other
 * character it returns an empty pointer (name inferred). */
boost::weak_ptr<CharInfo> Spawn(int character);

} // namespace Npc
} // namespace Player

#endif
