#ifndef GAME_STAGEMANAGER_H
#define GAME_STAGEMANAGER_H

#include <dolphin/types.h>
#include "layout_check.h"

/* StageManager (class name from RTTI, vtable at USA 0x8052BE04): 0x2C-byte controller managing an
 * active stage session. Created by the StageSequence::*::Phase implementations and polled each
 * frame via UnkSlot1() / UnkSlot2(). */
class StageManager {
  public:
    StageManager(s32 stageId, bool arg1);
    virtual ~StageManager();
    /* Advances the stage session and returns a status code (1 = running, 2 = exit sequence,
     * 3..6 = round/stage completion or restart outcomes). */
    virtual int UnkSlot1();
    /* Per-frame secondary/draw callback (vtable slot +0x10). */
    virtual void UnkSlot2();

    /* 0x04 */ u8 field_0x04[0x2C - 0x04];
};
CHECK_SIZEOF(StageManager, 0x2C);

/* 0x230-byte global at USA .bss 0x80584720 (placeholder name; original type unknown).
 * StageSequence::PlayOnce reads field_0x00, StageSequence::PlayEvent reads field_0x08,
 * StageSequence::Play2POnce reads field_0x0C, and StageSequence::Play2PThree reads
 * field_0x10[0..2] as the stage IDs to launch. */
struct UnkGlobal_80584720 {
    /* 0x00 */ s32 field_0x00;
    /* 0x04 */ u8 field_0x04[0x08 - 0x04];
    /* 0x08 */ s32 field_0x08;
    /* 0x0C */ s32 field_0x0C;
    /* 0x10 */ s32 field_0x10[3];
    /* 0x1C */ u8 field_0x1C[0x230 - 0x1C];
};
CHECK_SIZEOF(UnkGlobal_80584720, 0x230);

extern UnkGlobal_80584720 lbl_80584720;

#endif
