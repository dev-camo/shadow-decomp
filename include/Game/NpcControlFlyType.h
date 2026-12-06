#ifndef GAME_NPCCONTROLFLYTYPE_H
#define GAME_NPCCONTROLFLYTYPE_H

#include "Game/PlayerControl.h"
#include "boost/shared_ptr.hpp"

/* Allocates the control of Game/NpcControlFlyType.cpp (NpcFlyType, in that file's unnamed
 * namespace) for the player and constructs it only when the allocation succeeds; returns the
 * result, which is null when it fails (behaviour from its body; the original name is unknown).
 * The control factory at USA (GUPE8P) 0x802965E4 calls it. */
Player::Control::ControlBase *fn_801F326C(const boost::shared_ptr<Player::PlayerBase> &player);

#endif
