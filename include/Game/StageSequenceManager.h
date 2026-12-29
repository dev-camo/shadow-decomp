#ifndef GAME_STAGESEQUENCEMANAGER_H
#define GAME_STAGESEQUENCEMANAGER_H

#include "Game/GameSystem.h"
#include "Game/StageSequenceBase.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* 0x8-byte cutscene/stage entry queued by StageSequence::PlayFlashback (names inferred). When
 * stageNumber == 0, PlayFlashback plays movie "E%04d.sfd" for eventId via StageMovie; otherwise it
 * launches StageManager(stageNumber, false). */
struct FlashbackEntry {
    /* 0x0 */ s32 eventId;     /* name inferred */
    /* 0x4 */ s32 stageNumber; /* name inferred */
};
CHECK_SIZEOF(FlashbackEntry, 0x8);

/* 0x204-byte fixed-capacity FIFO queue at g_stageSequenceArgs + 0x24 used by
 * StageSequence::PlayFlashback and StageAction::FlashbackAction (type and method names inferred;
 * methods defined in Game/fn_803546C0.cpp). */
struct FlashbackQueue {
    /* Returns pointer to m_entries[0] when m_count != 0, or null when empty. */
    FlashbackEntry *Front();
    /* Removes m_entries[0] by shifting remaining entries down when m_count != 0 and returns a
     * pointer to a function-local static initialized once from the first popped entry (or null
     * when empty). */
    FlashbackEntry *Pop();
    /* Appends entry unchecked (caller must ensure m_count < 64). */
    void Push(FlashbackEntry &entry);
    void Clear();

    /* 0x000 */ FlashbackEntry m_entries[64];
    /* 0x200 */ s32 m_count;
};
CHECK_SIZEOF(FlashbackQueue, 0x204);

/* The arguments of the stage sequences: the menus set them when they choose a sequence with
 * StageSequence::Manager::SetNextMode (struct, variable, enum, and member names inferred). That the
 * object belongs to Game/StageSequenceManager.cpp is inferred: its .bss lies between that of
 * Game/DebugMissionClearCollision.cpp and Game/UnkRasterCache_802E0514.cpp, and in the PS2 release
 * (SLUS-21261) it is at 0x9F87F0, between the variables of Game/BirdBase.cpp (0x9F87E0) and of
 * Game/StageMovie.cpp (0x9F8A18).
 *
 * The members stand in the order of StageSequence::Manager::Mode: PlayOnce reads m_onceStageNumber,
 * PlayStory reads m_storyStart, PlayEvent reads m_eventStageNumber, Play2POnce reads
 * m_battleOnceStageNumber, Play2PThree reads m_battleThreeStageNumbers[0..2], field_0x1C is the
 * slot of MODE_MOVIE_TEST, PlayHard switches on m_hardStart, and PlayFlashback uses
 * m_flashbackQueue (0x24) and route index m_flashbackRouteId. */
struct StageSequenceArgs {
    /* Story-mode start selection read by StageSequence::PlayStory (names inferred). In the PS2
     * release (SLUS-21261, record at 0x9F87F0), this member at +0x04 is a single byte (stored with
     * sb at 0x59F6A4, 0x59F850, and 0x64C7F4; read with lbu at 0x5B79A8, 0x5B7BC4, 0x5B8620, and
     * 0x5B9010), matching an enumeration type. */
    enum StoryStart { STORY_NEW, STORY_CONTINUE, STORY_LAST };

    /* Hard-mode start selection read by StageSequence::PlayHard (names inferred from the title
     * menu's "Hard_new" and "Hard_Resume"). In the PS2 release (SLUS-21261), this member at +0x1D
     * is a single byte (stored with sb at 0x599830 and 0x599838; read with lbu at 0x65F6F8),
     * matching an enumeration type. */
    enum HardStart { HARD_NEW, HARD_RESUME };

    /* Matching workaround: an inferred inline member (name inferred). The battle menu's getter in
     * the argument stays a call (USA (GUPE8P) 0x802C0FC0), as the compiler leaves it when the whole
     * statement is one inline call. Revisit when a release with a copy turns up. */
    void SetBattleOnceStageNumber(s32 value) {
        m_battleOnceStageNumber = value;
    }

