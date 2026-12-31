#ifndef GAME_GAMEINFO_RESULTMANAGER_H
#define GAME_GAMEINFO_RESULTMANAGER_H

#include "Game/System/Task.h"
#include "layout_check.h"

/* Result screen kinds (enum and enumerator names inferred from s_openMotions and the score tables
 * in ResultTask.cpp; four-byte enumeration in the GameCube builds, single-byte enumeration in
 * the PS2 release (SLUS-21261) at 0x4BF424 and 0x4C0880). */
enum ResultType {
    RESULT_TYPE_HERO = 0,
    RESULT_TYPE_DARK = 1,
    RESULT_TYPE_NORMAL = 2,
    RESULT_TYPE_BOSS = 3
};

/* Opens and closes the result screen (names inferred). The accessor of its singleton is at USA
 * (GUPE8P) 0x80117578, in SavePoint.cpp. Open, IsFinished and Close are confirmed as member
 * functions (receiving this in ecx) in the North American Xbox release (0x286FF0, 0x286210 and
 * 0x16FB30, with Close also expanded in Open at 0x287009). */
class ResultManager {
  public:
    ResultManager() : m_task(0) {}

    /* Finishes m_task when set and clears it (USA 0x80177FA4; name inferred). */
    void Close() {
        if (m_task) {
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
     * 0x80202688; the result type is inferred from the constant; forwards type directly to
     * ResultTask::ResultTask in the PS2 release (SLUS-21261) at 0x4BEFE0). */
    bool Open(ResultType type);

    /* 0x0 */ Task *m_task;
};
CHECK_SIZEOF(ResultManager, 0x4);

#endif
