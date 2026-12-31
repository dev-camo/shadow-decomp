#ifndef GAME_SYSTEM_WAITINITIALIZE_H
#define GAME_SYSTEM_WAITINITIALIZE_H

#include "Game/Common/GameSystem.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* WaitInitialize (class name from RTTI, base GameSystem): the GameSystem that
 * SystemModeManager::ChangeMode creates for MODE_WAITINIT (WaitInitialize.cpp). It waits 31
 * frames, then selects the next GameSystem (see Update). The size is the one that function
 * allocates. */
class WaitInitialize : public GameSystem {
  public:
    WaitInitialize();
    virtual ~WaitInitialize();
    /* Returns true at once. */
    virtual bool Initialize();
    /* Counts the calls (one a frame). From the 31st on it stores the mode that SystemModeManager's
     * GetStartMode returns (MODE_ADVERTISE) as the next one (SetNextMode) and returns 1, which ends
     * this object; before that it returns 0. */
    virtual int Update();
    /* Returns true. */
    virtual bool Finalize();
    /* Empty. */
    virtual void RequestExit();

    /* 0x4 */ s32 m_frameCount; /* cleared by the constructor (name inferred from Update) */
};
CHECK_SIZEOF(WaitInitialize, 0x8);

#endif
