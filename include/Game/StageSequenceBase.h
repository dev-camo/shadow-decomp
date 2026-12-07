#ifndef GAME_STAGESEQUENCEBASE_H
#define GAME_STAGESEQUENCEBASE_H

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
    /* Returns false in the base implementation (USA 0x802CE0F8). */
    virtual bool UnkSlot1();
    /* Empty in the base implementation (USA 0x802CE0F4). */
    virtual void UnkSlot2();
};
CHECK_SIZEOF(StageSequence::StageSequenceBase, 0x4);

} // namespace StageSequence

#endif
