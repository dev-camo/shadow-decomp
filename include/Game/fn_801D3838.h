#ifndef GAME_FN_801D3838_H
#define GAME_FN_801D3838_H

/* The functions of Game/fn_801D3838.cpp play the "sng_jin_" ADX files ("jingles" here, a name
 * inferred from the file names). Parameter names and the void returns are inferred; the behaviour
 * comes from the bodies. */
extern "C" {
/* Valid indices are 0 through 5; other values do nothing. For 3 and 4 it calls fn_801D3950, which
 * clears the started flag, so that the controller of Game/ActStageController.cpp starts the stage's
 * song again when its other conditions hold; for the others it calls AudioManager::StopJingle,
 * which does not take the index. Callers pair it with fn_801D3888 on the same index (the Awake task
 * of PlayerEffect.cpp in its constructor and destructor, for example); stopping the jingle is
 * inferred from that pairing. */
void fn_801D3838(int index);
/* Valid indices are 0 through 5; other values do nothing. Plays the jingle of that index: its "_j"
 * file name in the JP area, otherwise its "_e" one, through AudioManager::PlayBGM (as the
 * controller starts the stage's song) for 3 and 4 and through AudioManager::PlayJingle for the
 * others. */
void fn_801D3888(int index);
}

#endif
