#ifndef GAME_STAGE_STATUS_RINGCOUNT_H
#define GAME_STAGE_STATUS_RINGCOUNT_H

#include "layout_check.h"

/* The rings of a player (names inferred, see StageStatus.h). */
class RingCount {
  public:
    int Get() const;
    /* Adds amount and keeps the count from falling below 0. Returns how many times 1000 fits into
     * the sum, and keeps the rest. */
    int Add(int amount);
    /* Sets the count to 50 in the stage of the last boss (StageInfo::FLAG_LAST_BOSS), otherwise to
     * 0. */
    void Reset();

    /* 0x0 */ int m_count;
};
CHECK_SIZEOF(RingCount, 0x4);

#endif
