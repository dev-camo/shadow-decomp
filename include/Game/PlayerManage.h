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
 * fn_800AD298, which creates them, stores what PlayerManager::Register gave them. They are 0 and 1
 * before that. */
extern s32 g_player1Id;
extern s32 g_player2Id;

/* Signatures inferred from the original callers and bodies. */
extern "C" {
/* Respawns active players using the stage spawn data (USA 0x80176E84). */
void fn_80176E84(bool useOffset);
/* Returns true when charInfo resolves to a Player::PlayerBase with flag 0x12 set in
 * field_0xA8.field_0x0 (USA 0x800B77A0). */
bool fn_800B77A0(const boost::shared_ptr<CharInfo> &charInfo);
/* Resets/updates the player referenced by target when not expired (USA 0x800B7EF8; dereferences
 * target.lock() without a null check after checking expired()). */
void fn_800B7EF8(const boost::weak_ptr<CharInfo> &target);
}

#endif
