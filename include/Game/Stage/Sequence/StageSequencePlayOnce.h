#ifndef GAME_STAGE_SEQUENCE_STAGESEQUENCEPLAYONCE_H
#define GAME_STAGE_SEQUENCE_STAGESEQUENCEPLAYONCE_H

#include "Game/Stage/StageSequenceBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace StageSequence {
namespace PlayOnce {

/* StageSequence::PlayOnce::Phase (class name from RTTI, base StageSequence::StageSequenceBase):
 * 0x8-byte phase that runs a single stage (g_stageSequenceArgs.m_onceStageNumber) via an opaque
 * 0x8-byte Impl holding a boost::shared_ptr<StageBase::Base> (populated with a StageManager). */
class Phase : public StageSequenceBase {
  public:
    struct Impl;

    /* Allocates the 0x8-byte Impl (storing null on allocation failure). Update() and RequestExit()
     * dereference m_impl and its owned StageManager without null checks, so both allocations must
     * succeed before polling this phase. */
    Phase();
    virtual ~Phase();
    /* Updates m_impl's StageManager and returns true only while StageManager::Update() returns
     * EndMode::Running (requires m_impl and its StageManager to be non-null). */
    virtual bool Update();
    /* Calls StageManager::RequestExit() on m_impl's StageManager (requires m_impl and its
     * StageManager to be non-null). */
    virtual void RequestExit();

    /* 0x4 */ boost::scoped_ptr<Impl> m_impl; /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayOnce::Phase, 0x8);

} // namespace PlayOnce
} // namespace StageSequence

#endif
