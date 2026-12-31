#ifndef GAME_PLAYER_PLAYERWATCH_H
#define GAME_PLAYER_PLAYERWATCH_H

#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/System/Task.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* The two functions of PlayerWatch.cpp that other files call (names inferred). Both tasks are
 * classes of that file's unnamed namespace, so the result type is their base class (inferred). */

/* Creates the task that takes player out of the list of PlayerManager when it is destroyed.
 * Player::PlayerShadow's Initialize puts it under the Controller root and stores it in
 * m_watchTask. */
Task *CreatePlayerWatch(Task *parent, const boost::shared_ptr<Player::Player> &player);
/* Creates the task that is registered with InitManager until the model of player is loaded, or
 * until player no longer exists. The Initialize functions of Player::PlayerShadow and of the 13
 * NPCs call it with their m_watchTask as parent, and none of them uses the result. */
Task *CreatePlayerWaitTask(Task *parent, const boost::weak_ptr<Player::PlayerBase> &player);

#endif
