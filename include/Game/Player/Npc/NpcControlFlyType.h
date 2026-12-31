#ifndef GAME_PLAYER_NPC_NPCCONTROLFLYTYPE_H
#define GAME_PLAYER_NPC_NPCCONTROLFLYTYPE_H

#include "Game/Player/PlayerControl.h"
#include "boost/shared_ptr.hpp"

namespace Player {
namespace Npc {
namespace FlyType {

/* Allocates the control of NpcControlFlyType.cpp (NpcFlyType, in that file's unnamed
 * namespace) for the player and constructs it only when the allocation succeeds; returns the
 * result, which is null when it fails (behaviour from its body; name inferred).
 * FlyTypeControlFactory calls it for the control Npc. The player must be live and its character
 * index at 0x64 must be 0 to 19 (the constructor indexes a 20-record table with it without a range
 * check); see NpcFlyType in NpcControlFlyType.cpp for what its updates require. */
Control::ControlBase *CreateControl(const boost::shared_ptr<PlayerBase> &player);

} // namespace FlyType
} // namespace Npc
} // namespace Player

#endif
