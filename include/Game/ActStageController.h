#ifndef GAME_ACTSTAGECONTROLLER_H
#define GAME_ACTSTAGECONTROLLER_H

#include <dolphin/types.h>

class Task;

/* The functions of Game/ActStageController.cpp that other files call. The controller starts the
 * stage's song. Parameter names and the void returns are inferred; the behaviour comes from the
 * bodies. */
extern "C" {
/* Sets flag 1 of the controller's flags, which keeps its Update from starting the stage's song
 * until the next construction or destruction of the controller clears the flags. */
void fn_801D3928(void);
/* Clears the controller's started flag and sets flag 0 of its flags. */
void fn_801D3950(void);
/* Creates the controller task under parent for the stage with the number stageNumber (its one
 * caller, at USA 0x80178108, passes g_gameState.currentStage.stageNumber). The task is constructed
 * only when the 0x28-byte allocation succeeds. */
void fn_801D3980(Task *parent, int stageNumber);
}

#endif
