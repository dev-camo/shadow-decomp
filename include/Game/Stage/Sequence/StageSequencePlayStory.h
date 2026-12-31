#ifndef GAME_STAGE_SEQUENCE_STAGESEQUENCEPLAYSTORY_H
#define GAME_STAGE_SEQUENCE_STAGESEQUENCEPLAYSTORY_H

#include "Game/Stage/StageSequenceBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace StageSequence {
namespace PlayStory {

/* StageSequence::PlayStory::Phase (class name from RTTI, base StageSequence::StageSequenceBase):
 * 0x8-byte story-mode sequence controller holding a boost::scoped_ptr<Impl> Pimpl.
 *
 * State machine (Impl::State):
 * - STATE_QUEUE_EVENTS (0): sets EventMovieManager entry kinds via
 *   SetAllKinds(EVENT_MOVIE_PRE_STAGE), populates transition events/movies between
 *   m_prevStageNumber and m_nextStageNumber via QueueStageMovies, and enters STATE_PRE_EVENTS.
 * - STATE_PRE_EVENTS (1): plays pre-stage events/movies (EVENT_MOVIE_PRE_STAGE) until none remain
 *   or the next entry matches m_nextStageNumber, then launches StageRouteDisplay(m_nextStageNumber)
 *   and enters STATE_ROUTE_DISPLAY.
 * - STATE_ROUTE_DISPLAY (2): polls StageRouteDisplay until completion, then launches
 *   StageManager(m_nextStageNumber, false) and enters STATE_PLAYING.
 * - STATE_PLAYING (3): polls StageManager; on stage completion (EndMode::Dark, Normal, Hero and
 *   Clear), takes the next stage from the table of the stages and enters STATE_POST_EVENTS; any
 *   other end mode except EndMode::Running ends the sequence.
 * - STATE_POST_EVENTS (4): plays post-stage events/movies (EVENT_MOVIE_POST_STAGE); once drained,
 *   enters STATE_QUEUE_EVENTS if another stage follows (m_nextStageNumber >= 0), or launches
 *   StageStaffroll and enters STATE_STAFFROLL at story end.
 * - STATE_STAFFROLL (5): polls StageStaffroll until EndMode::Staffroll, records completed
 *   route/ending bits, unlocks Last Story when >= 10 endings are set, starts the save UI +
 *   SaveCycle::CycleTask, and enters STATE_SAVE.
 * - STATE_SAVE (6): polls SaveCycle::CycleTask via IsCycleFinished (marking it done and nulling
 *   m_saveTask on completion), then waits for SaveMessageManager::IsHidden before returning false.
 *
 * Preconditions and original quirks:
 * - Constructor requires SaveData::Instance() non-null and g_stageSequenceArgs.m_storyStart to be
 *   STORY_NEW, STORY_CONTINUE, or STORY_LAST (Impl::Impl() assigns m_prevStageNumber and
 *   m_nextStageNumber only for those three values, and STATE_QUEUE_EVENTS reads them immediately).
 *   For STORY_CONTINUE, StoryProgress::clearedStageCount must be in 1..0x17, and the entries of
 *   route at it and before it must be stages (GetRecord does not check them).
 * - RequestExit() dereferences m_impl and m_stage directly without null checks, even though
 *   construction and several transitions leave m_stage empty; callers may invoke RequestExit() only
 *   while m_stage holds a live stage, movie, route display, or staffroll.
 * - AdvanceStage requires g_gameState.currentStage.stage to be a stage, not Stage::None (GetRecord
 *   does not check it).
 * - SelectStaffroll requires SaveData::Instance() non-null and routeId in 0..325 when
 *   m_storyStart != STORY_LAST. For a normal route (m_storyStart != STORY_LAST), SelectStaffroll
 *   calls Set(ending) on GAME_DATA::reachedEndings BEFORE testing whether that returned word is
 *   zero: for any ending in 0..9, this immediately sets the ending bit in save data (before
 *   StartSave later runs and sets it again) and makes the zero check false, so *outFirstTime is
 *   written as 0 rather than 1. When m_storyStart == STORY_LAST, matching builds return 4 without
 *   writing *outFirstTime, so UpdatePostEvents forwards the uninitialized local int to
 *   StageStaffroll(4, firstTime); portable builds write 0 to *outFirstTime first.
 * - StartSave / UpdateSave: requires RenderLevelManager::Instance() non-null; m_saveTask and its
 *   inner object must remain live until m_saveTask->IsCycleFinished() returns true. If
 *   SaveCycle::CycleTask allocation fails (null), UpdateSave polls SaveMessageManager::IsHidden
 *   until completion. ~Impl() always calls SaveMessageManager::ClearMessageDisp. */
class Phase : public StageSequenceBase {
  public:
    Phase();
    virtual ~Phase();
    virtual bool Update();
    virtual void RequestExit();

  private:
    struct Impl;

    /* 0x04 */ boost::scoped_ptr<Impl> m_impl; /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayStory::Phase, 0x8);

} // namespace PlayStory
} // namespace StageSequence

#endif
