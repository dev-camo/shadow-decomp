#ifndef GAME_FN_803560C8_H
#define GAME_FN_803560C8_H

#include <dolphin/types.h>

class UnkObject_80051734;

/* Button tests of Game/fn_803560C8.cpp (placeholder header; function names, behaviour, parameter
 * types and meanings inferred from their bodies, callers, and the PS2 evidence noted in
 * MenuInput.h for IsJapaneseButtonLayout). IsButtonSetHeld, IsButtonSetRepeated and
 * IsButtonSetTriggered look up the three masks of entry set in the file's ten-entry table (set
 * indexes it without a range check, so it must be 0 to 9; InitButtonMaskTable must have run first;
 * pad must be 0 to 5). Zero masks are skipped. IsButtonSetHeld and IsButtonSetTriggered test each
 * non-zero mask directly against a word of element pad of fn_80051734's object (offset 0x0 for
 * held, offset 0x8 for newly pressed), counting a mask as pressed when all its bits are set or
 * when its bits 0x3C0 or 0x3C0000 are non-zero and all set. IsButtonSetRepeated instead forwards
 * each non-zero mask through TestPadMaskRepeat to UnkObject_80051734::TestPadMaskRepeat, which can
 * remap pads 4 and 5, scan physical pads 0 and 1 for pads 2 and 3, and fire on held repeat counters
 * alone with no new press. */
extern "C" {
/* Returns false in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P) (no parameter is read; none is
 * declared; see MenuInput.h for the PS2 caller/table evidence behind the name). */
bool IsJapaneseButtonLayout(void);
/* Returns the word at 0x805F0E38 (USA), the last pad index recorded by IsButtonSetTriggered for
 * set 1. */
int GetLastButtonSet1Pad(void);
/* For each non-zero mask of entry set, passes pad, the mask, delay 12 and interval 1 through
 * TestPadMaskRepeat to UnkObject_80051734::TestPadMaskRepeat (see its contract in
 * UnkObject_80051734.h: a press in the state word at 0x8 or a held button repeating from frame 13,
 * remapping pads 4 and 5 and scanning physical pads for pads 2 and 3) and returns true on the first
 * that passes. */
bool IsButtonSetRepeated(int set, u32 pad);
/* Calls UnkObject_80051734::TestPadMaskRepeat(pad, mask, delay, interval) on fn_80051734's
 * singleton. object is not read (the caller passes that same object; its type is inferred from the
 * caller). */
bool TestPadMaskRepeat(UnkObject_80051734 *object, unsigned int pad, unsigned int mask, int delay,
                       int interval);
/* Points the table pointer at 0x805F0E3C (USA) at the file's ten mask sets; GameSystem calls it
 * at start-up, before any test. */
void InitButtonMaskTable(void);
/* True when one of the masks is pressed in element pad's held word at 0x0. */
bool IsButtonSetHeld(int set, u32 pad);
/* True when one of the masks is pressed in element pad's newly pressed word at 0x8. For set 1 it
 * then updates the pad index recorded for GetLastButtonSet1Pad when an eligible pad matches,
 * leaving the previous value unchanged if no eligible pad matches. USA (GUPE8P): the last of pads
 * 0 and 1 in which that mask is pressed. Japan (GUPJ8P) and PAL (GUPP8P): pad, or for pads 4 and 5
 * the state they copy, when that is below 3; otherwise the first of pads 0 and 1 that is not one
 * of the two copied states and in which the mask is pressed. */
bool IsButtonSetTriggered(int set, int pad);
}

#endif
