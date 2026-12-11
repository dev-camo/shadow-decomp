#ifndef GAME_STAGESEQUENCEPLAYHARD_H
#define GAME_STAGESEQUENCEPLAYHARD_H

#include "Game/StageSequenceBase.h"
#include "Game/Task.h"
#include "Game/UnkObject_802E472C.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

/* 0x30-byte Task subclass allocated by StageSequence::PlayHard after staffroll completion
 * (placeholder name; constructor USA 0x802E3DBC, vtable USA 0x80559374). */
class UnkSaveTask_802E3DBC : public Task {
  public:
    UnkSaveTask_802E3DBC(Task *parent, int arg1);

    /* Destroyed by the destructor (USA 0x802E3CE4) through scoped_ptr's destructor (USA 0x802E3D4C)
     * and checked_delete (USA 0x802E3D98). */
    /* 0x28 */ boost::scoped_ptr<UnkObject_802E472C> field_0x28;
    /* 0x2C */ u8 field_0x2C[0x30 - 0x2C];
};
CHECK_SIZEOF(UnkSaveTask_802E3DBC, 0x30);

extern "C" {
/* Polls task->field_0x28 via fn_802E3E34 and returns whether the save task has completed
 * (USA 0x802B8DF0; requires task and task->field_0x28 to be non-null). */
bool fn_802B8DF0(UnkSaveTask_802E3DBC *task);
}

namespace StageSequence {
namespace PlayHard {

/* StageSequence::PlayHard::Phase (class name from RTTI, base StageSequence::StageSequenceBase):
 * 0x8-byte phase that drives Expert Mode (23 consecutive stages followed by StageStaffroll and
 * post-completion save) via an opaque 0x18-byte Impl. */
class Phase : public StageSequenceBase {
  public:
    struct Impl;

    /* Allocates the 0x18-byte Impl (storing null on allocation failure). Impl::Impl switches on
     * lbl_80584720.field_0x20: 0 resets hard-mode stage index to 0 and lives to 3; 1 compares the
     * stage index as u32 against 23 (resetting index and lives to 0 when the saved index is < 0
     * or >= 23); any other mode leaves the stage index untouched and requires it to be in 0..22
     * before indexing the 23-stage table unchecked. Then creates the initial StageManager.
     * UnkSlot1() and UnkSlot2() dereference m_impl (and its owned stage session in states 0/1 and
     * UnkSlot2) without null checks, so those allocations must succeed before polling this phase. */
    Phase();
    virtual ~Phase();
    /* Drives the 4-state Expert Mode sequence:
     * - state 0 (playing): polls m_stage->UnkSlot1() (2 finishes immediately -> state 3; 3..6
     *   advances to the next StageManager while save stage index < 23 as u32, or switches to
     *   StageStaffroll(4, true), resets the stage index to 0, and enters state 1; 1 and any other
     *   code keep running).
     * - state 1 (staffroll): when m_stage->UnkSlot1() returns 8, allocates UnkMessageData_80049E1C
     *   ("Save", true) (kept alive in Impl until ~Impl()), registers a weak_ptr to it with
     *   UnkManager_80117514 via fn_802E597C, spawns UnkSaveTask_802E3DBC under
     *   fn_80046178()->m_levels[16] (unchecked), and enters state 2.
     * - state 2 (save): when m_saveTask is non-null (a borrowed task pointer), both m_saveTask
     *   and its inner object (field_0x28) must remain live until fn_802B8DF0(m_saveTask) returns
     *   true, at which point the phase marks the task finished (m_flags |= 1), clears m_saveTask,
     *   notifies UnkManager_80117514 via fn_802E5958, and enters state 3; if m_saveTask
     *   allocation failed (null), enters state 3 once fn_802E5810 reports completion.
     * - state 3 (finished): returns false (states 0..2 return true).
     * Requires m_impl to be non-null, m_stage to be non-null in states 0 and 1, the task layer
     * table from fn_80046178() to be live on staffroll completion, UnkManager_80117514's inner
     * object to be non-null during states 1 and 2, and any non-null m_saveTask plus its inner
     * object to stay live until state 2 completes and marks it finished. */
    virtual bool UnkSlot1();
    /* Calls StageBase::Base::UnkSlot2() on m_impl's active stage session (requires m_impl and its
     * stage session to be non-null). */
    virtual void UnkSlot2();

    /* 0x4 */ boost::scoped_ptr<Impl> m_impl; /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayHard::Phase, 0x8);

} // namespace PlayHard
} // namespace StageSequence

#endif
