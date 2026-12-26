#ifndef GAME_NPCCONTROLSONICTYPE_H
#define GAME_NPCCONTROLSONICTYPE_H

#include "Game/PlayerControl.h"
#include "boost/shared_ptr.hpp"

namespace Player {
namespace Npc {
namespace SonicType {

/* Returns a new NpcSonicType (Game/NpcControlSonicType.cpp) for the player (name inferred). */
Control::ControlBase *CreateControl(const boost::shared_ptr<PlayerBase> &player);

} // namespace SonicType
} // namespace Npc
} // namespace Player

#endif
