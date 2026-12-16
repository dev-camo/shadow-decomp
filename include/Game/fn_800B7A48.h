#ifndef GAME_FN_800B7A48_H
#define GAME_FN_800B7A48_H

#include "boost/shared_ptr.hpp"

class CharInfo;

/* Casts chara to Player::PlayerBase (fn_80074630) and returns bit 6 of the player's bit set at
 * 0xA8 (fn_8006CD78), or false when chara is not a player (0x800B7A48, USA (GUPE8P); behaviour
 * from its body, name a placeholder). Its only caller is the EggShadowAndroid AI's Jump state. */
extern "C" bool fn_800B7A48(const boost::shared_ptr<CharInfo> &chara);

#endif
