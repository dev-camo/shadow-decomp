#ifndef GAME_STAGE_SEQUENCE_STAGESEQUENCEPLAY2PTHREE_H
#define GAME_STAGE_SEQUENCE_STAGESEQUENCEPLAY2PTHREE_H

#include "Game/Stage/StageSequenceBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace StageSequence {
namespace Play2PThree {

/* StageSequence::Play2PThree::Phase (class name from RTTI, base StageSequence::StageSequenceBase):
 * 0x8-byte phase that runs 3-round 2P sets via an opaque 0x1C-byte Impl holding a
 * boost::shared_ptr<StageBase::Base> holding a StageManager, round counter, and shuffled 3-stage order. */
class Phase : public StageSequenceBase {
  public:
    struct Impl;

    /* Allocates the 0x1C-byte Impl (storing null on allocation failure) and runs StartSet() for the
     * initial 3-stage shuffle. Update() and RequestExit() dereference m_impl and its owned
     * StageManager without null checks, so both allocations must succeed before polling this phase.
     * Note that StartSet() multiplies RandomFloat() by the eligible stage count and truncates to a
     * target index; if RandomFloat() rounds to 1.0f, the scan can reach chosen == 3 and write past
     * available[3] (and read past g_stageSequenceArgs.m_battleThreeStageNumbers[3] when i == 0). */
    Phase();
    virtual ~Phase();
    /* Updates m_impl's StageManager and returns true while that returns EndMode::Running. For
     * EndMode::Dark, Normal and Hero it advances to the next stage in the 3-stage set (or starts a
     * newly shuffled set once all 3 rounds have run), for EndMode::Clear it starts a newly shuffled
     * set, both with the result true; for EndMode::Exit and any other end mode it returns false.
     * Requires m_impl and its StageManager to be non-null; when starting a subsequent set,
     * g_gameState.sequence.playedRoundCount must be in 1..3 so m_stageOrder[playedRoundCount - 1]
     * stays in bounds, and StartSet() carries the same RandomFloat() == 1.0f upper-edge hazard
     * noted on Phase(). */
    virtual bool Update();
    /* Calls StageManager::RequestExit() on m_impl's StageManager (requires m_impl and its
     * StageManager to be non-null). */
    virtual void RequestExit();

    /* 0x4 */ boost::scoped_ptr<Impl> m_impl; /* name inferred */
};
CHECK_SIZEOF(StageSequence::Play2PThree::Phase, 0x8);

} // namespace Play2PThree
} // namespace StageSequence

#endif
