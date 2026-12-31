#ifndef GAME_SYSTEM_TICKCOUNT_H
#define GAME_SYSTEM_TICKCOUNT_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A number of processor ticks (names inferred). The functions are inline: the copies of the second
 * constructor and of operator- (USA (GUPE8P) 0x8004F098 and 0x8004EE64) lie directly behind Task's
 * constructor and Task::UpdateTimed, which call them, and those in the PS2 release (SLUS-21261,
 * 0x474130 and 0x473EA0) do too. */
struct TickCount {
    TickCount() : ticks(0) {}
    TickCount(u64 count) : ticks(count) {}

    TickCount operator-(const TickCount &other) const {
        return TickCount(ticks - other.ticks);
    }

    /* 0x00 */ u64 ticks;
};
CHECK_SIZEOF(TickCount, 0x8);

#endif
