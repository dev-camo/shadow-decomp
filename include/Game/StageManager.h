#ifndef GAME_STAGEMANAGER_H
#define GAME_STAGEMANAGER_H

#include <dolphin/types.h>
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class TFogSet;
class TMessageDisp;

namespace StageBase {

/* StageBase::Base (class name from RTTI): 0x8-byte base class for stage sessions such as
 * StageManager, StageMovie, and StageStaffroll (constructor USA 0x802D2560). */
class Base {
  public:
    explicit Base(int kind);
    virtual ~Base();
    /* Advances the stage session and returns a status code (base returns 0; derived sessions return
     * 1 = running, 2 = exit sequence, 3..6 = round/stage completion or restart outcomes, 8 =
     * staffroll complete). */
    virtual int UnkSlot1();
    /* Requests an early exit from the session (vtable slot +0x10). The base does nothing. */
    virtual void UnkSlot2();

    /* 0x04 */ int m_kind; /* name inferred; 1 = StageManager, 2 = StageMovie, 3 = StageStaffroll */
};
CHECK_SIZEOF(StageBase::Base, 0x8);

} // namespace StageBase

/* StageManager (class name from RTTI, base StageBase::Base, vtable at USA 0x8052BE04): 0x2C-byte
 * controller managing an active stage session. Created by the StageSequence::*::Phase
 * implementations, which call UnkSlot1 each frame and UnkSlot2 to request an early exit.
 * fn_80177D14 returns the current instance. */
class StageManager : public StageBase::Base {
  public:
    StageManager(s32 stageId, bool arg1);
    virtual ~StageManager();
    virtual int UnkSlot1();
    /* Sets the action result to 2, clears the pause state and requests an early exit
     * (USA 0x80178784). The running step requests action 16 once the action allows it. */
    virtual void UnkSlot2();

    /* The steps and helpers of UnkSlot1 (placeholder names; members because the original passes
     * the manager in r3 to each, including those whose bodies do not use it). */
    void fn_801773AC();
    void fn_801773E4();
    void fn_80177494();
    bool fn_801774B4(bool background);
    bool fn_80177D88();
    bool fn_80177E04();
    bool fn_80177FC8();
    bool fn_80178020();

    /* The step UnkSlot1 is at: 0 and 1 start the stage, 2 runs it, 3 ends it (inferred). */
    /* 0x08 */ s32 field_0x08;
    /* 0x0C */ u8 m_exitRequested; /* Name inferred from UnkSlot2 and fn_80177D88. */
    /* 0x0D */ u8 field_0x0D[0x14 - 0x0D];
    /* StageAction's wait step sets it once the players are frozen (meaning inferred). */
    /* 0x14 */ u8 field_0x14;
    /* 0x15 */ u8 field_0x15[0x18 - 0x15];
    /* The stage's fog task, created by fn_80178020. */
    /* 0x18 */ boost::shared_ptr<TFogSet> field_0x18;
    /* The stage's message data (fn_8017792C loads it). */
    /* 0x20 */ boost::shared_ptr<TMessageDisp> field_0x20;
    /* fn_801775B0 loads the stage's path data only while it is set (meaning inferred). */
    /* 0x28 */ u8 field_0x28;
    /* 0x29 */ u8 field_0x29;
    /* 0x2A */ u8 field_0x2A[0x2C - 0x2A];
};
CHECK_OFFSETOF(StageManager, m_exitRequested, 0x0C);
CHECK_OFFSETOF(StageManager, field_0x18, 0x18);
CHECK_OFFSETOF(StageManager, field_0x20, 0x20);
CHECK_OFFSETOF(StageManager, field_0x28, 0x28);
CHECK_SIZEOF(StageManager, 0x2C);

/* StageStaffroll (class name from RTTI, base StageBase::Base, vtable at USA 0x8055F5AC): 0x8-byte
 * credits/staffroll session (constructor USA 0x80353B90). */
