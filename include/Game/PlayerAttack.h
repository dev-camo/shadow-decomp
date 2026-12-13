#ifndef GAME_PLAYERATTACK_H
#define GAME_PLAYERATTACK_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The 0x34-byte state of a Player::Attack (placeholder name). Its constructor (fn_80078898) copies
 * the player's shared pointer into its first member; its deleting destructor is fn_800787C8.
 * Declared incomplete: the functions below pass it on. */
class UnkAttackState_80078898;

namespace Player {

class PlayerBase;

/* Player::Attack (class name from RTTI, with Task as its base): the player's attack task, 0x30
 * bytes. The constructor (USA (GUPE8P) 0x80077B1C) names the task "Attack", creates the state at
 * 0x28 from the player and stores the task in the word at 0x234 of the player that the state
 * refers to. The state's allocation is not checked and the player must be live: the registration
 * reads the player through the state. The destructor (0x80077A34) clears that word, then destroys
 * the state (fn_80077AAC, which deletes it through fn_80077AF8). The scoped_ptr makes the class
 * non-copyable. The word at 0x2C is not recovered, and the virtual functions other than the
 * destructor (the Update override at 0x80077A10 among them) are not declared. */
class Attack : public Task {
  public:
    Attack(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~Attack();

    /* 0x28 */ boost::scoped_ptr<UnkAttackState_80078898> field_0x28;
    /* 0x2C */ u8 field_0x2C[0x30 - 0x2C];
};
CHECK_SIZEOF(Attack, 0x30);

} // namespace Player

/* Placeholder names and signatures inferred from the bodies and callers. */
extern "C" {
/* Clears the attack callback on attack->field_0x28 (USA (GUPE8P) 0x800778B8). attack must be
 * non-null (unchecked). */
void fn_800778B8(Player::Attack *attack);
/* Forwards attack->field_0x28 and arg0 to fn_800786FC. attack must be non-null (unchecked). */
void fn_80077908(Player::Attack *attack, float arg0);
void fn_8007792C(Player::Attack *attack);
/* Forwards attack->field_0x28 and arg0 to fn_8007876C. attack must be non-null (unchecked). */
void fn_80077950(Player::Attack *attack, int arg0);
/* The event caller passes arg1; the body does not read it. */
void fn_80077974(Player::Attack *attack, int arg0, int arg1, float arg2);
}

#endif
