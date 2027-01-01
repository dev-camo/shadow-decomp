#ifndef GAME_STAGE_STAGEINITALIZETASK_H
#define GAME_STAGE_STAGEINITALIZETASK_H

#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* TStageInitalizeTask (class name from RTTI, with the spelling of the original) sets the stage up
 * once its blocks are loaded: it creates the players and puts them into their places, or only waits
 * for the blocks when the players are there already. Then it shows the players, marks the stage as
 * ready to be played (StageManager::m_isInitialized) and lets StageAction::InitAction go on. Method
 * and member names are inferred. */
class TStageInitalizeTask : public Task {
  public:
    /* The steps that the constructor gets as a mask. */
    enum {
        STEP_SPAWN_PLAYERS = 0x1, /* creates the players, at the start of the stage */
        STEP_KEEP_PLAYERS = 0x2   /* keeps the players, after a continue or a restart */
    };

    TStageInitalizeTask(Task *parent, u32 pendingSteps);
    virtual ~TStageInitalizeTask();
    virtual void Update(float dt);

    /* Returns false until the blocks around the start position are loaded. Then it creates and
     * places the players when spawnPlayers is set, turns the first one into Super Shadow in the
     * stage of the last boss, lets the blocks follow the camera again and returns true. */
    bool SetupPlayers(bool spawnPlayers);

    static const char *s_name;

    /* 0x28 */ u32 m_pendingSteps;
    /* Counts the updates in which no step is left. In the third one the stage begins. */
    /* 0x2C */ s32 m_waitFrames;
    /* The updates until the background reading goes on, which the constructor of StageManager has
     * paused (TBGReadManager::SetPaused). */
    /* 0x30 */ s32 m_countdown;
    /* Where the first player starts. The block manager keeps a pointer to it and loads the blocks
     * around it (TBlockManage::SetPosition). */
    /* 0x34 */ Vector3 m_startPosition;
    /* Set once the block manager has the start position. */
    /* 0x40 */ bool m_blocksRequested;
};
CHECK_SIZEOF_GC(TStageInitalizeTask, 0x48);
CHECK_SIZEOF_PS2(TStageInitalizeTask, 0x60);

/* TStageKeyNoInput (class name from RTTI) ends the stage with EndMode::Exit when the first player
 * has held none of four buttons and has not moved the stick for timeout seconds. The stage manager
 * creates it only in the demonstration versions ROM_E3_TITLE and ROM_TGS. Member names are
 * inferred. */
class TStageKeyNoInput : public Task {
  public:
    TStageKeyNoInput(Task *parent, float timeout);
    virtual ~TStageKeyNoInput();
    virtual void Update(float dt);

    /* 0x28 */ float m_elapsed;
    /* 0x2C */ float m_timeout;
    /* The updates before the time starts to run. */
    /* 0x30 */ s32 m_delayFrames;
};
CHECK_SIZEOF(TStageKeyNoInput, 0x38);

/* Puts the two players where they start (SavePoints::GetCurrentPosition). With useOffset the second
 * one stands 10 units beside its start position. In a flashback and in a stage that is only the
 * scene of an event (StageManager::m_isEventOnly) it only puts the first player far away, at
 * (-100000, -100000, -100000) (name inferred; USA (GUPE8P) 0x80176E84). */
void PlacePlayers(bool useOffset);

#endif
