#ifndef GAME_SOUND_ISNDADX_H
#define GAME_SOUND_ISNDADX_H

#include <dolphin/types.h>
#include "Game/GameState/LanguageSettings.h"

class TObjBGM;
class TObjSERIF;

/* The game's streams: two TObjBGM tasks, which stream ADX files through CRI ADXT handles, and two
 * TObjSERIF tasks, which play files of the voice AFS archive. Task 0 of the former plays the
 * stage's music, task 1 the jingles, during which task 0 fades out. All members are static.
 *
 * The class has no RTTI. The North American Xbox release prints its name in CreateTask (0x25CEA0).
 * An unstripped PS2 binary of Sonic Heroes has the class with the same functions in the same order
 * and gives the names of the functions and of the static members ("local_speach" is spelled like
 * that there), except where a comment says that the name is inferred. The names of the parameters
 * are inferred. */
class IsndADX {
  public:
    /* Initialises the ADX library, allocates the ADXT work areas of the four tasks with
     * AllocateMemory and sets local_speach to LANGUAGE_COUNT. */
    static void Initialize();
    /* Releases the work areas that Initialize allocated, sets local_speach to LANGUAGE_COUNT and
     * calls ADXT_Finish. */
    static void Finalize();
    /* Calls ADXM_ExecMain. */
    static void ExecMain();
    /* Loads the voice archive (PRS_VOICE_J.afs in the JP area, PRS_VOICE_E.afs otherwise) when
     * g_gameState.languageSettings.voiceLanguage differs from the value of the last load, then
     * deletes and creates the four tasks again under the Audio root. It waits for the load in a
     * busy loop. */
    static void CreateTask();
    /* Deletes the four tasks. */
    static void DestroyTask();
    /* Stops the four tasks and restores their initial state. */
    static void Reset();
    /* Plays the file name on task 0. A null name skips the copy (TObjBGM::SetFileName), so the file
     * name that the task already holds is played, or nothing when that is empty; any other name
     * must be a terminated string of at most 31 characters. */
    static void BGM_Play(const char *name);
    /* Returns the file name of task 0, or null when there is no task or its name is empty. */
    static const char *BGM_GetFileName();
    /* Stops task 0. */
    static void BGM_Stop();
    /* Plays the file name on task 1 (see BGM_Play for name) and fades task 0 out, which is muted at
     * once while it is still starting. With special_mode 1 it stops both tasks first and leaves
     * task 0 stopped. */
    static void Jingle_Play(const char *name);
    /* Stops task 1 and, unless special_mode is 1, fades task 0 in again. */
    static void Jingle_Stop();
    /* Pause the four tasks and let them go on. */
    static void ALL_Pause();
    static void ALL_Release();
    /* TObjBGM::Update calls it for task 1 when the task's end time is reached or its file ends.
     * Unless special_mode is 1, it fades task 0 in again and task 1 out; otherwise it stops task 1
     * and calls BGM_SetMainPlay_Cross. Nothing happens unless both tasks exist. */
    static void BGM_ReqCrossIn();
    /* Returns the last ADXT_GetStat result of task 0, or -1 when there is no task. */
    static int BGM_GetStatus();
    /* Plays file fid of the voice archive on the voice task that GetSerifHandle chooses for id and
     * level, and returns that task's index, or -1 when there is none. */
    static int Serif_Play(int fid, s8 level, int id);
    /* Chooses a voice task. When id is not negative and a task has it, the result is that task if
     * level may replace its level (GetIsLevelGreater), else -1. Otherwise it is the first task that
     * plays nothing; failing that, a task whose level may be replaced by level; failing that, -1.
     * Of two tasks that may be replaced it is the second one if the level of the first may replace
     * the level of the second as well, else the first. */
    static int GetSerifHandle(int id, int level);
    /* Whether a voice with level may replace one with the level playing: when playing is not
     * positive, or when it is less than level and not 3. GetSerifHandle expands it. */
    static bool GetIsLevelGreater(s8 level, s8 playing);
    /* Stops the voice tasks that play file fid (name inferred). */
    static void Serif_StopFile(int fid);
    /* Stops both voice tasks. */
    static void Serif_AllStop();
    /* Only with special_mode 1: plays the main files of task now_current and of the other task and
     * mutes the other one. A task with an empty main file name keeps its current file. */
    static void BGM_SetMainPlay_Cross();
    /* Stops all tasks, sets the ADX output to mono when mode is SOUND_MODE_MONO (stereo otherwise)
     * and creates the tasks again if task 0 existed. */
    static void ChangeSoundMode(int mode);
    /* Plays the file name on task 1 like Jingle_Play, but leaves task 0 as it is unless
     * special_mode is 1 (name inferred). */
    static void SubBGM_Play(const char *name);
    /* Stops task 1 (name inferred). */
    static void SubBGM_Stop();
    /* Sets the volume of tasks 0 and 1 (name inferred). */
    static void BGM_SetVolume(int volume);
    /* Sets the volume of tasks 0 and 1 to that of the sound mode: -150 when g_gameState.soundMode
     * is SOUND_MODE_MONO, otherwise -100 (name inferred). */
    static void BGM_ResetVolume();

    /* The tasks and their ADXT work areas. */
    static TObjBGM *BGMTask[2];
    static void *BGMWork[2];
    static TObjSERIF *SerifTask[2];
    static void *SerifWork[2];
    /* The value of g_gameState.languageSettings.voiceLanguage at CreateTask's last successful load
     * of the voice archive; LANGUAGE_COUNT initially and after a failed load, Initialize or
     * Finalize. */
    static Language local_speach;
    /* 1 while the two BGM tasks play together and change between each other. CreateTask sets both
     * to 0 and nothing else sets them, so the code for special_mode 1 never runs. */
    static s8 special_mode;
    static s8 now_current; /* the BGM task that is heard with special_mode 1 */
};

#endif
