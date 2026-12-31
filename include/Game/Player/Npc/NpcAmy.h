#ifndef GAME_PLAYER_NPC_NPCAMY_H
#define GAME_PLAYER_NPC_NPCAMY_H

#include "boost/weak_ptr.hpp"

class CharInfo;

namespace Player {
namespace Npc {
namespace Amy {

/* Creates the Amy non-player character, registers it and returns its character info (name inferred;
 * Player::Npc::Spawn calls it for CHARACTER_AMY). The allocation is unchecked: when it fails, the
 * creation reads through a null pointer before the result could be tested. */
boost::weak_ptr<CharInfo> Spawn();

} // namespace Amy
} // namespace Npc
} // namespace Player

#endif
