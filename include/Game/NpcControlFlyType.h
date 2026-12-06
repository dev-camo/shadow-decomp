#ifndef GAME_NPCCONTROLFLYTYPE_H
#define GAME_NPCCONTROLFLYTYPE_H

#include "Game/PlayerControl.h"
#include "boost/shared_ptr.hpp"

/* Allocates the control of Game/NpcControlFlyType.cpp (NpcFlyType, in that file's unnamed
 * namespace) for the player and constructs it only when the allocation succeeds; returns the
 * result, which is null when it fails (behaviour from its body; the original name is unknown).
 * The control factory at USA (GUPE8P) 0x802965E4 calls it. The player must be live and its
 * character index at 0x64 must be 0 to 19 (the constructor indexes a 20-record table with it
 * without a range check); see NpcFlyType in Game/NpcControlFlyType.cpp for what its updates
 * require. */
Player::Control::ControlBase *fn_801F326C(const boost::shared_ptr<Player::PlayerBase> &player);

#endif
