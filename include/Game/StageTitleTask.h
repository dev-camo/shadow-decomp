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
    /* m_state values (names inferred from Open, Close, Update and Destroy, and from the motions of
     * the scene "StageTitle" in csdFiles/stageTitle/StageTitle.gncp: 0 "Open", 1 "Loop",
     * 2 "Close"). */
    enum State {
        STATE_IDLE = 0,
        STATE_OPEN = 1,
        /* Set by Close; the next Update starts the motion "Close" when it is still queued. */
        STATE_CLOSE = 2,
        /* The motion "Close" plays until it ends. */
        STATE_CLOSING = 3,
        /* Set at the start of Open; stays here if opening fails until Destroy. */
        STATE_OPENING = 4
    };

    /* Constructs the project and sets the state to STATE_IDLE. It does not write m_task: the
     * singleton's static storage, zero before construction, supplies its initial null. */
    UnkObject_80208D4C();

    /* In STATE_IDLE: enters STATE_OPENING, then, unless g_gameState.currentStage.isBoss is set,
     * formats the texture file name "csdFiles/stageTitle/StageTitle%04d%s.txd" from stageNumber and
     * the language suffix, and when FileManager::Instance() has that file loads the project with
     * those textures, queues the motions 1 ("Loop") and 2 ("Close") on the "StageTitle" scene,
     * starts motion 1 and enters STATE_OPEN. Returns true when the project loaded, whether or not
     * attaching the textures succeeded (TPjsCsd::LoadFile ignores that result); false otherwise,
     * and at once in any other state. A failed attempt stays in STATE_OPENING, so the title cannot
     * open again until Destroy. FileManager::Instance() must return a live file manager with a
     * non-null m_exists. */
    bool Open(int stageNumber);
    /* Outside STATE_IDLE: enters STATE_CLOSE and creates the StageTitleTask in RenderLevel_OnFade
     * when there is none (an allocation failure leaves none), which needs a live
     * RenderLevelManager::Instance(). It does not check that Open succeeded: after a failed Open
     * (STATE_OPENING) the next Update calls TPjsCsd::StartNextMotion without a project, so callers
     * close the title only after Open returned true. */
    void Close();
    /* STATE_OPEN: advances and draws the project. STATE_CLOSE: asks the project to start the next
     * queued motion, which is motion 2 unless a STATE_OPEN advance already started it at the end of
     * motion 1 (then nothing is queued and nothing starts), and enters STATE_CLOSING either way,
     * then continues as in STATE_CLOSING. STATE_CLOSING: calls Destroy once the project's
     * m_isPlaying is clear (its motion ended with nothing queued, as of the last advance),
     * otherwise advances and draws the project. STATE_OPENING does nothing. Returns false in
     * STATE_IDLE, true otherwise. */
    bool Update();
    /* Releases the project, enters STATE_IDLE, and marks the task finished and forgets it. */
    void Destroy();

    /* 0x00 */ TPjsCsd m_csd;
    /* 0x54 */ State m_state;
    /* 0x58 */ Task *m_task;
};
CHECK_SIZEOF(UnkObject_80208D4C, 0x5C);

#endif
