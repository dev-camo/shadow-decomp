/* The filename is inferred from the Player::PlayerManageUnit RTTI name. */
#ifndef GAME_PLAYERMANAGE_H
#define GAME_PLAYERMANAGE_H

#include "Game/fn_8040_vector_types.h"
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

/* Signatures inferred from the original callers and bodies. */
extern "C" {
/* Respawns active players using the stage spawn data (USA 0x80176E84). */
void fn_80176E84(bool useOffset);
}

#endif