class StageStaffroll : public StageBase::Base {
  public:
    StageStaffroll(int arg0, int arg1);
    virtual ~StageStaffroll();
    /* Polls fn_80342388(); once non-zero, starts fade-out via fn_80173878(1.0f, 0, 1) and returns
     * 8 when fn_80044E10() returns STATE_COVERED, otherwise returns 1. */
    virtual int UnkSlot1();
};
CHECK_SIZEOF(StageStaffroll, 0x8);

extern "C" {
/* Returns non-zero (1) when the staffroll singleton (StaffRollTask::s_instance) is null (USA
 * 0x80342388). */
int fn_80342388(void);
/* Allocates and constructs the staffroll singleton (StaffRollTask::s_instance) if null, forwarding
 * (arg0, arg1) to its constructor (USA 0x80342398). */
void fn_80342398(int arg0, int arg1);
/* Sets the word at 0x74 of the staffroll singleton (StaffRollTask::s_instance) to 1 when it exists
 * (USA 0x80342370; behaviour from its body). */
void fn_80342370(void);
}

/* 0x8-byte cutscene/stage entry queued by StageSequence::PlayFlashback (names inferred).
 * When stageId == 0, PlayFlashback plays movie "E%04d.sfd" for eventId via StageMovie; otherwise
 * it launches StageManager(stageId, false). */
struct FlashbackEntry {
    /* 0x0 */ s32 eventId; /* name inferred */
    /* 0x4 */ s32 stageId; /* name inferred */
};
CHECK_SIZEOF(FlashbackEntry, 0x8);

/* 0x204-byte fixed-capacity FIFO queue at lbl_80584720 + 0x24 used by StageSequence::PlayFlashback
 * and StageAction::FlashbackAction (type and method names inferred; methods defined in
 * Game/fn_803546C0.cpp). */
struct FlashbackQueue {
    /* Returns pointer to m_entries[0] when m_count != 0, or null when empty. */
    FlashbackEntry *Front();
    /* Removes m_entries[0] by shifting remaining entries down when m_count != 0 and returns a
     * pointer to a function-local static initialized once from the first popped entry (or null
     * when empty). */
    FlashbackEntry *Pop();
    /* Appends entry unchecked (caller must ensure m_count < 64). */
    void Push(FlashbackEntry &entry);
    void Clear();

    /* 0x000 */ FlashbackEntry m_entries[64];
    /* 0x200 */ s32 m_count;
};
CHECK_SIZEOF(FlashbackQueue, 0x204);

/* 0x230-byte global at USA .bss 0x80584720 (placeholder name; original type unknown).
 * StageSequence::PlayOnce reads field_0x00, StageSequence::PlayEvent reads field_0x08,
 * StageSequence::Play2POnce reads field_0x0C, StageSequence::Play2PThree reads field_0x10[0..2],
 * StageSequence::PlayHard switches on field_0x20 (0 = new run, 1 = continue), and
 * StageSequence::PlayFlashback uses m_flashbackQueue (0x24) and route index field_0x228. */
struct UnkGlobal_80584720 {
    /* Matching workaround: an inferred inline member (name inferred). The battle menu's getter in
     * the argument stays a call (USA (GUPE8P) 0x802C0FC0), as the compiler leaves it when the whole
     * statement is one inline call. Revisit when a release with a copy turns up. */
    void SetField0x0C(s32 value) {
        field_0x0C = value;
    }

    /* 0x000 */ s32 field_0x00;
    /* Story-mode selection read by StageSequence::PlayStory (0 = new, 1 = continue, 2 = last
     * story; meaning inferred). */
    /* 0x004 */ s32 field_0x04;
    /* 0x008 */ s32 field_0x08;
    /* 0x00C */ s32 field_0x0C;
    /* 0x010 */ s32 field_0x10[3];
    /* 0x01C */ u8 field_0x1C[0x20 - 0x1C];
    /* 0x020 */ s32 field_0x20;
    /* 0x024 */ FlashbackQueue m_flashbackQueue; /* name inferred */
    /* 0x228 */ s32 field_0x228;
    /* 0x22C */ u8 field_0x22C[0x230 - 0x22C];
};
CHECK_SIZEOF(UnkGlobal_80584720, 0x230);

extern UnkGlobal_80584720 lbl_80584720;

#endif
