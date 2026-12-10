#ifndef GAME_PLAYERATTACK_H
#define GAME_PLAYERATTACK_H

#include "Game/Task.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {

class PlayerBase;

/* Player::Attack (class name from RTTI, with Task as its base): the player's attack task, 0x30
 * bytes. Its constructor (USA (GUPE8P) 0x80077B1C) stores Player::Attack's vtable, allocates a
 * 0x34-byte object (fn_80078898) and registers the task at 0x234 of the player. This is a view:
 * only the constructor is declared (the destructor and the virtual functions are not), and the
 * words at 0x28 and 0x2C are not recovered here. */
class Attack : public Task {
  public:
    Attack(Task *parent, const boost::shared_ptr<PlayerBase> &player);

    /* 0x28 */ u8 field_0x28[0x30 - 0x28];
};
CHECK_SIZEOF(Attack, 0x30);

} // namespace Player

/* Placeholder names and signatures inferred from the bodies and callers. */
extern "C" {
void fn_8007792C(Player::Attack *attack);
/* Forwards attack->field_0x28 and arg0 to fn_8007876C. attack must be non-null (unchecked). */
void fn_80077950(Player::Attack *attack, int arg0);
/* The event caller passes arg1; the body does not read it. */
void fn_80077974(Player::Attack *attack, int arg0, int arg1, float arg2);
}

#endif
