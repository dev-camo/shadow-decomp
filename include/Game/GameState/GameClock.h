#ifndef GAME_GAMESTATE_GAMECLOCK_H
#define GAME_GAMESTATE_GAMECLOCK_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The frame and time counters at 0x88 of g_gameState (name inferred, like those of the functions).
 * The meanings of the members are inferred from the functions and from their users. */
struct GameClock {
    /* Sets the limit to the current time plus savedRemainingTime and the remaining time to
     * savedRemainingTime. */
    void RestoreRemainingTime();
    /* Saves the remaining time in savedRemainingTime. */
    void SaveRemainingTime();
    /* Stores duration as the limit, the remaining time and savedRemainingTime. */
    void SetTimeLimit(float duration);
    /* Clears the limit, the remaining time and savedRemainingTime. */
    void ClearTimeLimit();
    /* Clears stageFrameCount and stageTime. */
    void ResetStageTime();
    /* Advances the record by one frame of g_gameState's frame time; while paused (the caller passes
     * g_tasksPaused) playFrameCount and stageFrameCount hold. */
    void Update(bool paused);
    /* Clears every member. */
    void Init();

    /* Counts every frame. */
    /* 0x00 */ u32 frameCount;
    /* Counts the frames in which the game is not paused. The save data keeps it as the time
     * played. */
    /* 0x04 */ u32 playFrameCount;
    /* Counts the same frames, but ResetStageTime clears it. The marks of when a score or a life was
     * added come from it. */
    /* 0x08 */ u32 stageFrameCount;
    /* The seconds of the stage in which play was not stopped (CurrentStage::IsStopped);
     * ResetStageTime clears it. The slow motion slows it down, as it does totalTime. */
    /* 0x0C */ float stageTime;
    /* The seconds of all frames. */
    /* 0x10 */ float totalTime;
    /* The value of stageTime at which remainingTime reaches zero; 0 or less means no limit. */
    /* 0x14 */ float timeLimit;
    /* timeLimit minus stageTime, not below 0, or -1 while there is no limit. */
    /* 0x18 */ float remainingTime;
    /* The duration that RestoreRemainingTime restarts the limit with; SaveRemainingTime saves
     * remainingTime here. */
    /* 0x1C */ float savedRemainingTime;
};
CHECK_SIZEOF(GameClock, 0x20);

#endif
