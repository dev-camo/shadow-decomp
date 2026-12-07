#ifndef GAME_PLAYERATTACK_H
#define GAME_PLAYERATTACK_H

namespace Player {
/* RTTI names the task whose constructor registers it at PlayerBase +0x234. Its layout is not
 * recovered here. */
class Attack;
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
