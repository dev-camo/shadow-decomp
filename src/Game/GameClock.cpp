/* The functions of GameClock, which is declared in Game/GameState.h (file name from the class). */
#include "Game/GameState.h"

/* Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

void GameClock::Init() {
    frameCount = 0;
    playFrameCount = 0;
    stageFrameCount = 0;
    stageTime = 0.0f;
    totalTime = 0.0f;
    timeLimit = 0.0f;
    remainingTime = 0.0f;
    savedRemainingTime = 0.0f;
}

void GameClock::Update(u8 paused) {
    frameCount++;
    if (!paused) {
        playFrameCount++;
        stageFrameCount++;
    }

    /* The global's frame time; stageTime holds while play is stopped. */
    if (!g_gameState.currentStage.IsStopped()) {
        stageTime += g_gameState.frameTime.characterFrameTime;
    }
    totalTime += g_gameState.frameTime.characterFrameTime;

    if (timeLimit > 0.0f) {
        remainingTime = timeLimit - stageTime;
        if (remainingTime < 0.0f) {
            remainingTime = 0.0f;
        }
    } else {
        remainingTime = -1.0f;
    }
}

void GameClock::ResetStageTime() {
    stageFrameCount = 0;
    stageTime = 0.0f;
}

void GameClock::ClearTimeLimit() {
    timeLimit = 0.0f;
    remainingTime = 0.0f;
    savedRemainingTime = 0.0f;
}

void GameClock::SetTimeLimit(float duration) {
    timeLimit = duration;
    remainingTime = duration;
    savedRemainingTime = duration;
}

void GameClock::SaveRemainingTime() {
    savedRemainingTime = remainingTime;
}

void GameClock::RestoreRemainingTime() {
    timeLimit = stageTime + savedRemainingTime;
    remainingTime = savedRemainingTime;
}
