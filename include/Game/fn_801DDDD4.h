#ifndef GAME_FN_801DDDD4_H
#define GAME_FN_801DDDD4_H

extern "C" {
/* Builds an 18 by 18 table from the one in Game/fn_801DDDD4.cpp (a nonzero byte sets the bit),
 * resizes the world of WorldSingleton to 18 entries with fn_800C76C0 and copies the table into its
 * field_0x8 (behaviour from its body; called at USA 0x800C915C). */
void fn_801DDDD4(void);
}

#endif
