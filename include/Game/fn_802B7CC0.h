#ifndef GAME_FN_802B7CC0_H
#define GAME_FN_802B7CC0_H

#include <dolphin/types.h>

/* Button helpers of the file at 0x802B7CC0 (placeholder header and names, after its first
 * function; the original file is unknown). The AdvReal phases call them. set selects an entry of
 * the file's ten-entry set table, which maps each set to the same number, and is not range
 * checked: it must be 0 to 9. The entry and pad go to the button tests of the file around
 * 0x803560C8 (pad must be 0 to 5). Behaviour from the bodies; parameter names inferred. */
extern "C" {
/* Returns fn_803560B8() (always false). */
bool fn_802B7CC0(void);
/* Returns fn_803560C0() (the element index that fn_80356260 last stored for set 1). */
int fn_802B7CE0(void);
/* Returns false while fn_802E5810 reports false for UnkManager_80117514's instance; otherwise
 * returns fn_80356190(entry set of the table, pad). */
bool fn_802B7D00(int set, u32 pad);
/* The same through fn_80356260 (a button test). */
bool fn_802B7D5C(int set, u32 pad);
}

#endif
