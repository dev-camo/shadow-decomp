#ifndef GAME_PLAYER_PLAYERACTINGINPUT_H
#define GAME_PLAYER_PLAYERACTINGINPUT_H

#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"

class Task;
namespace Player {
class PlayerBase;
}

namespace Player {

/* Lets the player run in the direction for up to duration seconds: a new AccelerateInput
 * (PlayerActingInput.cpp) under parent, which ends earlier when the player leaves the ground
 * or lands (name inferred). */
Task *CreateAccelerateInput(Task *parent, const boost::weak_ptr<PlayerBase> &player,
                            const Vector3 &direction, float duration);

/* Ends the task when it is an AccelerateInput (name inferred). */
void CancelAccelerateInput(Task *task);

} // namespace Player

#endif
