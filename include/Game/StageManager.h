#ifndef GAME_STAGEMANAGER_H
#define GAME_STAGEMANAGER_H

#include <dolphin/types.h>
#include "layout_check.h"

namespace StageBase {

/* StageBase::Base (class name from RTTI): 0x8-byte abstract base for stage sessions such as
 * StageManager and StageStaffroll (constructor USA 0x802D2560). */
class Base {
  public:
    explicit Base(int arg0);
    virtual ~Base();
    /* Advances the stage session and returns a status code (1 = running, 2 = exit sequence,
     * 3..6 = round/stage completion or restart outcomes, 8 = staffroll complete). */
    virtual int UnkSlot1();
    /* Per-frame secondary/draw callback (vtable slot +0x10). */
    virtual void UnkSlot2();

    /* 0x04 */ u8 field_0x04[0x08 - 0x04];
};
CHECK_SIZEOF(StageBase::Base, 0x8);

} // namespace StageBase

/* StageManager (class name from RTTI, base StageBase::Base, vtable at USA 0x8052BE04): 0x2C-byte
 * controller managing an active stage session. Created by the StageSequence::*::Phase
 * implementations and polled each frame via UnkSlot1() / UnkSlot2(). */
class StageManager : public StageBase::Base {
  public:
    StageManager(s32 stageId, bool arg1);
    virtual ~StageManager();
    virtual int UnkSlot1();
    virtual void UnkSlot2();

    /* 0x08 */ u8 field_0x08[0x2C - 0x08];
};
CHECK_SIZEOF(StageManager, 0x2C);

/* StageStaffroll (class name from RTTI, base StageBase::Base, vtable at USA 0x8055F5AC): 0x8-byte
 * credits/staffroll session (constructor USA 0x80353B90). */
class StageStaffroll : public StageBase::Base {
  public:
    StageStaffroll(int arg0, bool arg1);
    virtual ~StageStaffroll();
};
CHECK_SIZEOF(StageStaffroll, 0x8);

/* 0x230-byte global at USA .bss 0x80584720 (placeholder name; original type unknown).
 * StageSequence::PlayOnce reads field_0x00, StageSequence::PlayEvent reads field_0x08,
 * StageSequence::Play2POnce reads field_0x0C, StageSequence::Play2PThree reads field_0x10[0..2],
 * and StageSequence::PlayHard switches on field_0x20 (0 = new run, 1 = continue). */
struct UnkGlobal_80584720 {
    /* 0x00 */ s32 field_0x00;
    /* 0x04 */ u8 field_0x04[0x08 - 0x04];
    /* 0x08 */ s32 field_0x08;
    /* 0x0C */ s32 field_0x0C;
    /* 0x10 */ s32 field_0x10[3];
    /* 0x1C */ u8 field_0x1C[0x20 - 0x1C];
    /* 0x20 */ s32 field_0x20;
    /* 0x24 */ u8 field_0x24[0x230 - 0x24];
};
CHECK_SIZEOF(UnkGlobal_80584720, 0x230);

extern UnkGlobal_80584720 lbl_80584720;

#endif
