#ifndef GAME_ACTSTAGECONTROLLER_H
#define GAME_ACTSTAGECONTROLLER_H

#include <dolphin/types.h>

class Task;

/* The functions of Game/ActStageController.cpp that other files call. The controller starts the
 * stage's song; the other functions play the "sng_jin_" ADX files ("jingles" here, a name inferred
 * from the file names). Parameter names and the void returns are inferred; the behaviour comes from
 * the bodies. */
extern "C" {
/* Valid indices are 0 through 5; other values do nothing. For 3 and 4 it calls fn_801D3950, which
 * clears the started flag, so that the controller's Update starts the stage's song again when its
 * other conditions hold; for the others it calls fn_801D5118, which does not take the index.
 * Callers pair it with fn_801D3888 on the same index (the Awake task of PlayerEffect.cpp in its
 * constructor and destructor, for example); stopping the jingle is inferred from that pairing. */
void fn_801D3838(int index);
/* Valid indices are 0 through 5; other values do nothing. Plays the jingle of that index: its "_j"
 * file name when lbl_8057D6A0.field_0x38.area is 0, otherwise its "_e" one, through fn_801D524C
 * (as the controller starts the stage's song) for 3 and 4 and through fn_801D5138 for the
 * others. */
void fn_801D3888(int index);
/* Sets flag 1 of the controller's flags, which keeps its Update from starting the stage's song
 * until the next construction or destruction of the controller clears the flags. */
void fn_801D3928(void);
/* Clears the controller's started flag and sets flag 0 of its flags. */
void fn_801D3950(void);
/* Creates the controller task under parent for the stage number stage (its one caller, at USA
 * 0x80178108, passes lbl_8057D6A0.field_0xA8.field_0x0). The task is constructed only when the
 * 0x28-byte allocation succeeds. */
void fn_801D3980(Task *parent, int stage);
}

#endif
