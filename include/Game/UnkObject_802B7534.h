#ifndef GAME_UNKOBJECT_802B7534_H
#define GAME_UNKOBJECT_802B7534_H

#include "Game/AdvBase.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The singleton that holds the current advertise mode and its phase (original class name
 * unknown). */
class UnkObject_802B7534 {
  public:
    /* The advertise modes. The North American Xbox release prints each change as "Advertise Mode
     * Change -> " with the name of the new mode (0x28CCF0), such as StoryMode; the enumerators are
     * named after these texts. The name of the type is inferred. MODE_STORY_MODE and MODE_LIBRARY
     * both create AdvReal::StoryLibrary's phase; MODE_NONE and other values create none. */
    enum Mode {
        MODE_NONE,
        MODE_TITLE,
        MODE_OPTION,
        MODE_STORY_MODE,
        MODE_LIBRARY,
        MODE_SYNOPSIS,
        MODE_SELECT_MODE,
        MODE_BATTLE_MODE,
        MODE_MOVIE,
        MODE_MEMORY_CHECK,
        MODE_LOGO
    };

    /* Requests MODE_TITLE (the request takes effect on the next fn_802B6470). */
    UnkObject_802B7534();
    /* Requests mode; returns true. */
    bool fn_802B7528(int mode);
    /* Applies the request (fn_802B6470) and returns the current phase's UnkSlot1, or false when
     * there is no phase. */
    bool fn_802B74D8();
    /* Returns the current phase's UnkSlot2, or false when there is no phase. */
    bool fn_802B7498();
    /* When the requested mode differs from the current one, releases the current phase and creates
     * the phase of the requested mode. */
    void fn_802B6470();

    /* 0x0 */ s32 field_0x0; /* requested mode */
    /* 0x4 */ s32 field_0x4; /* current mode; not set by the constructor */
    /* 0x8 */ boost::shared_ptr<AdvReal::AdvBase> field_0x8;
};
CHECK_SIZEOF(UnkObject_802B7534, 0x10);

#endif
