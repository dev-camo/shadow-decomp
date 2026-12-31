#ifndef GAME_SYSTEM_TICKCOUNTER_H
#define GAME_SYSTEM_TICKCOUNTER_H

#include "Game/System/TickCount.h"
#include "layout_check.h"

/* Reads the processor's tick counter (names inferred). It has no data, and its constructor and
 * destructor are empty here; in the PS2 release (SLUS-21261, 0x66A5B0 and 0x66A550) they set up and
 * stop the timer that GetTick reads. */
class TickCounter {
  public:
    TickCounter();
    ~TickCounter();

    TickCount GetTick();
};
CHECK_SIZEOF(TickCounter, 0x1);

#endif
