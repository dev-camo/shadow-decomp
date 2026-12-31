#ifndef GAME_GAMEINFO_STAGETITLETASK_H
#define GAME_GAMEINFO_STAGETITLETASK_H

#include "Game/System/Singleton.h"
#include "Game/System/TPjsCsd.h"
#include "Game/System/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The stage title manager (class name inferred from its role and StageTitleTask; the class has no
 * RTTI): a singleton that loads "csdFiles/stageTitle/StageTitle" with the stage's texture file and
 * plays the "StageTitle" scene. While the loading screen is shown, CNowLoadingThread::Draw calls
 * Update directly; Close then creates a StageTitleTask to keep updating and drawing the closing
 * animation until Destroy finishes it. Its functions are in StageTitleTask.cpp;
 * SystemModeManager.cpp creates the singleton. The TPjsCsd is a member, not a base: the destructor
 * copy (USA (GUPE8P) 0x801E6858) calls TPjsCsd's destructor without storing a vtable pointer first.
 * Method and member names are inferred. Open, Close and Destroy follow the Japanese diagnostic
 * strings ("stage title OPEN", "CLOSE" and "DESTROY") passed to the stub at 0xE53B0 (single ret)
 * from 0x287630, 0x287740 and 0x287550 in the North American Xbox release. */
class StageTitleManager : public Sonicteam::System::Singleton<StageTitleManager> {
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
        /* Set at the start of Open; stays here if opening fails until Close or Destroy. */
        STATE_OPENING = 4
    };

    /* Constructs the project and sets the state to STATE_IDLE. It does not write m_task: the
     * singleton's static storage, zero before construction, supplies its initial null. */
    StageTitleManager();

    /* In STATE_IDLE: enters STATE_OPENING, then, unless g_gameState.currentStage.isBoss is set,
     * formats the texture file name "csdFiles/stageTitle/StageTitle%04d%s.txd" from stageNumber and
     * the language suffix, and when FileManager::Instance() has that file loads the project with
     * those textures, queues the motions 1 ("Loop") and 2 ("Close") on the "StageTitle" scene,
     * starts motion 1 and enters STATE_OPEN. Returns true when the project loaded, whether or not
     * attaching the textures succeeded (TPjsCsd::LoadFile ignores that result); false otherwise,
     * and at once in any other state. A failed attempt stays in STATE_OPENING until Close or
     * Destroy, so the title cannot open again until Destroy returns it to STATE_IDLE.
     * FileManager::Instance() must return a live file manager with a non-null m_exists. */
    bool Open(int stageNumber);
    /* Outside STATE_IDLE: enters STATE_CLOSE and creates the StageTitleTask in RenderLevel_OnFade
     * when there is none (an allocation failure leaves none), which needs a live
     * RenderLevelManager::Instance(). CNowLoadingThread's destructor calls Close for a nonnegative
     * stage number when m_destroyTitle is 0 (both Open calls in NowLoading.cpp ignore Open's return
     * value). After a failed Open (STATE_OPENING) the motion queue is empty, so StartNextMotion
     * returns false on the next Update; STATE_CLOSING then calls Destroy if m_isPlaying is clear,
     * or else leaves the task in STATE_CLOSING because TPjsCsd::Update does not clear m_isPlaying
     * without a project. */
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
CHECK_SIZEOF(StageTitleManager, 0x5C);

#endif
