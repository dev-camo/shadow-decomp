#ifndef GAME_FN_802C8308_H
#define GAME_FN_802C8308_H

#include <dolphin/types.h>
#include "layout_check.h"

namespace SavedataAnalyzer {
class StoryCheck;
}

/* Singleton that owns the advertise mode's SavedataAnalyzer::StoryCheck instance (class, member
 * and method names inferred; original file name unknown). */
struct AdvStoryCheckHolder {
    /* Clears m_storyCheck. The game-data file (Game/fn_801E5840.cpp) constructs the only one as a
     * singleton's static object, which is what makes this the constructor. */
    AdvStoryCheckHolder();
    /* Allocates a SavedataAnalyzer::StoryCheck with UnkObject_800BB74C::Instance(), stores it in
     * m_storyCheck, and calls fn_801ABDB8() (m_storyCheck should not hold an unfreed object, and
     * allocation must succeed as fn_801ABDB8() is called without a null check; behaviour
     * inferred). */
    void Initialize();
    /* Deletes m_storyCheck when non-null without clearing the pointer (callers must not destroy
     * twice without reinitializing; behaviour inferred). */
    void Finalize();

    /* 0x0 */ SavedataAnalyzer::StoryCheck *m_storyCheck;
};
CHECK_SIZEOF(AdvStoryCheckHolder, 0x4);

/* Singleton that switches advertise-mode system BGM (class, enum, member and method names
 * inferred). */
struct AdvBgmSelector {
    enum BgmId {
        BGM_NONE = 0,
        BGM_TITLE = 1,
        BGM_SYNOPSIS = 2,
        BGM_MENU = 3,
        BGM_LIBRARY = 4,
        BGM_BATTLE = 5
    };

    /* Sets m_currentBgm to BGM_NONE. Constructor for the same reason as AdvStoryCheckHolder's. */
    AdvBgmSelector();
    /* Switches system BGM: BGM_NONE stops BGM and clears m_currentBgm; a nonzero bgmId (must be in
     * [BGM_TITLE, BGM_BATTLE]) that differs from m_currentBgm plays the next track in
     * s_bgmEntries[bgmId], advances and wraps its 2-slot index, and records bgmId (behaviour
     * inferred). */
    void SelectBgm(BgmId bgmId);

    /* 0x0 */ BgmId m_currentBgm;
};
CHECK_SIZEOF(AdvBgmSelector, 0x4);

#endif
