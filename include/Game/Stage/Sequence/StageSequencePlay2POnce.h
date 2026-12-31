#ifndef GAME_STAGE_SEQUENCE_STAGESEQUENCEPLAY2PONCE_H
#define GAME_STAGE_SEQUENCE_STAGESEQUENCEPLAY2PONCE_H

#include "Game/Stage/StageSequenceBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace StageSequence {
namespace Play2POnce {

/* StageSequence::Play2POnce::Phase (class name from RTTI, base StageSequence::StageSequenceBase):
 * 0x8-byte phase that runs single-match 2P stages via an opaque 0x8-byte Impl holding a
 * boost::shared_ptr<StageBase::Base> holding a StageManager. */
class Phase : public StageSequenceBase {
  public:
    struct Impl;

    /* Allocates the 0x8-byte Impl (storing null on allocation failure). Update() and RequestExit()
     * dereference m_impl and its owned StageManager without null checks, so both allocations must
     * succeed before polling this phase. */
    Phase();
    virtual ~Phase();
    /* Updates m_impl's StageManager and returns true while that returns EndMode::Running. For
     * EndMode::Dark, Normal, Hero and Clear it creates the StageManager for
     * g_stageSequenceArgs.m_battleOnceStageNumber anew, resets the rounds of g_gameState.sequence
     * and roundWinner and returns true; for EndMode::Exit and any other end mode it returns false.
     * Requires m_impl and its StageManager to be non-null. */
    virtual bool Update();
    /* Calls StageManager::RequestExit() on m_impl's StageManager (requires m_impl and its
     * StageManager to be non-null). */
    virtual void RequestExit();

    /* 0x4 */ boost::scoped_ptr<Impl> m_impl; /* name inferred */
};
CHECK_SIZEOF(StageSequence::Play2POnce::Phase, 0x8);

} // namespace Play2POnce
} // namespace StageSequence

#endif