    /* 0x000 */ s32 m_onceStageNumber;
    /* 0x004 */ StoryStart m_storyStart;
    /* Read by StageSequence::PlayEvent; nothing in this image writes it. */
    /* 0x008 */ s32 m_eventStageNumber;
    /* 0x00C */ s32 m_battleOnceStageNumber;
    /* 0x010 */ s32 m_battleThreeStageNumbers[3];
    /* Slot of MODE_MOVIE_TEST (one byte at 0x9F880C in the PS2 release); unread. */
    /* 0x01C */ s32 field_0x1C;
    /* 0x020 */ HardStart m_hardStart;
    /* 0x024 */ FlashbackQueue m_flashbackQueue; /* name inferred */
    /* 0x228 */ s32 m_flashbackRouteId;
    /* The PS2 record ends with m_flashbackRouteId at 0x9F8A14 (before StageMovie.cpp at 0x9F8A18);
     * these four GameCube bytes are likely alignment padding to the next object at 0x80584950. */
    /* 0x22C */ u8 field_0x22C[0x230 - 0x22C];
};
CHECK_SIZEOF(StageSequenceArgs, 0x230);

extern StageSequenceArgs g_stageSequenceArgs;

namespace StageSequence {

/* StageSequence::Manager (class name from RTTI, base GameSystem): 0x10-byte GameSystem that
 * UnkObject_801E59B8::ChangeMode creates for MODE_STAGESEQUENCE. Tracks the active sequence mode
 * in m_currentMode (initialized to MODE_NONE) and owns the active StageSequenceBase phase in
 * m_phase. */
class Manager : public GameSystem {
  public:
    /* The sequence modes. The North American Xbox release prints each change as "StageSequenceMode
     * Change -> " with None, Once, Story, Event, 2POnce, 2PThree, MovieTest, Hard or Flashback
     * (0x173550); the enumerators are named after these texts. In the PS2 release (SLUS-21261)
     * the mode is one byte in all three places (constructor 0x5B5E90 and SetNextMode 0x5B5E00
     * store with sb; GetCurrentMode 0x5B5DF0 loads with lb), matching an enumeration type. The
     * name of the type is inferred. */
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
    Manager();
    virtual ~Manager();
    /* Dispatches on s_nextMode and always returns true. For MODE_NONE, clears m_phase only and
     * leaves m_currentMode and s_currentMode unchanged. For the modes MODE_ONCE to MODE_FLASHBACK,
     * clears m_phase, records m_currentMode / s_currentMode / g_gameState.sequence, and replaces
     * m_phase with a newly allocated StageSequence::*::Phase; if that allocation fails, m_phase
     * remains empty even though the mode was recorded and this slot returns true, causing Update to
     * return 1 and end this GameSystem on the frame-loop path. Any other s_nextMode value leaves
     * m_phase and the recorded modes unchanged. */
    virtual bool Initialize();
    /* Returns 0 when m_phase is non-null and m_phase->Update() returns true; otherwise returns
     * 1. */
    virtual int Update();
    /* Resets s_nextMode to MODE_NONE, requests MODE_ADVERTISE via
     * UnkObject_801E59B8::Instance()->SelectStartMode(), and returns true. */
    virtual bool Finalize();
    /* Calls m_phase->RequestExit() when m_phase is non-null. */
    virtual void RequestExit();

    /* Sets s_nextMode (USA 0x802CF1DC; name inferred). */
    static void SetNextMode(Mode mode);
    /* Returns s_currentMode (USA 0x802CF1D4; name inferred). */
    static Mode GetCurrentMode();

    static Mode s_nextMode;    /* name inferred; initialized to MODE_NONE */
    static Mode s_currentMode; /* name inferred; initialized to MODE_NONE */

    /* 0x4 */ Mode m_currentMode;                           /* name inferred */
    /* 0x8 */ boost::shared_ptr<StageSequenceBase> m_phase; /* name inferred */
};
CHECK_SIZEOF(StageSequence::Manager, 0x10);

} // namespace StageSequence

#endif
