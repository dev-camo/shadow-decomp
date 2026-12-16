#ifndef GAME_FN_803560C8_H
#define GAME_FN_803560C8_H

#include <dolphin/types.h>

/* Button tests of the file around 0x803560C8 (placeholder header and names; behaviour from their
 * bodies, parameter types and meanings inferred). fn_803560C8 and fn_80356260 look up the three
 * masks of entry set in the table that the pointer at 0x805F0E3C refers to (set indexes it without
 * a range check; the valid range is unknown, TPauseManager passes 0 and 1) and test them against
 * a word of element pad of fn_80051734's object (pad must be 0 to 5). Zero masks are skipped; a
 * non-zero mask counts as pressed when all its bits are set in the word, or when its bits 0x3C0
 * or its bits 0x3C0000 are not zero and all set. fn_80356190 uses the same table. */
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
/* True when one of the masks is pressed in the element's word at 0x0. */
bool fn_803560C8(int set, u32 pad);
/* True when one of the masks is pressed in the element's word at 0x8. For set 1 it then also
 * stores at 0x805F0E38 the index of each of elements 0 and 1 in which that mask is pressed (the
 * last one wins). */
bool fn_80356260(int set, u32 pad);
}

#endif
