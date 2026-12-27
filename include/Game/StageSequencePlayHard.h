#ifndef GAME_STAGESEQUENCEPLAYHARD_H
#define GAME_STAGESEQUENCEPLAYHARD_H

#include "Game/SaveCycle.h"
#include "Game/StageSequenceBase.h"
#include "Game/Task.h"
#include "layout_check.h"

namespace StageSequence {
namespace PlayHard {

/* StageSequence::PlayHard::Phase (class name from RTTI, base StageSequence::StageSequenceBase):
 * 0x8-byte phase that drives Expert Mode (23 consecutive stages followed by StageStaffroll and
 * post-completion save) via an opaque 0x18-byte Impl. */
class Phase : public StageSequenceBase {
  public:
    struct Impl;

    /* Allocates the 0x18-byte Impl (storing null on allocation failure). Impl::Impl switches on
     * g_stageSequenceArgs.m_hardStart: HARD_NEW sets the position in the list of the 23 stages
     * (field_0x6C of the save data's progress) to 0 and the lives to 3; HARD_RESUME sets both to 0
     * when the saved position is < 0 or >= 23 (compared as u32); any other value leaves the
     * position untouched and requires it to be in 0..22, as it indexes the list unchecked. Then
     * creates the initial StageManager. Update() and RequestExit() dereference m_impl (and its
     * owned stage session in states 0/1 and RequestExit) without null checks, so those allocations
     * must succeed before polling this phase. */
    Phase();
    virtual ~Phase();
    /* Drives the 4-state Expert Mode sequence:
     * - state 0 (playing): polls m_stage->Update() (EndMode::Exit finishes immediately -> state 3;
     *   EndMode::Dark, Normal, Hero and Clear advance to the next StageManager while the position
     *   in the list is < 23 as u32, or switch to StageStaffroll(4, true), reset the position to 0,
     *   and enter state 1; EndMode::Running and any other end mode keep it running).
     * - state 1 (staffroll): when m_stage->Update() returns EndMode::Staffroll, allocates
     *   TMessageDisp ("Save", true) (kept alive in Impl until ~Impl()), registers a weak_ptr to it
     *   with SaveMessageManager::SetMessageDisp, spawns SaveCycle::CycleTask under
     *   RenderLevelManager::Instance()->GetLevel(RenderLevel_Gindows) (unchecked), and enters state
     *   2.
     * - state 2 (save): when m_saveTask is non-null (a borrowed task pointer), both m_saveTask and
     *   its cycle (m_cycle) must remain live until m_saveTask->IsCycleFinished() returns true, at
     *   which point the phase finishes the task, clears m_saveTask, calls
     *   SaveMessageManager::ClearMessageDisp, and enters state 3; if m_saveTask allocation failed
     *   (null), enters state 3 once SaveMessageManager::IsHidden reports completion.
     * - state 3 (finished): returns false (states 0..2 return true).
     * Requires m_impl to be non-null, m_stage to be non-null in states 0 and 1,
     * RenderLevelManager::Instance() to be live on staffroll completion, SaveMessageManager's inner
     * object to be non-null during states 1 and 2, and any non-null m_saveTask plus its inner
     * object to stay live until state 2 completes and marks it finished. */
    virtual bool Update();
    /* Calls StageBase::Base::RequestExit() on m_impl's active stage session (requires m_impl and
     * its stage session to be non-null). */
    virtual void RequestExit();

    /* 0x4 */ boost::scoped_ptr<Impl> m_impl; /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayHard::Phase, 0x8);

} // namespace PlayHard
} // namespace StageSequence

#endif
