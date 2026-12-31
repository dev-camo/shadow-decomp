#ifndef GAME_STAGE_STATUS_LIFECOUNT_H
#define GAME_STAGE_STATUS_LIFECOUNT_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The lives of a player (names inferred, see StageStatus.h). The game calls them challenges: the
 * task that shows them and the rings is TGiRingChallenge (RTTI). */
class LifeCount {
  public:
    /* The value of g_gameState.clock.stageFrameCount when the count last changed. */
    u32 GetChangeFrame() const;
    int Get() const;
    /* Adds amount, keeps the count between 0 and 99 and returns it. With an amount of 0 it only
     * returns the count and does not count as a change. */
    int Add(int amount);
    /* Takes the count from the save data in hard mode and in story mode, but in stage 710 of story
     * mode from g_gameState.sequence.lastStoryLives. In other modes sets it to 5. */
    void Reset();

    /* 0x0 */ int m_count;
    /* 0x4 */ u32 m_changeFrame;
};
CHECK_SIZEOF(LifeCount, 0x8);

#endif
