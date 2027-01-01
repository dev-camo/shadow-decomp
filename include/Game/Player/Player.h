#ifndef GAME_PLAYER_PLAYER_H
#define GAME_PLAYER_PLAYER_H

#include "Game/Common/CharInfo.h"
#include "Game/Player/PlayerBase.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <dolphin/types.h>

namespace Player {

/* Player::Player (class name from RTTI, with CharInfo, Player::PlayerObject and Player::PlayerBase
 * as its bases): a character that a user plays, 0x29C bytes. Player::PlayerShadow is the only class
 * derived from it. The gadgets and the player commands cast the character info that they act on to
 * this class or to PlayerBase, depending on whether an NPC counts too. It adds what only a player
 * has: the object in its hands and the number under which PlayerManager keeps it. The names of the
 * members and of SetPlayerId are inferred. */
class Player : public PlayerBase {
  public:
    Player(CharacterId charId, const char *name);
    virtual ~Player();
    virtual bool IsPlayerOrNpc();
    virtual bool CanGetItem();
    virtual bool IsPlayerOrNpcCharacter();
    virtual bool IsPlayerCharacter();
    virtual bool IsPlayer();
    virtual void Show();
    virtual void Hide();
    virtual bool IsHidden();
    virtual void SetHeldObject(const boost::weak_ptr<PickupCharInfo> &object);
    virtual void ClearHeldObject();
    virtual void DropHeldObject();
    virtual boost::weak_ptr<PickupCharInfo> GetHeldObject();

    /* PlayerManager::Register gives the player its number. */
    void SetPlayerId(s32 id);

    /* The object that the player holds, see SetHeldObject. */
    /* 0x290 */ boost::weak_ptr<PickupCharInfo> m_heldObject;
    /* The number under which PlayerManager finds the player, -1 before it is registered. */
    /* 0x298 */ s32 m_playerId;

  private:
    /* Reconstruction safeguards: copy contracts are not recovered here. */
    Player(const Player &);
    Player &operator=(const Player &);
};
CHECK_SIZEOF_GC(Player, 0x29C);
CHECK_OFFSETOF_GC(Player, m_heldObject, 0x290);
CHECK_OFFSETOF_GC(Player, m_playerId, 0x298);

} // namespace Player

#endif
