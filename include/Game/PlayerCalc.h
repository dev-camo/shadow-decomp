#ifndef GAME_PLAYERCALC_H
#define GAME_PLAYERCALC_H

#include "Game/CharaColliList.h"
#include "Game/PlayerStatus.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"

struct GroundRecord;

namespace Player {
class PlayerBase;
} // namespace Player

/* Functions that move and turn the player, from Game/PlayerCalc.cpp. The names of the functions and
 * their parameters are inferred from what they do. player must never be null (unchecked). */

/* Called first by PlayerBase's destructor. It is empty. */
extern "C" void fn_80094070(void);

/* Returns the direction of the user's camera along the ground, or the player's own direction for a
 * character without a user. */
Vector3 GetCameraForward(const boost::shared_ptr<Player::PlayerBase> &player);
/* Turns vector, a direction of the stick, about the y axis so that up on the stick points away from
 * the camera: the user's camera, or the first one for a partner or without a user. The result is
 * relative to the ground with the ability StickToGround and to the player's up vector without. */
Vector3 RotateByCamera(const boost::shared_ptr<Player::PlayerBase> &player, const Vector3 &vector);
/* Returns the rotation with which the player looks along forward and has this up vector. */
UnkRotation3 GetFacingRotation(const boost::shared_ptr<Player::PlayerBase> &player,
                               const Vector3 &forward, const Vector3 &up);

/* The type is inferred from the PS2 release (SLUS-21261), where the callers of GetRelativeDirection
 * take its result as one byte (0x386C64). */
enum RelativeDirection { DIRECTION_FRONT, DIRECTION_RIGHT, DIRECTION_LEFT, DIRECTION_BACK };

/* Returns the side of the player to which direction points. It is in front or behind within 45
 * degrees. direction is not normalised here: when it is shorter than 0.707, it always counts as
 * right or left. */
RelativeDirection GetRelativeDirection(const boost::shared_ptr<Player::PlayerBase> &player,
                                       const Vector3 &direction);

/* Turns the player towards direction. rate is the part of the angle to turn by in this step; above
 * 1 it counts as 1. */
void TurnToDirection(const boost::shared_ptr<Player::PlayerBase> &player, const Vector3 &direction,
                     float rate);
/* Turns the player towards the input vector. Without input the player turns towards the velocity
 * along the ground, if that is at least 10 units a second. */
void TurnToMoveDirection(const boost::shared_ptr<Player::PlayerBase> &player, float rate);

/* Moves position on by dt under a constant acceleration, while the velocity decays with damping. A
 * damping of 0 or less means none. */
void IntegrateDampedMotion(Vector3 *position, Vector3 *velocity, const Vector3 &acceleration,
                           float damping, float dt);
/* The same with the damping that belongs to the status bits. In the air, except during an attack,
 * the parts of the motion along and across up have dampings of their own. */
void IntegratePlayerMotion(Vector3 *position, Vector3 *velocity, const Vector3 &acceleration,
                           const Vector3 &up, const Player::PlayerStatusFlags &status, float dt);
/* Moves the player on by dt with IntegratePlayerMotion, without regard to the collision. */
void MovePlayer(const boost::shared_ptr<Player::PlayerBase> &player, float dt);

/* Looks for the ground on the line from position to position + direction and stores what it finds
 * in record. The collisions in ignored do not count; it may be null. When there is no ground, only
 * isFound and distance change. */
void FindGround(GroundRecord *record, const Vector3 &position, const Vector3 &direction,
                const CharaColliList *ignored);

/* Returns the rotation that turns (0, 1, 0) onto the direction of up, about the x axis when the two
 * are parallel. */
Quat UpToQuaternion(const Vector3 &up);
/* Makes normal the ground's normal of the player and computes its rotation and matrix.
 * m_smoothNormal follows it by 15 degrees or a fifth of the angle between them, whichever is
 * less. */
void AlignToNormal(const boost::shared_ptr<Player::PlayerBase> &player, const Vector3 &normal);
/* Returns whether the player stays in place: there is no input, and the ground is less than 30
 * degrees steep. */
bool CanStandStill(const boost::shared_ptr<Player::PlayerBase> &player);
/* Sets the player's up vector: the ground's normal if the player can stand still, otherwise the
 * direction against the gravity. */
void UpdateUpVector(const boost::shared_ptr<Player::PlayerBase> &player);

/* Returns the distance to the ground from which on a falling player is landing: 1.5 m for a speed
 * of 10 m a second, more for a higher speed, and 0 without ground below. player->m_ground must not
 * be null (unchecked). */
float GetLandingDistance(const boost::shared_ptr<Player::PlayerBase> &player);
/* Returns the position at t, from 0 (start) to 1 (end), of a jump from start to end. gravity is the
 * acceleration for a jump that takes one unit of time: the longer it is, the higher the arc. */
Vector3 GetParabolaPosition(const Vector3 &start, const Vector3 &end, const Vector3 &gravity,
                            float t);

#endif
