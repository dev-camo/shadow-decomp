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
 * as its bases). The type record that the cast helper at 0x8009DC3C (USA, GUPE8P) passes to
 * __dynamic_cast for it (0x805E47E0) names it, and so does the record at 0x805E4060 that its
 * vtable (0x805200AC) points to. Gadgets and player commands cast the shared CharInfo of the
 * character they look at to it, and the TornadoCollision gadget reads the bit set at 0xA8. Only
 * the weak pointer at 0x290 and the signed id at 0x298 are mapped here. The override at 0x80076D24
 * copies the weak pointer, and the destructor calls its weak_ptr destructor at 0x800772CC.
 * fn_80077294 stores the id. Loads at 0x800A8BB4 and 0x800A8F50 precede cmpw at 0x800A8BB8 and
 * 0x800A8F54. Player::PlayerShadow's allocation (0x29C bytes) matches this layout; copying is not
 * recovered here. */
class Player : public PlayerBase {
  public:
    Player(UnkCharacterId charId, const char *name);
    virtual ~Player();
    virtual bool fn_80078B2C();
    virtual bool fn_80078B34();
    virtual bool fn_80078B3C();
    virtual bool fn_80078B44();
    virtual bool fn_80078B4C();
    virtual void fn_80073AA8();
    virtual void fn_80073A80();
    virtual bool fn_80073A20();
    virtual void fn_800735F8(const boost::weak_ptr<PickupCharInfo> &target);
    virtual void fn_800735FC();
    virtual void fn_80073600();
    virtual boost::weak_ptr<PickupCharInfo> fn_80073604();

    /* 0x290 */ boost::weak_ptr<PickupCharInfo> field_0x290;
    /* 0x298 */ s32 field_0x298;

  private:
    /* Reconstruction safeguards: copy contracts are not recovered here. */
    Player(const Player &);
    Player &operator=(const Player &);
};
/* Checks only the recovered borrowed view. */
CHECK_SIZEOF(Player, 0x29C);
CHECK_OFFSETOF(Player, field_0x290, 0x290);
CHECK_OFFSETOF(Player, field_0x298, 0x298);

} // namespace Player

extern "C" {
/* Stores id at 0x298 (behaviour and signature inferred). */
void fn_80077294(Player::Player *player, s32 id);
/* True when bit number bit of the bit set starting at bits is set (behaviour inferred). */
bool fn_8006CD78(const u32 *bits, int bit);
/* Returns bit 3 of the player's motion work flags (behaviour and signature inferred). */
bool fn_800A9E1C(const boost::shared_ptr<Player::PlayerBase> &player);
/* Return fn_8006CD78 for bit 10 (fn_800B78B0), bit 15 (fn_800B7938), bit 8 (fn_800B79C0), bit 2
 * (fn_800B7AD0) or bit 41 (fn_800B7828) of the bit set at 0xA8 of the Player::PlayerBase that
 * boost::dynamic_pointer_cast (0x80074630) gives for charInfo, or false when there is none
 * (behaviour inferred). */
bool fn_800B78B0(const boost::shared_ptr<CharInfo> &charInfo);
bool fn_800B7938(const boost::shared_ptr<CharInfo> &charInfo);
bool fn_800B79C0(const boost::shared_ptr<CharInfo> &charInfo);
bool fn_800B7AD0(const boost::shared_ptr<CharInfo> &charInfo);
bool fn_800B7828(const boost::shared_ptr<CharInfo> &charInfo);
}

#endif
