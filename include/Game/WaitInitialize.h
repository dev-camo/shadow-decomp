#ifndef GAME_WAITINITIALIZE_H
#define GAME_WAITINITIALIZE_H

#include "Game/GameSystem.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* WaitInitialize (class name from RTTI, base GameSystem): the GameSystem that
 * UnkObject_801E59B8::fn_801E5860 and fn_801E590C create for MODE_WAITINIT
 * (Game/WaitInitialize.cpp). It waits 31 frames, then selects the next GameSystem (see UnkSlot2).
 * The size is the one those functions allocate. */
class WaitInitialize : public GameSystem {
  public:
    WaitInitialize();
    virtual ~WaitInitialize();
    /* Returns true at once. */
    virtual bool UnkSlot1();
    /* Counts the calls (one a frame). From the 31st on it stores the mode that UnkObject_801E59B8's
     * fn_801E5850 returns (MODE_ADVERTISE) as the next one (fn_801E5858) and returns 1, which ends
     * this object; before that it returns 0. */
    virtual int UnkSlot2();
    /* Returns true. */
    virtual bool UnkSlot3();
    /* Empty. */
    virtual void UnkSlot4();

    /* 0x4 */ s32 m_frameCount; /* cleared by the constructor (name inferred from UnkSlot2) */
};
CHECK_SIZEOF(WaitInitialize, 0x8);

#endif
