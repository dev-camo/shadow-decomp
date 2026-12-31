#ifndef GAME_STAGE_STATUS_SCORECOUNTERS_H
#define GAME_STAGE_STATUS_SCORECOUNTERS_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The scores of a player (names inferred, see StageStatus.h). TGiScoreDisplay shows them. In the
 * PS2 release (SLUS-21261) the number of a score is one byte, so it is an enumeration. */
class ScoreCounters {
  public:
    enum Kind { NORMAL, HERO, DARK };

    /* Adds amount to a score, unless it is 0. */
    void Add(Kind kind, int amount);
    void Reset();

    /* 0x00 */ int m_normalScore;
    /* 0x04 */ int m_heroScore;
    /* 0x08 */ int m_darkScore;
    /* The value of g_gameState.clock.stageFrameCount at the last change of each score; nothing
     * reads it. */
    /* 0x0C */ u32 m_changeFrames[3];
};
CHECK_SIZEOF(ScoreCounters, 0x18);

#endif
