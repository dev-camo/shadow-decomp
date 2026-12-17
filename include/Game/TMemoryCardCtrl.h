#ifndef GAME_TMEMORYCARDCTRL_H
#define GAME_TMEMORYCARDCTRL_H

#include "Game/Task.h"
#include "layout_check.h"
#include <dolphin/types.h>

/* TMemoryCardCtrl (class name from the RTTI name of its vtable, USA (GUPE8P) 0x805528D8): the
 * memory-card task that UnkObject_802E4908 owns. Its file has no source yet; only the queries
 * that the save-cycle phases call are declared (placeholder names; behaviour from their bodies,
 * USA 0x80298E5C..0x80299A2C). */
class TMemoryCardCtrl : public Task {
  public:
    /* Returns fn_8029BC20 of the object at 0x28. */
    int fn_80298E5C();
    /* Returns fn_8029BBDC of the object at 0x28 and the word at 0xD4. */
    bool fn_80298E88();
    /* Returns the word at 0xCC. */
    int fn_80298EB4();
    /* Returns whether the word at 0xBC is nonzero. */
    int fn_80298EBC();
    /* Returns the word at 0xC4 while the word at 0xBC is 0, otherwise 0. */
    int fn_80299950();
    /* While the word at 0xBC is 0 and fn_8029BC18 of the object at 0x28 returns 0, calls
     * fn_80298ECC(this, 5, 0) and returns true; otherwise returns false. */
    bool fn_80299A2C();

    /* 0x28 */ u8 field_0x28[0x280 - 0x28]; /* not used by the declared queries' callers */
};
CHECK_SIZEOF(TMemoryCardCtrl, 0x280);

#endif
