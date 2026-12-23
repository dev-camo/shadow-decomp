#ifndef GAME_TOBJBGM_H
#define GAME_TOBJBGM_H

#include <dolphin/types.h>

/* The free functions of Game/TObjBGM.cpp: they create and drive two TObjBGM tasks, which stream ADX
 * files through CRI ADXT handles, and two TObjSERIF tasks, which play files of the voice AFS
 * archive. The audio manager (USA 0x801D4B3C-0x801D6914) calls 21 of them and USA 0x80173444 calls
 * fn_801D7B0C; fn_801D78C4, fn_801D7B28 and fn_801D76A0 are called only within the file. Parameter
 * names and void returns are inferred; the behaviour comes from the bodies. */
extern "C" {
/* Initialises the ADX library (ADXGC_SetupDvdFs and ADXM_SetupThrd with null parameter records,
 * then ADXT_Init), allocates the ADXT work areas of the two BGM and the two voice tasks with
 * fn_80049B90 and sets the loaded voice archive to none (6). */
void fn_801D83AC(void);
/* Releases the work areas that fn_801D83AC allocated, sets the loaded voice archive to none (6) and
 * calls ADXT_Finish. */
void fn_801D830C(void);
/* Calls ADXM_ExecMain. */
void fn_801D82EC(void);
}

namespace IsndADX {
/* Loads the voice archive (PRS_VOICE_J.afs in the JP area, PRS_VOICE_E.afs otherwise) when
 * lbl_8057D6A0.field_0x58.field_0x4 differs from the value of the last load, then deletes and
 * recreates the BGM and the voice tasks under TaskManager::Instance()->GetTaskRoot(1). It waits for
 * the load in a busy loop. The North American Xbox release prints the function's name at its end
 * (0x25CEA0); whether IsndADX is a class or a namespace, and which of the functions around it
 * belong to it, is not known. */
void CreateTask();

} // namespace IsndADX
extern "C" {
/* Deletes the BGM and the voice tasks. */
void fn_801D7FF0(void);
/* Resets the BGM and the voice tasks: stops them and restores their initial state. */
void fn_801D7F74(void);
/* Copies name into BGM task 0 and starts it.
 * name is stored by TObjBGM::fn_801D7194: a null name skips the copy, so the start uses the file
 * name the task already holds (nothing starts when that name is empty); a non-null name must be a
 * terminated string of at most 31 characters (the strcpy at USA 0x801D71D0 copies it into a
 * 0x20-byte member). */
void fn_801D7F2C(const char *name);
/* Returns the file name of BGM task 0, or null when there is no task or its name is empty. */
const char *fn_801D7ED8(void);
/* Stops BGM task 0. */
void fn_801D7EAC(void);
/* Copies name into BGM task 1, starts it and switches BGM task 0 to state 6 with fn_801D7088
 * (muting it at once while it is still starting). When lbl_805EF978 is 1 it stops both tasks first
 * and leaves task 0 stopped instead.
 * name is stored by TObjBGM::fn_801D7194: a null name skips the copy, so the start uses the file
 * name the task already holds (nothing starts when that name is empty); a non-null name must be a
 * terminated string of at most 31 characters (the strcpy at USA 0x801D71D0 copies it into a
 * 0x20-byte member). */
void fn_801D7E10(const char *name);
/* Stops BGM task 1 and, unless lbl_805EF978 is 1, switches BGM task 0 from fading out (state 6)
 * to fading in (state 5). */
void fn_801D7DA0(void);
/* Marks the BGM tasks in states 1 through 6 paused (bit 0 of their byte at 0x2B) and pauses the
 * handles of those in states 2 through 6; pauses and marks the voice tasks in state 1. */
void fn_801D7CB8(void);
/* Resumes the handles of the BGM tasks in states 2 through 6 and clears the paused mark of every
 * BGM task; resumes the voice tasks in state 1 and clears their mark. */
void fn_801D7BE0(void);
/* Update calls it for BGM task 1 when the task's play time is reached or its file ends. Unless
 * lbl_805EF978 is 1, it switches task 0 from fading out (state 6) to fading in (state 5) and task 1
 * in states 2, 3, 5 and 6 to fading out (state 4); with lbl_805EF978 1 it stops task 1 and calls
 * fn_801D76A0. Nothing happens unless both tasks exist. */
void fn_801D7B28(void);
/* Returns the last ADXT_GetStat result of BGM task 0, or -1 when there is no task. */
int fn_801D7B0C(void);
/* Plays file fid of the voice archive on the voice task that fn_801D78C4 chooses, records priority
 * and id with it and returns the task's index, or -1 when fn_801D78C4 returns a negative index. */
int fn_801D7A50(int fid, int priority, int id);
/* Chooses a voice task for fn_801D7A50. A value wins over a task's priority p when p is not 3 and
 * either p is 0 or less or p is less than the value. When id is not negative and a task has id,
 * the result is that task if priority wins over its priority, else -1. Otherwise it is the first
 * existing task not in state 1; failing that, a task in state 1 whose priority priority wins over
 * (a later such task replaces the earlier choice when the earlier choice's priority wins over the
 * later task's priority too); failing that, -1. */
int fn_801D78C4(int id, s8 priority);
/* Stops the voice tasks whose file is fid. */
void fn_801D7830(int fid);
/* Stops both voice tasks. */
void fn_801D77AC(void);
/* Only when lbl_805EF978 is 1: restarts BGM task lbl_805EF979 and the other task, each with its
 * name at 0x70 when that is not empty and otherwise with its current name, then mutes the other
 * task (fn_801D7088's state 1 path) in states 1, 2, 3 and 5. */
void fn_801D76A0(void);
/* Stops both BGM tasks and the voice tasks, sets the ADX output to mono when mono is 1 (stereo
 * otherwise) and calls CreateTask when BGM task 0 existed at entry. */
void fn_801D763C(int mono);
/* Copies name into BGM task 1 and starts it; when lbl_805EF978 is 1 it stops both tasks first.
 * Otherwise, unlike fn_801D7E10, it leaves task 0 as it is.
 * name is stored by TObjBGM::fn_801D7194: a null name skips the copy, so the start uses the file
 * name the task already holds (nothing starts when that name is empty); a non-null name must be a
 * terminated string of at most 31 characters (the strcpy at USA 0x801D71D0 copies it into a
 * 0x20-byte member). */
void fn_801D75B0(const char *name);
/* Stops BGM task 1. */
void fn_801D756C(void);
/* Sets the target volume of both BGM tasks. */
void fn_801D7544(int volume);
/* Sets the target volume of both BGM tasks to -150 when lbl_8057D6A0.field_0x78 is 1, otherwise
 * to -100. */
void fn_801D7500(void);
}

#endif
