#ifndef GAME_STAGESEQUENCEPLAYSTORY_H
#define GAME_STAGESEQUENCEPLAYSTORY_H

#include "Game/StageSequenceBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace StageSequence {
namespace PlayStory {

/* StageSequence::PlayStory::Phase (class name from RTTI, base StageSequence::StageSequenceBase):
 * 0x8-byte story-mode sequence controller holding a boost::scoped_ptr<Impl> Pimpl.
 *
 * State machine (0..6):
 * - 0: clears UnkManager_801D3140 entry flags via fn_8025D38C(..., 0), populates transition
 *      events/movies between m_prevStageId and m_nextStageId via fn_8025D504, and enters state 1.
 * - 1: plays pre-stage events/movies (filter=0) until none remain or the next entry matches
 *      m_nextStageId, then launches StageRouteDisplay(m_nextStageId) and enters state 2.
 * - 2: polls StageRouteDisplay until completion, then launches StageManager(m_nextStageId, false)
 *      and enters state 3.
 * - 3: polls StageManager; on stage completion (status 3..6), computes the next stage from
 *      the stage table and enters state 4; on exit/abort (status 2, 7, 9), ends the sequence.
 * - 4: plays post-stage events/movies (filter=1); once drained, enters state 0 if another stage
 *      follows (m_nextStageId >= 0), or launches StageStaffroll and enters state 5 at story end.
 * - 5: polls StageStaffroll until status 8, records completed route/ending bits, unlocks Last
 *      Story when >= 10 endings are set, starts the save UI + SaveCycle::CycleTask, and enters
 *      state 6.
 * - 6: polls SaveCycle::CycleTask via IsCycleFinished (marking it done and nulling m_saveTask on
 *      completion), then waits for UnkManager_80117514 via fn_802E5810 before returning false.
 *
 * Preconditions and original quirks:
 * - Constructor requires UnkObject_800BB74C::Instance() non-null and lbl_80584720.field_0x04 in
 *   0..2 (Impl::Impl() assigns m_prevStageId and m_nextStageId only for modes 0, 1, and 2, and
 *   state 0 reads them immediately). In continue mode (field_0x04 == 1), story->field_0x0 must be
 *   in 1..0x17 and both indexed stage records must be in 0..0x3A.
 * - UnkSlot2() dereferences m_impl and m_stage directly without null checks, even though
 *   construction and several transitions leave m_stage empty; callers may invoke UnkSlot2() only
 *   while m_stage holds a live stage, movie, route display, or staffroll.
 * - AdvanceStage requires g_gameState.currentStage.stageIndex in 0..0x3A and any non-(-2) next
 *   stage index in 0..0x3A.
 * - SelectStaffroll requires UnkObject_800BB74C::Instance() non-null and routeId in 0..325 when
 *   field_0x04 != 2. For a normal route (field_0x04 != 2), SelectStaffroll calls
 *   Set(ending) on the save data's 16-bit ending-flags word BEFORE testing whether that
 *   returned word is zero: for any ending in 0..9, this immediately sets the ending bit in save
 *   data (before StartSave later runs and sets it again) and makes the zero check false, so
 *   *outFirstTime is written as 0 rather than 1. When field_0x04 == 2 (Last Story), SelectStaffroll
 *   returns 4 without writing *outFirstTime, so UpdatePostEvents forwards the uninitialized local
 *   int to StageStaffroll(4, firstTime).
 * - StartSave / UpdateSave: requires UnkLayerManager_80046178::Instance() non-null; m_saveTask and
 *   its inner object must remain live until m_saveTask->IsCycleFinished() returns true. If
 *   SaveCycle::CycleTask allocation fails (null), UpdateSave polls fn_802E5810 on
 *   UnkManager_80117514 until completion. ~Impl() always notifies UnkManager_80117514 via
 *   fn_802E5958. */
class Phase : public StageSequenceBase {
  public:
    Phase();
    virtual ~Phase();
    virtual bool UnkSlot1();
    virtual void UnkSlot2();

  private:
    struct Impl;

    /* 0x04 */ boost::scoped_ptr<Impl> m_impl; /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayStory::Phase, 0x8);

} // namespace PlayStory
} // namespace StageSequence

#endif
