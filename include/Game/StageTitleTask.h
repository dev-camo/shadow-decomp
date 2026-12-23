#ifndef GAME_STAGETITLETASK_H
#define GAME_STAGETITLETASK_H

#include "Game/Singleton.h"
#include "Game/TPjsCsd.h"
#include "Game/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The stage title display (placeholder class name after its constructor; the class has no RTTI): a
 * singleton that loads "csdFiles/stageTitle/StageTitle" with the stage's texture file, plays the
 * "StageTitle" scene and keeps a StageTitleTask alive while the title shows. Its functions are in
 * Game/StageTitleTask.cpp; Game/fn_801E5840.cpp creates the singleton. The TPjsCsd is a member, not
 * a base: the destructor copy (USA 0x801E6858) calls TPjsCsd's destructor without storing a vtable
 * pointer first. Method and member names are inferred. Open, Close and Destroy are taken from the
 * North American Xbox release, which prints "stage title OPEN", "CLOSE" and "DESTROY", in Japanese,
 * in the functions at 0x287630, 0x287740 and 0x287550. */
class UnkObject_80208D4C : public Sonicteam::System::Singleton<UnkObject_80208D4C> {
  public:
    /* Constructs the project and clears the state. It does not write m_task: the singleton's
     * static storage, zero before construction, supplies its initial null. */
    UnkObject_80208D4C();

    /* With the state 0: sets the state 4, then, unless lbl_8057D6A0.field_0xA8.field_0x9 is set,
     * formats the texture file name "csdFiles/stageTitle/StageTitle%04d%s.txd" from stage and the
     * language suffix, and when UnkFileManager_800371D8::Instance() has that file loads the project
     * with those textures, queues motions 1 and 2 on the "StageTitle" scene, starts motion 1 and
     * sets the state 1. Returns true when the project loaded, whether or not attaching the textures
     * succeeded (fn_8003F938 ignores that result); false otherwise, and at once in any other state.
     * A failed attempt leaves the state 4, so the title cannot open again until Destroy.
     * UnkFileManager_800371D8::Instance() must return a live file manager with a non-null lookup
     * function at 0x4. */
    bool Open(int stage);
    /* With the state not 0: sets the state 2 and creates the StageTitleTask under render level 15
     * when there is none (an allocation failure leaves none); creating it reads level 15 of the
     * live task-group object that UnkLayerManager_80046178::Instance() returns. It does not check
     * that Open succeeded: after a failed Open (state 4) the next Update calls fn_8003FB10 without
     * a project, so callers close the title only after Open returned true. */
    void Close();
    /* State 1: advances and draws the project. State 2: asks the project to start the next queued
     * motion, which is motion 2 unless a state-1 advance already started it at the end of motion 1
     * (then nothing is queued and nothing starts), and sets the state 3 either way, then continues
     * as in state 3. State 3: calls Destroy once the project's field_0x50 is clear (its motion
     * ended with nothing queued, as of the last advance), otherwise advances and draws the project.
     * State 4 does nothing. Returns false in state 0, true otherwise. */
    bool Update();
    /* Releases the project, sets the state 0, and marks the task finished and forgets it. */
    void Destroy();

    /* 0x00 */ TPjsCsd m_csd;
    /* 0 idle, 4 while Open tries, 1 open, 2 closing, 3 showing the second motion */
    /* 0x54 */ s32 m_state;
    /* 0x58 */ Task *m_task;
};
CHECK_SIZEOF(UnkObject_80208D4C, 0x5C);

#endif
