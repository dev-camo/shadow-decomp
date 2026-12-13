#ifndef GAME_PLAYERSHADOW_H
#define GAME_PLAYERSHADOW_H

#include "Game/Player.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <dolphin/types.h>

class CharInfo;
class Task;

namespace Weapon {
class WeaponCannonBase;
class WeaponGunBase;
} // namespace Weapon

namespace Player {

/* Player::PlayerShadow (class name from RTTI, with Player::Player as its direct base): 0x29C
 * bytes, no additional data members beyond Player::Player. Manages Shadow's resource references,
 * CSD project setup/teardown, and task/controller/executer/motion/weapon initialization. Member
 * name Create is inferred. */
class PlayerShadow : public Player {
  public:
    PlayerShadow(int charId);
    virtual ~PlayerShadow();
    virtual void fn_80079AB0();

    /* Allocates a PlayerShadow, stores its weak self-reference at field_0x260, and calls
     * fn_80079AB0() (name inferred). */
    static boost::shared_ptr<Player> Create(int charId);
};
CHECK_SIZEOF(PlayerShadow, 0x29C);

} // namespace Player

extern "C" {
/* Creates and registers a PlayerShadow for charId and playerIdx (0 or 1; callers pass playerIdx
 * as unk, which the body does not read). */
void fn_800AD298(s32 charId, s32 playerIdx, s32 unk);
/* Adds resource references for common index 0xC and fn_8027A994(charId). */
void fn_800AD3A8(int charId);
/* Releases resource references for common index 0xC and fn_8027A994(charId). */
void fn_800AD358(int charId);
/* Allocates and constructs a 0x60-byte weapon task (fn_8023B5BC) under parent for player
 * (USA (GUPE8P) 0x80239FB0). */
void *fn_80239FB0(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
/* Allocates and wraps a 0x44-byte WeaponGunBase subclass (USA (GUPE8P) 0x8034FED4). */
boost::shared_ptr<Weapon::WeaponGunBase>
fn_8034FED4(const boost::weak_ptr<CharInfo> &arg0, const boost::weak_ptr<Player::PlayerBase> &arg1);
/* Allocates and wraps a 0x44-byte WeaponCannonBase subclass (USA (GUPE8P) 0x8034FD14). */
boost::shared_ptr<Weapon::WeaponCannonBase>
fn_8034FD14(const boost::weak_ptr<CharInfo> &arg0, const boost::weak_ptr<Player::PlayerBase> &arg1);
/* Allocates and loads the Chao::CSD::CProject at lbl_805F0CE0 if null (USA (GUPE8P) 0x8033A938). */
void fn_8033A938(void);
/* Deletes and clears the Chao::CSD::CProject at lbl_805F0CE0 if non-null (USA (GUPE8P)
 * 0x8033A8F0). */
void fn_8033A8F0(void);
}

#endif
