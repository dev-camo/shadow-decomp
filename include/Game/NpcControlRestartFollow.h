#ifndef GAME_NPCCONTROLRESTARTFOLLOW_H
#define GAME_NPCCONTROLRESTARTFOLLOW_H

#include "Game/PlayerControl.h"
#include "boost/shared_ptr.hpp"

/* Allocates the control of Game/NpcControlRestartFollow.cpp (NpcRestartFollow, in that file's
 * unnamed namespace) for player and constructs it only when the allocation succeeds; returns the
 * result, which is null when it fails (behaviour from its body; called at USA (GUPE8P) 0x80296724
 * and 0x802973D0; the original name is unknown). */
Player::Control::ControlBase *fn_8006D268(const boost::shared_ptr<Player::PlayerBase> &player);

#endif
