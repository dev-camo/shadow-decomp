#ifndef GAME_PLAYER_PLAYERMANAGER_H
#define GAME_PLAYER_PLAYERMANAGER_H

#include "Game/Player/PlayerManage.h"
#include "Game/System/Singleton.h"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

namespace Player {

/* Player::PlayerManageUnit (class name from RTTI): PlayerManager's entry for a player. Its
 * destructor calls the player's Finalize. */
class PlayerManageUnit {
  public:
    explicit PlayerManageUnit(const boost::shared_ptr<Player> &player);
    ~PlayerManageUnit();

    /* 0x0 */ boost::shared_ptr<Player> m_player; /* name inferred */
};
CHECK_SIZEOF(PlayerManageUnit, 0x8);

} // namespace Player

/* The list of the players. The class has no RTTI: its name is inferred from the class of its
 * entries, and the names of its functions from what they do. In USA (GUPE8P) the accessor is at
 * 0x80074194. */
class PlayerManager : public Sonicteam::System::Singleton<PlayerManager> {
  public:
    typedef std::vector<boost::shared_ptr<Player::PlayerManageUnit> > UnitList;

    PlayerManager();
    ~PlayerManager();

    /* Both return the nearest player, or an empty pointer if there is none. The segment is taken by
     * const reference (inferred): the ELEC_LIGHT gadget passes a temporary whose constructor's
     * result it hands on. */
    boost::weak_ptr<CharInfo> GetNearestPlayer(const Vector3 *position);
    boost::weak_ptr<CharInfo> GetNearestPlayer(const Sonicteam::System::Geometry::Line &segment);
    /* Returns the player with the id that Register gave it (g_player1Id or g_player2Id), or an
     * empty pointer if there is none. */
    boost::weak_ptr<CharInfo> GetPlayer(s32 id);
    /* Returns the player that belongs to this user (CharInfo::m_userID), or an empty pointer if
     * there is none. The mission clear gadgets pass 0. */
    boost::weak_ptr<CharInfo> GetPlayerByUser(s32 user);

    void Unregister(const boost::shared_ptr<Player::Player> &player);
    /* Gives the player the lowest free id and adds it to the list. The E3 2005 prototype (G9SJ8P)
     * prints "Regist new Player : %d" there. */
    void Register(const boost::shared_ptr<Player::Player> &player);

    /* Call the players' PlayerBase::Show (ShowPlayers), PlayerBase::Hide (HidePlayers),
     * PlayerBase::EndAwake (EndAwake) and PlayerBase::StopChaosControl (StopChaosControl). */
    void ShowPlayers();
    void HidePlayers();
    void EndAwake();
    void StopChaosControl();

    /* 0x0 */ UnitList m_units; /* name inferred */
};
CHECK_SIZEOF(PlayerManager, 0xC);

#endif
