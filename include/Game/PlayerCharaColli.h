#ifndef GAME_PLAYERCHARACOLLI_H
#define GAME_PLAYERCHARACOLLI_H

#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliAttack;
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace Player {

class PlayerBase;
class PlayerCharaColliImpl;

/* The collision with which others touch and hit the player, 4 bytes (named after its
 * implementation, Player::PlayerCharaColliImpl, whose name is known from RTTI; the names of the
 * functions are inferred). It also finds the object that the player touches and can use. Every
 * function passes on to the implementation in Game/PlayerCharaColli.cpp. */
class PlayerCharaColli {
  public:
    explicit PlayerCharaColli(const boost::shared_ptr<PlayerBase> &player);
    ~PlayerCharaColli();

    void Enable();
    void Disable();
    /* Counts the attacks of the player that are going on: true adds one, false takes one away.
     * While there is one, the defense of the collision (CharaColliAttack::field_0x3C) is 2 instead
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

#endif
