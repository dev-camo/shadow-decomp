#ifndef GAME_WAITINITIALIZE_H
#define GAME_WAITINITIALIZE_H

#include "Game/GameSystem.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* WaitInitialize (class name from RTTI, base GameSystem): the GameSystem that
 * UnkObject_801E59B8::fn_801E5860 and fn_801E590C create for kind 1. Its functions are in a file
 * that has no source yet, so only the constructor and the overrides are declared. The
 * constructor (USA (GUPE8P) 0x8020D1A4) clears the word at 0x4. The size is the one those
 * functions allocate. */
class WaitInitialize : public GameSystem {
  public:
    WaitInitialize();
    /* GameSystem's four slots are pure and the game creates this class, so it overrides them
     * (their bodies are not represented here). */
    virtual bool UnkSlot1();
    virtual int UnkSlot2();
    virtual bool UnkSlot3();
    virtual void UnkSlot4();

    /* 0x4 */ u32 field_0x4;
};
CHECK_SIZEOF(WaitInitialize, 0x8);

#endif
