#ifndef GAME_PLAYERUTILITY_H
#define GAME_PLAYERUTILITY_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>

class CharInfo;

namespace Player {
class PlayerBase;
} // namespace Player

/* Functions that the rest of the game uses to ask something about a player or to do something to
 * it. Their names are inferred from what they do. An NPC is a Player::PlayerBase as well, so it
 * counts as a player here unless a comment says otherwise. */

/* Each of these returns whether charInfo is a player that has the status bit in question (see
 * Player::PlayerStatus): OnGround, HomingAttack, Grind, Stream, ElectricCircuit, ExternalControl or
 * Dead. charInfo may be null. */
bool IsPlayerOnGround(const boost::shared_ptr<CharInfo> &charInfo);
bool IsPlayerInHomingAttack(const boost::shared_ptr<CharInfo> &charInfo);
bool IsPlayerGrinding(const boost::shared_ptr<CharInfo> &charInfo);
bool IsPlayerInStream(const boost::shared_ptr<CharInfo> &charInfo);
bool IsPlayerInElectricCircuit(const boost::shared_ptr<CharInfo> &charInfo);
bool IsPlayerUnderExternalControl(const boost::shared_ptr<CharInfo> &charInfo);
bool IsPlayerDead(const boost::shared_ptr<CharInfo> &charInfo);

/* Returns whether player is in the air and moves down, that is against m_worldUp. player must not
 * be null (unchecked). */
bool IsPlayerFalling(const boost::shared_ptr<Player::PlayerBase> &player);
/* Returns whether charInfo is a player whose character can take weapons: all but the four androids
 * of the 2P battle that have a gun or a cannon built in. charInfo may be null. */
bool CanPlayerPickUpWeapons(const boost::shared_ptr<CharInfo> &charInfo);
/* Returns the external option of the player (see Player::PlayerOptions), which is the owner of its
 * shots and of what it throws, or an empty pointer when charInfo is no player or no longer exists.
 * The player must have its m_options (unchecked). */
boost::weak_ptr<CharInfo> GetExternalOption(const boost::weak_ptr<CharInfo> &charInfo);

/* Lets the player throw what it holds: sends the object a ThrowCommand, empties the player's hands
 * and plays sound 0x17. Does nothing when they are empty. player and, with an object, its m_sound
 * must not be null (unchecked). */
void ThrowHeldObject(const boost::shared_ptr<Player::PlayerBase> &player);
/* Takes up to count rings from a player that was hit and scatters them around it. A player with a
 * barrier (the status bit Barrier) loses the barrier instead, and Super Shadow loses nothing. Does
 * nothing for a character without a player id, such as an NPC. player and, with a barrier, its
 * m_effect must not be null (unchecked). */
void ScatterRings(const boost::shared_ptr<Player::PlayerBase> &player, s32 count);

/* Makes the player with this id Super Shadow (Player::ToSuperCommand). */
void ChangePlayerToSuper(int playerId);
/* Sends target a Player::ResetCommand, unless it no longer exists. The stage actions Continue and
 * Restart call it for each player. */
void ResetPlayer(const boost::weak_ptr<CharInfo> &target);
/* Puts a player at position with rotation: requests the behaviour Idle, stops the player, resets
 * its camera and ends what it was made to do (Player::CancelActingCommand). Does nothing when
 * target is no player or no longer exists. The player must have its executer (unchecked). */
void WarpCharacter(const boost::weak_ptr<CharInfo> &target, const Vector3 &position,
                   const UnkRotation3 &rotation);
/* The same for the player with this id. */
void WarpPlayer(int playerId, const Vector3 &position, const UnkRotation3 &rotation);

#endif
