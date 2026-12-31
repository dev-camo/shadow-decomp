/* The filename is inferred from the Player::PlayerManageUnit RTTI name. */
#ifndef GAME_PLAYER_PLAYERMANAGE_H
#define GAME_PLAYER_PLAYERMANAGE_H

#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>

class CharInfo;
namespace Player {
class Player;
}

/* The ids of the first and of the second player (names inferred), for PlayerManager::GetPlayer:
 * Player::Shadow::Spawn, which creates them, stores what PlayerManager::Register gave them. They
 * are 0 and 1 before that. */
extern s32 g_player1Id;
extern s32 g_player2Id;

#endif
