#ifndef GAME_NPCCONTROLNOCONTROL_H
#define GAME_NPCCONTROLNOCONTROL_H

#include "Game/PlayerControl.h"
#include "boost/shared_ptr.hpp"

/* Allocates the control of Game/NpcControlNoControl.cpp (NpcNoControl, in that file's unnamed
 * namespace) for player and constructs it only when the allocation succeeds; returns the result,
 * which is null when it fails (behaviour from its body; the original name is unknown). */
Player::Control::ControlBase *fn_8006D150(const boost::shared_ptr<Player::PlayerBase> &player);

#endif
