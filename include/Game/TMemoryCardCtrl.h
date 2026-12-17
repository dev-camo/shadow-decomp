#ifndef GAME_TMEMORYCARDCTRL_H
#define GAME_TMEMORYCARDCTRL_H

#include "Game/Task.h"
#include "layout_check.h"
#include <dolphin/types.h>

/* TMemoryCardCtrl (class name from the RTTI name of its vtable, USA (GUPE8P) 0x805528D8): the
 * memory-card task that UnkObject_802E4908 owns. Its file has no source yet; only the queries
 * that the save-cycle phases call are declared (placeholder names; behaviour from their bodies,
 * USA 0x80298E5C..0x80299B4C). */
class TMemoryCardCtrl : public Task {
  public:
    /* Returns fn_8029BC20 of the object at 0x28. */
    int fn_80298E5C();
    /* Stores flag in the byte at 0x27C (meaning unknown). The save phase clears it in state 13
     * before falling through to state 14 and sets it in state 15 once the task has finished. */
    void fn_80298E80(bool flag);
    /* Returns fn_8029BBDC of the object at 0x28 and the word at 0xD4. */
    bool fn_80298E88();
    /* Returns the word at 0xCC. */
    int fn_80298EB4();
    /* Returns whether the word at 0xBC is nonzero. */
    int fn_80298EBC();
    /* Returns the word at 0xC4 while the word at 0xBC is 0, otherwise 0. */
    int fn_80299950();
    /* The next six start an operation: while the word at 0xBC is 0 and fn_8029BC18 of the object
     * at 0x28 returns 0, each calls fn_80298ECC(this, operation, 0) and returns true; otherwise it
     * returns false. Operations 8, 7, 5, 1, 4 and 2 in address order. */
    bool fn_8029996C();
    bool fn_802999CC();
    bool fn_80299A2C();
    bool fn_80299A8C();
    bool fn_80299AEC();
    bool fn_80299B4C();

    /* 0x28 */ u8 field_0x28[0x280 - 0x28]; /* not used by the declared queries' callers */
};
CHECK_SIZEOF(TMemoryCardCtrl, 0x280);

#endif
