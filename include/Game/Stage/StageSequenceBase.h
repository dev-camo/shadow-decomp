#ifndef GAME_STAGE_STAGESEQUENCEBASE_H
#define GAME_STAGE_STAGESEQUENCEBASE_H

#include "layout_check.h"

namespace StageSequence {

/* StageSequence::StageSequenceBase (class name from RTTI, with no bases): 0x4-byte base class
 * for stage sequence phases managed by StageSequence::Manager (PlayOnce::Phase, PlayStory::Phase,
 * PlayEvent::Phase, Play2POnce::Phase, Play2PThree::Phase, MovieTest::Phase, PlayHard::Phase,
 * PlayFlashback::Phase). */
class StageSequenceBase {
  public:
    StageSequenceBase();
    virtual ~StageSequenceBase();
    /* Advances the phase one frame, returning true while active and false when finished (name
     * inferred). Returns false in the base implementation (USA 0x802CE0F8). */
    virtual bool Update();
    /* Requests an early exit from the phase (name inferred). Empty in the base implementation
     * (USA 0x802CE0F4). */
    virtual void RequestExit();
};
CHECK_SIZEOF(StageSequence::StageSequenceBase, 0x4);

} // namespace StageSequence

#endif
