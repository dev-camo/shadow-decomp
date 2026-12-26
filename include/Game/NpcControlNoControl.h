#ifndef GAME_NPCCONTROLNOCONTROL_H
#define GAME_NPCCONTROLNOCONTROL_H

#include "Game/PlayerControl.h"
#include "boost/shared_ptr.hpp"

namespace Player {
namespace Npc {

/* Returns a new NpcNoControl (Game/NpcControlNoControl.cpp) for the player (name inferred). */
Control::ControlBase *CreateNoControl(const boost::shared_ptr<PlayerBase> &player);

} // namespace Npc
} // namespace Player

#endif
