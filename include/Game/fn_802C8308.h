#ifndef GAME_FN_802C8308_H
#define GAME_FN_802C8308_H

#include <dolphin/types.h>
#include "layout_check.h"

namespace SavedataAnalyzer {
class StoryCheck;
}

struct UnkHolder_802C8390 {
    /* Clears the pointer. The game-data file (Game/fn_801E5840.cpp) constructs the only one as a
     * singleton's static object, which is what makes this the constructor. */
    UnkHolder_802C8390();
    /* Allocates a SavedataAnalyzer::StoryCheck with UnkObject_800BB74C::Instance(), stores it in
     * field_0x0, and calls fn_801ABDB8() (field_0x0 should not hold an unfreed object, and
     * allocation must succeed as fn_801ABDB8() is called without a null check; behaviour
     * inferred). */
    void fn_802C8338();
    /* Deletes field_0x0 when non-null without clearing the pointer (callers must not destroy twice
     * without reinitializing; behaviour inferred). */
    void fn_802C8308();

    /* 0x0 */ SavedataAnalyzer::StoryCheck *field_0x0;
};
CHECK_SIZEOF(UnkHolder_802C8390, 0x4);

struct UnkBgmSelector_802C8460 {
    /* Sets the current id to 0. Constructor for the same reason as UnkHolder_802C8390's. */
    UnkBgmSelector_802C8460();
    /* Switches system BGM: bgmId 0 stops BGM and clears field_0x0; a nonzero bgmId (must be in
     * [1, 5]) that differs from field_0x0 plays the next track in lbl_80557B68[bgmId], advances
     * and wraps its 2-slot index, and records bgmId (behaviour inferred). */
    void fn_802C839C(int bgmId);

    /* 0x0 */ int field_0x0;
};
CHECK_SIZEOF(UnkBgmSelector_802C8460, 0x4);

#endif
