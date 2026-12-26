#ifndef GAME_PLAYER_H
#define GAME_PLAYER_H

#include "Game/CharInfo.h"
#include "Game/PlayerBase.h"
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
    Player(UnkCharacterId charId, const char *name);
    virtual ~Player();
    virtual bool fn_80078B2C();
    virtual bool fn_80078B34();
    virtual bool fn_80078B3C();
    virtual bool fn_80078B44();
    virtual bool fn_80078B4C();
    virtual void Show();
    virtual void Hide();
    virtual bool IsHidden();
    virtual void SetHeldObject(const boost::weak_ptr<PickupCharInfo> &target);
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
CHECK_SIZEOF(Player, 0x29C);
CHECK_OFFSETOF(Player, m_heldObject, 0x290);
CHECK_OFFSETOF(Player, m_playerId, 0x298);

} // namespace Player

extern "C" {
/* Returns bit 3 of the player's motion work flags (behaviour and signature inferred). */
bool fn_800A9E1C(const boost::shared_ptr<Player::PlayerBase> &player);
/* Test the status bit ElectricCircuit (fn_800B78B0), Stream (fn_800B7938), Grind (fn_800B79C0),
 * OnGround (fn_800B7AD0) or ExternalControl (fn_800B7828) of the player that charInfo is, or return
 * false when it is none. */
bool fn_800B78B0(const boost::shared_ptr<CharInfo> &charInfo);
bool fn_800B7938(const boost::shared_ptr<CharInfo> &charInfo);
bool fn_800B79C0(const boost::shared_ptr<CharInfo> &charInfo);
bool fn_800B7AD0(const boost::shared_ptr<CharInfo> &charInfo);
bool fn_800B7828(const boost::shared_ptr<CharInfo> &charInfo);
}

#endif
