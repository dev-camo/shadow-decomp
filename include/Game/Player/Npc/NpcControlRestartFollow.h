#ifndef GAME_PLAYER_NPC_NPCCONTROLRESTARTFOLLOW_H
#define GAME_PLAYER_NPC_NPCCONTROLRESTARTFOLLOW_H

#include "Game/Player/PlayerControl.h"
#include "boost/shared_ptr.hpp"

namespace Player {
namespace Npc {

/* Returns a new NpcRestartFollow (NpcControlRestartFollow.cpp) for the player (name
 * inferred). */
Control::ControlBase *CreateRestartFollow(const boost::shared_ptr<PlayerBase> &player);

} // namespace Npc
} // namespace Player

#endif
