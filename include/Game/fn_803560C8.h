#ifndef GAME_FN_803560C8_H
#define GAME_FN_803560C8_H

#include <dolphin/types.h>

class UnkObject_80051734;

/* Button tests of Game/fn_803560C8.cpp (placeholder header and names; behaviour from their
 * bodies, parameter types and meanings inferred). fn_803560C8, fn_80356190 and fn_80356260 look
 * up the three masks of entry set in the file's ten-entry table (set indexes it without a range
 * check, so it must be 0 to 9; fn_803563C0 must have run first) and test them against a word of
 * element pad of fn_80051734's object (pad must be 0 to 5). Zero masks are skipped; a non-zero
 * mask counts as pressed when all its bits are set in the word, or when its bits 0x3C0 or its
 * bits 0x3C0000 are not zero and all set. */
extern "C" {
/* Returns false (no parameter is read; none is declared). */
bool fn_803560B8(void);
/* Returns the word at 0x805F0E38 (USA), the element index that fn_80356260 stores for set 1. */
int fn_803560C0(void);
/* For each non-zero mask of entry set, passes pad, the mask, delay 12 and interval 1 through
 * fn_80356214 to fn_80349800 (see its contract in UnkObject_80051734.h: a press in the state word
 * at 0x8 or a held button repeating from frame 13, with pads 4 and 5 remapped) and returns true
 * on the first that passes (behaviour inferred from its body). */
bool fn_80356190(int set, u32 pad);
/* Returns fn_80349800(fn_80051734's object, pad, mask, delay, interval). object is not read (the
 * caller passes that same object; its type is inferred from the caller). */
bool fn_80356214(UnkObject_80051734 *object, unsigned int pad, unsigned int mask, int delay,
                 int interval);
/* Points the table pointer at 0x805F0E3C (USA) at the file's ten mask sets; GameSystem calls it
 * at start-up, before any test. */
void fn_803563C0(void);
/* True when one of the masks is pressed in the element's word at 0x0. */
bool fn_803560C8(int set, u32 pad);
/* True when one of the masks is pressed in the element's word at 0x8. For set 1 it then also
 * records a pad for fn_803560C0. USA (GUPE8P): the last of pads 0 and 1 in which that mask is
 * pressed. Japan (GUPJ8P) and PAL (GUPP8P): pad, or for pads 4 and 5 the state they copy, when
 * that is below 3; otherwise the first of pads 0 and 1 that is not one of the two copied states
 * and in which the mask is pressed. */
bool fn_80356260(int set, int pad);
}

#endif
