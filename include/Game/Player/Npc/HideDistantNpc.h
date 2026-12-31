#ifndef GAME_PLAYER_NPC_HIDEDISTANTNPC_H
#define GAME_PLAYER_NPC_HIDEDISTANTNPC_H

#include "Game/Player/PlayerBase.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"

/* Lets an NPC disappear that is farther away than Npc::GetMaxDistance (name inferred). Returns true
 * when the NPC is disappearing, now or already before; the control that calls it then does nothing
 * more in this update. A character that is not an NPC gives false.
 * - While the NPC is active, the distance to the player that it follows counts. The NPC gets the
 *   control Restart, which places it beside the player again.
 * - Otherwise the distance from position to the camera counts.
 *
 * An active NPC must have its controller, and the camera manager its first camera (neither is
 * checked). */
bool HideDistantNpc(const boost::weak_ptr<Player::PlayerBase> &character, const Vector3 &position);

#endif
