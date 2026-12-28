#ifndef GAME_UNKMANAGER_80117578_H
#define GAME_UNKMANAGER_80117578_H

#include "Game/Task.h"
#include "layout_check.h"

/* The object that the singleton accessor Sonicteam::System::Singleton<UnkManager_80117578, ...>::
 * Instance (USA (GUPE8P) 0x80117578, kept in Game/SavePoint.cpp with its creating function at
 * 0x801175AC and called from other units) returns (placeholder name after that address; the
 * original class is unknown; method and member names inferred). Only the task pointer at 0x0 is
 * known. Open, IsFinished and Close are confirmed as member functions (receiving this in ecx) in
 * the North American Xbox release (0x286FF0, 0x286210 and 0x16FB30, with Close also expanded in
 * Open at 0x287009). */
class UnkManager_80117578 {
  public:
    UnkManager_80117578() : m_task(0) {}

    /* Finishes m_task when set and clears it (USA 0x80177FA4; name inferred). */
    void Close() {
        if (m_task != 0) {
            m_task->Finish();
            m_task = 0;
        }
    }

    /* Returns true when m_task is null or is not a ResultTask (class name from RTTI); otherwise
     * whether the ResultTask is in STATE_DONE or STATE_FAILED (behaviour from its body; the result
     * type is inferred). */
    bool IsFinished();
    /* Closes the manager's task (Close) and stores a new ResultTask of the given type, under
     * RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite), in m_task; returns true (USA
     * 0x80202688; the result type is inferred from the constant). */
    bool Open(int type);

    /* 0x0 */ Task *m_task;
};
CHECK_SIZEOF(UnkManager_80117578, 0x4);

#endif
