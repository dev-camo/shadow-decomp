#ifndef GAME_UNKOBJECT_802B7534_H
#define GAME_UNKOBJECT_802B7534_H

#include "Game/AdvBase.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The singleton that holds the current advertise-mode phase (original class name unknown). The
 * phase numbers are 1 Title, 2 Option, 3 and 4 StoryLibrary, 5 Synopsis, 6 SelectMode, 7
 * BattleMode, 8 Movie, 9 MemoryCheck and 10 Logo; 0 and other values create none. */
class UnkObject_802B7534 {
  public:
    /* Requests phase 1 (the request takes effect on the next fn_802B6470). */
    UnkObject_802B7534();
    /* Requests phase; returns true. */
    bool fn_802B7528(int phase);
    /* Applies the request (fn_802B6470) and returns the current phase's UnkSlot1, or false when
     * there is no phase. */
    bool fn_802B74D8();
    /* Returns the current phase's UnkSlot2, or false when there is no phase. */
    bool fn_802B7498();
    /* When the requested phase differs from the current one, releases the current phase and
     * creates the requested one. */
    void fn_802B6470();

    /* 0x0 */ s32 field_0x0; /* requested phase */
    /* 0x4 */ s32 field_0x4; /* current phase; not set by the constructor */
    /* 0x8 */ boost::shared_ptr<AdvReal::AdvBase> field_0x8;
};
CHECK_SIZEOF(UnkObject_802B7534, 0x10);

#endif
