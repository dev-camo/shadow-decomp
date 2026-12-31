#ifndef GAME_SYSTEM_PARTFRAMESEARCH_H
#define GAME_SYSTEM_PARTFRAMESEARCH_H

#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* What the ELEC_FIREWALL and ELEC_CORE gadgets and ElecSecurityCode pass to
 * GadgetModelInfo::ForAllParts as the user data of their part callback FindPartFrame (the same
 * body, one copy in each file): the id of the part to look for and the frame found (names
 * inferred). GadgetUtility::FrameSearch has the same members, but its id is that of a frame. */
struct PartFrameSearch {
    PartFrameSearch() : id(0), frame(0) {}

    /* 0x0 */ s32 id;
    /* 0x4 */ RwFrame *frame;
};
CHECK_SIZEOF(PartFrameSearch, 0x8);

#endif
