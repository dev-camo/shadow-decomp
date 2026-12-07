#ifndef GAME_TSTAGEINITALIZETASK_H
#define GAME_TSTAGEINITALIZETASK_H

#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* TStageInitalizeTask (class name from RTTI, original spelling): waits for TBlockManage to
 * finish loading, spawns players, and marks stage initialization complete. Member names are
 * placeholders/inferred. */
class TStageInitalizeTask : public Task {
  public:
    TStageInitalizeTask(Task *parent, u32 pendingMask);
    virtual ~TStageInitalizeTask();
    virtual void Update(float dt);

    bool fn_80176FE8(bool spawnPlayers);

    /* 0x28 */ u32 m_pendingMask;
    /* 0x2C */ s32 m_waitFrames;
    /* 0x30 */ s32 m_countdown;
    /* 0x34 */ Fn8040Vector3 m_startPos;
    /* 0x40 */ u8 m_blockTriggered;
};
CHECK_SIZEOF(TStageInitalizeTask, 0x48);

#endif
