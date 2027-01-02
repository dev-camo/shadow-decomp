#ifndef GAME_PLAYER_PLAYERCHARACOLLI_H
#define GAME_PLAYER_PLAYERCHARACOLLI_H

#include "Game/Collision/CharaColliList.h"
#include "Game/Common/CullingGroup.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliAttack;
class CharaColliBase;
class CharaColliBaseCharInfo;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace Player {

class PlayerBase;
class PlayerCharaColliImpl;

/* The collision with which others touch and hit the player, 4 bytes (named after its
 * implementation, Player::PlayerCharaColliImpl, whose name is known from RTTI; the names of the
 * functions are inferred). It also finds the object that the player touches and can use. Every
 * function passes on to the implementation in PlayerCharaColli.cpp. */
class PlayerCharaColli {
  public:
    explicit PlayerCharaColli(const boost::shared_ptr<PlayerBase> &player);
    ~PlayerCharaColli();

    void Enable();
    void Disable();
    /* Counts the attacks of the player that are going on: true adds one, false takes one away.
     * While there is one, the defense of the collision (CharaColliAttack::m_defense) is 2 instead
     * of 0. */
    void SetAttacking(bool attacking);
    /* Finds what the player touches: sets the player's touch flags (see PlayerTouch) and the
     * character info that GetTouchedCharInfo returns. Then moves the collision to the player and
     * stretches it over the way since the last update. */
    void Update();
    /* Between SetTouchFilter and ClearTouchFilter, Update looks only for the object info. When that
     * object no longer exists, Update looks for the nearest one, as it does without a filter. */
    void SetTouchFilter(const boost::weak_ptr<CharInfo> &info);
    void ClearTouchFilter();
    /* Returns the object that the last Update found: the nearest one that the player touches and
     * can use (a weapon on the ground or a vehicle, for example) or the object of the filter. The
     * pointer is empty when there was none. */
    boost::weak_ptr<CharInfo> GetTouchedCharInfo();
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> GetCollision();
    /* Returns the attack object of the collision, which receives the hits. */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> GetAttack();

    /* 0x0 */ boost::scoped_ptr<PlayerCharaColliImpl> m_impl;
};
CHECK_SIZEOF(PlayerCharaColli, 0x4);

} // namespace Player

/* The functions below move the player and test the collision around it. Their names and those of
 * their parameters are inferred from what they do. player must not be null (unchecked), except in
 * FindLineHit and GetHitDistance. */

/* Moves the player from m_previousPosition to m_position, as far as the collision of the world lets
 * it. The behaviours call it after PlayerBase::UpdatePosition. The player slides along what it
 * meets, loses the velocity into it and follows ground that falls away. Each hit goes to
 * m_collisionEventHandler. The collisions in ignored do not count; it may be null. Afterwards
 * - the status bit OnGround tells whether the player stands on the ground,
 * - m_normal is the normal of the ground that was met, or else the up vector (AlignToNormal),
 *   unless the status bit KeepGroundNormal is set,
 * - the touch flags of the surfaces that were met are set; Loop and NoCliffCheck are reset before,
 * - SetMoveRecord has received what the player stands on, so that the player moves along with it,
 *   unless the status bit OwnMoveRecord is set or the player is at the edge of a cliff
 *   (FindCliffEdge). */
void MoveWithCollision(const boost::shared_ptr<Player::PlayerBase> &player,
                       const CharaColliList *ignored);

/* Looks for the hit on segment that is nearest to its start and returns its distance, or -1 without
 * one and for a distance that is not above 0. A collision counts when it has one of the attributes
 * in includeMask and none of those in excludeMask. The player's own collision and those in ignored
 * do not count, nor do the characters that the player passes through (see FilterCallback in
 * PlayerCharaColli.cpp); player and ignored may be null. group selects the collisions of
 * characters and objects (see CollisionManager::FindNearestHit).
 *
 * With a hit it stores the point, the normal, the collision, its attributes and its kind. outColli
 * becomes empty when the hit belongs to no character or object. Without a hit nothing is stored.
 * Each of these pointers may be null. */
float FindLineHit(
    const boost::shared_ptr<Player::PlayerBase> &player, Vector3 *outPoint, Vector3 *outNormal,
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo> *outColli,
    u32 *outAttribute, u32 *outKind, const Sonicteam::System::Geometry::Line &segment,
    const CharaColliList *ignored, u32 includeMask, u32 excludeMask, int group);
/* The same without the outputs. */
float GetHitDistance(const boost::shared_ptr<Player::PlayerBase> &player,
                     const Sonicteam::System::Geometry::Line &segment,
                     const CharaColliList *ignored, u32 includeMask, u32 excludeMask, int group);

/* Looks for an edge in front of the player to hang on: a top that is at most 30 degrees steep, and
 * a wall below it without the attribute g_noWallHangAttribute. offsets.x is how far the wall may be
 * from the player's sphere, offsets.y how far the top may be above m_position. outPos receives the
 * point on the top right above the wall and outNormal the normal of the wall. When the wall belongs
 * to a character or an object, outTarget receives it; it may be null. */
bool FindHangEdge(Vector3 *outPos, Vector3 *outNormal, boost::weak_ptr<CharInfo> *outTarget,
                  const boost::shared_ptr<Player::PlayerBase> &player, const Vector2 &offsets);
/* Returns whether the player has just run over the edge of a cliff: in the behaviour Ground, faster
 * than 100 units a second, with no ground within 6 m below. outPos, unless it is null, receives the
 * position back on the edge. It is false with the status bit IgnoreAccel and with the touch flag
 * NoCliffCheck. */
bool FindCliffEdge(Vector3 *outPos, const boost::shared_ptr<Player::PlayerBase> &player);
/* Returns whether nothing is in the way up to height above the player's position, along GetUp. */
bool HasHeadroom(const boost::shared_ptr<Player::PlayerBase> &player, float height);
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
/* The same along m_worldUp. Not in the USA versions. */
bool HasVerticalHeadroom(const boost::shared_ptr<Player::PlayerBase> &player, float height);
#endif
/* Returns whether Chaos Control can start at position: not within 1.5 m of an area that stops it
 * (character id 0x71). */
bool CanStartChaosControl(const Vector3 &position);

#endif
