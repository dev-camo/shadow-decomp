#ifndef GAME_SOUND_ACTSTAGECONTROLLER_H
#define GAME_SOUND_ACTSTAGECONTROLLER_H

#include <dolphin/types.h>

class Task;

/* The functions of ActStageController.cpp that other files call. The controller starts the
 * stage's song. The names of the functions and parameters and the void returns are inferred. */

/* Keeps the controller from starting the stage's song until another controller is created or this
 * one is deleted. */
void DisableStageBGM();
/* Makes the controller start the stage's song again, when its other conditions hold. */
void RestartStageBGM();
/* Creates the controller task under parent for the stage with the number stageNumber (its one
 * caller, at USA 0x80178108, passes g_gameState.currentStage.stageNumber). The task is constructed
 * only when the 0x28-byte allocation succeeds. */
void CreateActStageController(Task *parent, int stageNumber);

#endif
