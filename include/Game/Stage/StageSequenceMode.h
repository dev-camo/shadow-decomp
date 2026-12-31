#ifndef GAME_STAGE_STAGESEQUENCEMODE_H
#define GAME_STAGE_STAGESEQUENCEMODE_H

namespace StageSequence {

/* The sequence modes. The North American Xbox release prints each change as "StageSequenceMode
 * Change -> " with None, Once, Story, Event, 2POnce, 2PThree, MovieTest, Hard or Flashback
 * (0x173550); the enumerators are named after these texts. In the PS2 release (SLUS-21261)
 * the mode is one byte in StageSequence::Manager (constructor 0x5B5E90 and SetNextMode 0x5B5E00
 * store with sb; GetCurrentMode 0x5B5DF0 loads with lb) and in SequenceState (0x4C0B30,
 * 0x5B4ED0), matching an enumeration type. The name of the type is inferred. */
enum Mode {
    MODE_NONE = -1,
    MODE_ONCE,
    MODE_STORY,
    MODE_EVENT,
    MODE_2P_ONCE,
    MODE_2P_THREE,
    MODE_MOVIE_TEST,
    MODE_HARD,
    MODE_FLASHBACK
};

} // namespace StageSequence

#endif
