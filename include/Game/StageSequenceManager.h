#ifndef GAME_STAGESEQUENCEMANAGER_H
#define GAME_STAGESEQUENCEMANAGER_H

#include "Game/GameSystem.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace StageSequence {

/* StageSequence::Manager (class name from RTTI, base GameSystem): the GameSystem that
 * UnkObject_801E59B8::fn_801E5860 and fn_801E590C create for kind 5. Its functions are in a file
 * that has no source yet, so only the constructor and the overrides are declared. The
 * constructor (USA (GUPE8P) 0x802CF24C) stores -1 in the word at 0x4 and constructs the member
 * at 0x8 with fn_802CF1C4. The size is the one those functions allocate. */
class Manager : public GameSystem {
  public:
    Manager();
    /* GameSystem's four slots are pure and the game creates this class, so it overrides them
     * (their bodies are not represented here). */
    virtual bool UnkSlot1();
    virtual int UnkSlot2();
    virtual bool UnkSlot3();
    virtual void UnkSlot4();

    /* 0x4 */ s32 field_0x4;
    /* 0x8 */ u8 field_0x8[0x10 - 0x8];
};
CHECK_SIZEOF(StageSequence::Manager, 0x10);

} // namespace StageSequence

#endif
