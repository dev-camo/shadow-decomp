#ifndef GAME_STAGE_SEQUENCE_STAGESEQUENCEPLAYHARD_H
#define GAME_STAGE_SEQUENCE_STAGESEQUENCEPLAYHARD_H

#include "Game/SaveCycle/SaveCycle.h"
#include "Game/Stage/StageSequenceBase.h"
#include "Game/System/Task.h"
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
     * (StoryProgress::hardModeClearedStageCount) to 0 and the lives to 3; HARD_RESUME sets both to
     * 0 when the saved position is < 0 or >= 23 (compared as u32); any other value leaves the
     * position untouched and requires it to be in 0..22, as it indexes the list unchecked. Then
     * creates the initial StageManager. Update() and RequestExit() dereference m_impl (and its
     * owned stage session in STATE_PLAYING, STATE_STAFFROLL, and RequestExit) without null checks,
     * so those allocations must succeed before polling this phase. */
    Phase();
    virtual ~Phase();
    /* Drives the 4-state Expert Mode sequence (Impl::State):
     * - STATE_PLAYING (0): polls m_stage->Update() (EndMode::Exit finishes immediately ->
     *   STATE_DONE; EndMode::Dark, Normal, Hero and Clear advance to the next StageManager while
     *   the position in the list is < 23 as u32, or switch to StageStaffroll(4, true), reset the
     *   position to 0, and enter STATE_STAFFROLL; EndMode::Running and any other end mode keep it
     *   running).
     * - STATE_STAFFROLL (1): when m_stage->Update() returns EndMode::Staffroll, allocates
     *   TMessageDisp ("Save", true) (kept alive in Impl until ~Impl()), registers a weak_ptr to it
     *   with SaveMessageManager::SetMessageDisp, spawns SaveCycle::CycleTask under
     *   RenderLevelManager::Instance()->GetLevel(RenderLevel_Gindows) (unchecked), and enters
     *   STATE_SAVE.
     * - STATE_SAVE (2): when m_saveTask is non-null (a borrowed task pointer), both m_saveTask and
     *   its cycle (m_cycle) must remain live until m_saveTask->IsCycleFinished() returns true, at
     *   which point the phase finishes the task, clears m_saveTask, calls
     *   SaveMessageManager::ClearMessageDisp, and enters STATE_DONE; if m_saveTask allocation
     *   failed (null), enters STATE_DONE once SaveMessageManager::IsHidden reports completion.
     * - STATE_DONE (3): returns false (STATE_PLAYING through STATE_SAVE return true).
     * Requires m_impl to be non-null, m_stage to be non-null in STATE_PLAYING and STATE_STAFFROLL,
     * RenderLevelManager::Instance() to be live on staffroll completion, SaveMessageManager's inner
     * object to be non-null during STATE_STAFFROLL and STATE_SAVE, and any non-null m_saveTask plus
     * its inner object to stay live until STATE_SAVE completes and marks it finished. */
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
