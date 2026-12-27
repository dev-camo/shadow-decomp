#ifndef GAME_STAGESEQUENCEPLAYFLASHBACK_H
#define GAME_STAGESEQUENCEPLAYFLASHBACK_H

#include "Game/StageSequenceBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace StageSequence {
namespace PlayFlashback {

/* StageSequence::PlayFlashback::Phase (class name from RTTI, base StageSequence::StageSequenceBase):
 * 0x8-byte phase that replays the story-route cutscene/stage sequence queued in
 * g_stageSequenceArgs.m_flashbackQueue via an opaque 0x90-byte Impl. */
class Phase : public StageSequenceBase {
  public:
    struct Impl;

    /* Allocates the 0x90-byte Impl (storing null on allocation failure). Impl::Impl sets
     * g_gameState.sequence.isFlashback and builds g_stageSequenceArgs.m_flashbackQueue from route
     * g_stageSequenceArgs.m_flashbackRouteId. Callers must ensure
     * g_stageSequenceArgs.m_flashbackRouteId is a valid route ID in 0..325 (otherwise fn_801E515C
     * leaves routeStages uninitialized), every stage index traversed by the route stays in
     * 0..0x3A (the stage table is indexed unchecked), and the resulting sequence fits in
     * FlashbackQueue's 64-entry capacity (pushed unchecked).
     * Update() and RequestExit() dereference m_impl without null checks, so m_impl allocation must
     * succeed before polling this phase. */
    Phase();
    virtual ~Phase();
    /* Polls the active stage/movie session, handles Start-button skip when fade is clear
     * (fn_80044E10() returns STATE_CLEAR; requires a live sound manager from
     * AudioManager::Instance() for the skip sound 0xE004), and advances
     * through g_stageSequenceArgs.m_flashbackQueue by launching StageMovie ("E%04d.sfd") or
     * StageManager entries until the queue is exhausted or cancelled. Returns true once a queue
     * entry is found even if allocating the corresponding StageMovie or StageManager fails
     * (leaving the active session null), and false once finished (requires m_impl to be
     * non-null). */
    virtual bool Update();
    /* Calls StageBase::Base::RequestExit() on m_impl's active stage session without a null check.
     * In addition to m_impl being non-null, requires an active session to have been launched with a
     * successful allocation before calling RequestExit(). */
    virtual void RequestExit();

    /* 0x4 */ boost::scoped_ptr<Impl> m_impl; /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayFlashback::Phase, 0x8);

} // namespace PlayFlashback
} // namespace StageSequence

#endif
