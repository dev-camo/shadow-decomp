#ifndef GAME_ADVERTISE_ADVMODEMANAGER_H
#define GAME_ADVERTISE_ADVMODEMANAGER_H

#include "Game/Advertise/AdvBase.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The singleton that holds the current advertise mode and its phase (class, method and member
 * names inferred from use; the original class name is unknown). */
class AdvModeManager {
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

    /* Requests MODE_TITLE (the request takes effect on the next ApplyModeChange). */
    AdvModeManager();
    /* Requests mode; returns true. */
    bool RequestMode(int mode);
    /* Applies any pending mode request (ApplyModeChange) and returns the current phase's Update,
     * or false when there is no phase. */
    bool Update();
    /* Returns the current phase's Draw, or false when there is no phase. */
    bool Draw();
    /* When m_requestedMode differs from m_currentMode, releases the current phase and creates the
     * phase of the requested mode. */
    void ApplyModeChange();

    /* Requested and current modes (Mode values; the PS2 release (SLUS-21261) loads both as 4-byte
     * words at 0x597714 and 0x597718, where an enumeration with these values would be one byte,
     * so they stay s32). */
    /* 0x0 */ s32 m_requestedMode;
    /* 0x4 */ s32 m_currentMode; /* not set by the constructor */
    /* 0x8 */ boost::shared_ptr<AdvReal::AdvBase> m_phase;
};
CHECK_SIZEOF(AdvModeManager, 0x10);

#endif
