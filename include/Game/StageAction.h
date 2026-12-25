#ifndef GAME_STAGEACTION_H
#define GAME_STAGEACTION_H

#include <dolphin/types.h>
#include "Game/StageManager.h"
#include "Game/MissionType.h"
#include "layout_check.h"

struct FlashbackEntry;
namespace SaveCycle {
class CycleTask;
}

namespace StageAction {

/* The numbers of the stage actions, as UnkManager_80074470 uses them. The North American Xbox
 * release prints each requested one as "Change Entry -> %s" with the enumerator, for example
 * "StageAction :: Play" (0x16DB80, table at 0x5012A0). The name of the type is inferred. */
enum ActionId {
    None,
    Reset,
    Init,
    Play,
    Event,
    Pause,
    Goal,
    Restart,
    Continue,
    Dead,
    Save,
    TryAgain,
    Show,
    Flashback,
    Result2P,
    Timeup,
    End
};

/* StageAction::IAction (class name from RTTI): the only base of the StageAction classes. Its vtable
 * (USA (GUPE8P) 0x80543CDC) has two slots and no destructor. The first, 0x8017458C, does nothing;
 * every action class replaces it. The second, 0x8013D37C, returns false; ContinueAction and
 * RestartAction each replace it with a function that returns whether their word at 0x4 is 2. The
 * meaning of both is unknown. The destructor is implicit and therefore not virtual: the concrete
 * destructors (for example InitAction's, 0x80205D10) store only their own vtable, as this compiler
 * emits for a base without a declared destructor, while a declared protected ~IAction() {} adds a
 * store of IAction's vtable (measured). The boost deleters in Game/StageAction.cpp destroy actions
 * through their concrete classes. */
class IAction {
  public:
    virtual void fn_8017458C() {}
    virtual bool fn_8013D37C() {
        return false;
    }
};

/* The action classes (class names from RTTI) that the manager's fn_80174590 creates. Their
 * constructors, destructors and overrides are defined elsewhere; the destructors are not virtual
 * (the boost deleters call them directly). Every action's vtable replaces IAction's first function
 * with its own (USA addresses in the comments); ContinueAction and RestartAction also
 * replace the second. Sizes are the ones fn_80174590 allocates; the members are not recovered
 * here. As safeguards for these partial views, copying and assignment are private and undefined;
 * the original copy behaviour is not established. */
class InitAction : public IAction {
  public:
    InitAction();
    ~InitAction();

    virtual void fn_8017458C(); /* 0x80205C70 */

  private:
    InitAction(const InitAction &);
    InitAction &operator=(const InitAction &);
};
CHECK_SIZEOF(InitAction, 0x4);

class PlayAction : public IAction {
  public:
    /* Reads the stage record at g_gameState.currentStage.stageIndex unchecked (must be in
     * 0..0x3A) to check bit 1 of the stage record's flags. On Japan and PAL builds, when bit 1 is
     * set, also calls fn_8016F0B4 on UnkManager_80079808::Instance()->field_0x70C for indices 0 and
     * 1. */
    PlayAction();
    /* On Japan and PAL builds (#if !defined(VERSION_GUPE8P)), repeats the unchecked
     * record lookup with g_gameState.currentStage.stageIndex to call fn_8016F094 for
     * indices 0 and 1 when bit 1 is set; currentStage.stageIndex must remain in 0..0x3A and still
     * identify the stage record whose flags governed setup. */
    ~PlayAction();

    virtual void fn_8017458C(); /* 0x80205DDC */

  private:
    PlayAction(const PlayAction &);
    PlayAction &operator=(const PlayAction &);
};
CHECK_SIZEOF(PlayAction, 0x4);

class EventAction : public IAction {
  public:
    /* Freezes players/pause/sound/message managers (requires live sound manager from
     * AudioManager::Instance()), caches sound mode (UnkObject_801723E0::Instance()->field_0x0 == 0)
     * in file-local state (requires non-overlapping EventAction lifetimes), calls fn_8016F0B4 for
     * indices 0 and 1 on UnkManager_80079808::Instance()->field_0x70C, and saves/clears
     * g_gameState.displayFlags.isShown[0]. */
    EventAction();
    /* Calls fn_8016F094 for indices 0 and 1 on UnkManager_80079808::Instance()->field_0x70C,
     * restores sound via AudioManager::Instance()->ReleaseMuteForEvent(cachedMode)
     * (requires live sound manager), restores g_gameState.frameTime.playTimeScale = 1.0f and
     * g_gameState.displayFlags.isShown[0], and unfreezes players and the message manager. */
    ~EventAction();

    virtual void fn_8017458C(); /* 0x80204B20 */

    /* 0x4 */ u8 m_savedIsShown; /* name inferred; saved g_gameState.displayFlags.isShown[0] */
    /* 0x5 */ u8 field_0x5[0x8 - 0x5];

  private:
    EventAction(const EventAction &);
    EventAction &operator=(const EventAction &);
};
CHECK_SIZEOF(EventAction, 0x8);

class PauseAction : public IAction {
  public:
    /* Stops the play (CurrentStage::SetStopped) and pauses sound in mode 1 via
     * AudioManager::Instance()->SetPause(1) (requires live sound manager). */
    PauseAction();
    /* Resumes sound via AudioManager::Instance()->ReleasePause() (requires live
     * sound manager). */
    ~PauseAction();

    virtual void fn_8017458C(); /* 0x80209024 */

  private:
    PauseAction(const PauseAction &);
    PauseAction &operator=(const PauseAction &);
};
CHECK_SIZEOF(PauseAction, 0x4);

class GoalAction : public IAction {
  public:
    /* Freezes players, stops the play (CurrentStage::SetStopped), locks stage action requests,
     * stops sound (requires live sound manager), runs fn_802050A0(), saves/clears
     * g_gameState.sequence.canSkipEvent, sets g_gameState.currentStage.isDeathDisabled, and calls
     * fn_801D3928(). */
    GoalAction();
    /* Unfreezes players, restores g_gameState.sequence.canSkipEvent, calls
     * UnkManager_8003A840::Instance()->FreeAll(), sets
     * UnkManager_8003A840::Instance()->field_0x1810 = 1, clears
     * g_gameState.currentStage.isDeathDisabled, resumes message manager, and stops all sounds via
     * AudioManager::Instance()->StopAll() (requires live sound manager). */
    ~GoalAction();

    /* Drives the 11-state goal sequence (0..10): white fade-out, goal event playback, result
     * screen, optional post-stage event, save-data update (fn_80204D00), and next action request
     * (10 or 16). Requires live sound manager, live lbl_8051CE88[0], and a matching stage record
     * from UnkObject_800B74B4::Instance()->FindRecord(-1). */
    virtual void fn_8017458C(); /* 0x8020523C */

    /* Starts white fade-out (scale 3.0f), initializes m_state = 0 and m_timer = 60, selects
     * m_missionType (0..2) from completed missions (or save-data field_0x68 when
     * g_gameState.currentStage.isBoss is set), and stores m_missionType in
     * g_gameState.currentStage.clearedMission. */
    void fn_802050A0(); /* 0x802050A0 */
    /* Commits stage completion, route progression, rank/score/time records, secret keys, and A-rank
     * count to UnkObject_800BB74C::Instance(). Preconditions: when the stage sequence mode is
     * MODE_STORY and stage record bit 0x10 is clear, incoming signed data->field_0x0 must be in
     * 0..0x16 (writes field_0x4[index] and field_0x4[index + 1] unchecked); on the stage-record
     * path (g_gameState.sequence.isHardMode clear), g_gameState.currentStage.stageIndex must be in
     * 0..0x3A (indexes 59 rows unchecked), m_missionType must be in 0..2 when
     * g_gameState.currentStage.isBoss is clear, and g_gameState.clock.stageTime must be finite with
     * a truncated value fitting in s32 for UnkGameTime_801E45A4(float); paths reading
     * fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x20.field_0x0 require a non-null
     * entry 0. */
    void fn_80204D00(); /* 0x80204D00 */

    /* 0x04 */ s32 m_timer;               /* name inferred; countdown/elapsed ticks */
    /* 0x08 */ s32 m_prevTimer;           /* name inferred; m_timer from previous update */
    /* 0x0C */ s32 m_waitFrames;          /* name inferred; frames waited in state 2 */
    /* 0x10 */ MissionType m_missionType; /* name inferred */
    /* 0x14 */ bool m_savedCanSkipEvent;  /* name inferred; saved sequence.canSkipEvent */
    /* 0x15 */ u8 field_0x15[0x18 - 0x15];
    /* 0x18 */ s32 m_voiceId; /* name inferred; clear voice ID or -1 */
    /* 0x1C */ s32 m_state;   /* name inferred; 0..10 */

  private:
    GoalAction(const GoalAction &);
    GoalAction &operator=(const GoalAction &);
};
CHECK_SIZEOF(GoalAction, 0x20);

class RestartAction : public IAction {
  public:
    /* Locks stage action requests, starts fade-out (fn_80173878(1.0f, 1, 1)), stops the play
     * (CurrentStage::SetStopped), sets g_gameState.frameTime.playTimeScale = 0.0f, calls
     * fn_80058B38(UnkManagerSingleton_800522A8::Instance()), and initializes m_state/m_timer =
     * 0. */
    RestartAction();
    /* Unlocks stage action requests, restores g_gameState.frameTime.playTimeScale = 1.0f, and
     * resets timer via g_gameState.clock.ResetStageTime(). */
    ~RestartAction();

    /* State 0: once fn_80044E10() returns STATE_COVERED, clears messages/owners/effects and enters
     * state 1 (m_timer = 2).
     * State 1: after countdown, resets stage entry via fn_80178C54(UnkManager_80079808::Instance(),
     * 0), respawns players (0..1) with useOffset = false, and enters state 2 (m_timer = 2).
     * State 2: after countdown, spawns TStageInitalizeTask(task root 3, 2), requests
     * StageAction::Init, resets owners/missions/switches/enemies/renderer/players, calls the stage
     * record's m_startOver if non-null, sets the three time scales of g_gameState.frameTime to
     * 1.0f, and calls GameClock::ResetStageTime. */
    virtual void fn_8017458C(); /* 0x80205F28 */
    /* Returns true when m_state == 2. */
    virtual bool fn_8013D37C(); /* 0x80205F14 */

    /* 0x4 */ s32 m_state; /* name inferred; 0=fade, 1=reset, 2=init */
    /* 0x8 */ s32 m_timer; /* name inferred; countdown ticks */

  private:
    RestartAction(const RestartAction &);
    RestartAction &operator=(const RestartAction &);
};
CHECK_SIZEOF(RestartAction, 0xC);

class ContinueAction : public IAction {
  public:
    /* Locks stage action requests, starts fade-out (fn_80173878(1.0f, 0, 1)), stops the play
     * (CurrentStage::SetStopped), sets g_gameState.frameTime.playTimeScale = 0.0f, and initializes
     * m_state/m_timer = 0. */
    ContinueAction();
    /* Unlocks stage action requests and restores g_gameState.frameTime.playTimeScale = 1.0f. */
    ~ContinueAction();

    /* State 0: once fn_80044E10() returns STATE_COVERED, clears messages/effects/owners/switch
     * counter and enters state 1 (m_timer = 2).
     * State 1: after countdown, if fn_80178B5C(UnkManager_80079808::Instance(),
     * 0)->field_0x20.field_0x0 == 0 (requires entry 0 non-null) requests StageAction::TryAgain;
     * otherwise resets stage state (including MissionManager::Instance()->fn_8016DF7C() on USA),
     * respawns players (0..1), and enters state 2 (m_timer = 2).
     * State 2: after countdown, spawns TStageInitalizeTask(task root 3, 2), requests
     * StageAction::Init, resets enemies (and calls MissionManager::Instance()->fn_8016DF7C() on
     * Japan/PAL)/renderer, calls the stage record's m_resume if non-null, and sets
     * characterTimeScale and field_0x24 of g_gameState.frameTime to 1.0f. */
    virtual void fn_8017458C(); /* 0x802043AC */
    /* Returns true when m_state == 2. */
    virtual bool fn_8013D37C(); /* 0x80204398 */

    /* 0x4 */ s32 m_state; /* name inferred; 0=fade, 1=reset, 2=init */
    /* 0x8 */ s32 m_timer; /* name inferred; countdown ticks */

  private:
    ContinueAction(const ContinueAction &);
    ContinueAction &operator=(const ContinueAction &);
};
CHECK_SIZEOF(ContinueAction, 0xC);

class DeadAction : public IAction {
  public:
    DeadAction();
    ~DeadAction();

    /* Reads the stage record at g_gameState.currentStage.stageIndex unchecked (must be in 0..0x3A)
     * and requests StageAction::Result2P when bit 2 of field_0x8 is set; otherwise counts down
     * m_timer from 30, starts a black fade (fn_80204874 + fn_80173878), and requests
     * StageAction::Continue once fn_80044E10() returns STATE_COVERED. */
    virtual void fn_8017458C(); /* 0x80204794 */

    /* 0x4 */ s32 m_state; /* name inferred; 0 = countdown, 1 = waiting for fade */
    /* 0x8 */ s32 m_timer; /* name inferred; initialized to 30 */

  private:
    DeadAction(const DeadAction &);
    DeadAction &operator=(const DeadAction &);
};
CHECK_SIZEOF(DeadAction, 0xC);

class SaveAction : public IAction {
  public:
    /* Stops sound via AudioManager::Instance()->StopBGM() (requires live
     * sound manager), locks stage action requests, starts fade-out (fn_80173878(1.0f, 0, 1)), and
     * initializes m_state = 0 and m_started = false. */
    SaveAction();
    ~SaveAction();

    /* Waits until fn_80044E10() returns STATE_COVERED, loads "Save" message data via fn_8017792C,
     * spawns SaveCycle::CycleTask under UnkLayerManager_80046178::Instance()->GetLevel(16)
     * (requires UnkLayerManager_80046178::Instance() non-null), and sets m_started = true. Once
     * started with m_state == 0, polls m_saveTask->IsCycleFinished() (requires task allocation to
     * succeed and the task tree to keep the borrowed m_saveTask and its cycle (m_cycle) alive
     * until this action marks m_saveTask finished via m_flags |= 1). In m_state != 0, polls
     * fn_802E5810 on UnkManager_80117514 (requires its inner object to be live) before requesting
     * StageAction::End. */
    virtual void fn_8017458C(); /* 0x802E5C60 */

    /* 0x4 */ SaveCycle::CycleTask *m_saveTask; /* name inferred; borrowed task pointer */
    /* 0x8 */ s32 m_state;                      /* name inferred; 0=saving, 1=finishing */
    /* 0xC */ bool m_started;                   /* name inferred */

  private:
    SaveAction(const SaveAction &);
    SaveAction &operator=(const SaveAction &);
};
CHECK_SIZEOF(SaveAction, 0x10);

class TryAgainAction : public IAction {
  public:
    /* Locks stage action requests, stops the play (CurrentStage::SetStopped), sets
     * g_gameState.frameTime.playTimeScale = 0.0f, disables the messages
     * (UnkManager_80109D64::Disable), sets UnkManager_80074470::Instance()->field_0x10 = 2, and
     * calls fn_800A8CF4 on players. */
    TryAgainAction();
    /* Restores g_gameState.frameTime.playTimeScale = 1.0f, enables the messages, unlocks stage
     * action requests, and marks the GiGameOver task finished via fn_802E3B3C(). */
    ~TryAgainAction();

    /* When g_gameState.sequence.isHardMode is set, clears field_0x6C of the save data's
     * UnkProgress_801E5040 (the one in its first half), requests StageAction::Save, and sets
     * field_0x10 = 2. Otherwise reads the stage record at g_gameState.currentStage.stageIndex
     * unchecked (must be in 0..0x3A) and drives the try-again menu (requires live sound manager
     * from AudioManager::Instance() for menu sounds). State 0 enters state 1 whenever fn_802E3B64()
     * returns true, including when allocating the GiGameOver task fails and leaves no instance
     * (fn_802E3B0C/fn_802E3B20/fn_802E3AEC/fn_802E3B3C all tolerate that). */
    virtual void fn_8017458C(); /* 0x802E5E0C */

    /* 0x4 */ s32 m_state;      /* name inferred; 0=init, 1=menu, 2=closing, 3=done, 4=fallback */
    /* 0x8 */ bool m_selection; /* name inferred; true = retry, false = quit */

  private:
    TryAgainAction(const TryAgainAction &);
    TryAgainAction &operator=(const TryAgainAction &);
};
CHECK_SIZEOF(TryAgainAction, 0xC);

/* StageAction::ShowAction is declared in Game/StageActionShowAction.h. */

class FlashbackAction : public IAction {
  public:
    /* Freezes players/pause/sound/message managers (requires live sound manager from
     * AudioManager::Instance()), sets g_gameState.frameTime.playTimeScale = 0.0f, clears
     * g_gameState.splitScreen.screenMode, and initializes m_state to 0. */
    FlashbackAction();
    /* Releases sound restriction via AudioManager::Instance()->ReleaseMute()
     * (requires live sound manager), restores g_gameState.frameTime.playTimeScale = 1.0f, and
     * unfreezes players and the message manager. */
    ~FlashbackAction();

    /* State 0: when no TPjsEventActionManager is active (UnkObject_801723E0::Instance()->field_0x0
     * == 0), peeks lbl_80584720.m_flashbackQueue.Front() into m_entry (borrowed pointer to queue
     * slot 0). If non-null and entry->stageId matches g_gameState.currentStage.stageId (and is
     * non-zero), transitions to state 1; otherwise requests StageAction::End.
     * State 1: when fn_80177CB8() returns true, launches m_entry->eventId via fn_8017430C, pops the
     * queue, and returns to state 0. The selected entry must remain at the front of
     * lbl_80584720.m_flashbackQueue (no external Pop, Clear, or queue rebuild) between state 0 and
     * state 1 so m_entry still refers to the same entry when launched and popped. */
    virtual void fn_8017458C(); /* 0x80353BF4 */

    /* 0x4 */ s32 m_state;             /* name inferred; 0 = poll queue, 1 = wait to launch */
    /* 0x8 */ FlashbackEntry *m_entry; /* name inferred; borrowed pointer from m_flashbackQueue */

  private:
    FlashbackAction(const FlashbackAction &);
    FlashbackAction &operator=(const FlashbackAction &);
};
CHECK_SIZEOF(FlashbackAction, 0xC);

/* StageAction::Result2PAction is declared in Game/StageActionResult2PAction.h. */

class TimeupAction : public IAction {
  public:
    /* Locks stage action requests, freezes players (fn_800A8D48 + fn_800A8CF4), and initializes
     * m_state = 0 and m_timer = 1. */
    TimeupAction();
    ~TimeupAction();

    /* Reads the stage record at g_gameState.currentStage.stageIndex unchecked (must be in 0..0x3A)
     * and requests StageAction::Result2P when bit 2 of field_0x8 is set; otherwise counts down
     * m_timer from 1, starts a black fade (fn_80204874 + fn_80173878), and once fn_80044E10()
     * returns STATE_COVERED requests StageAction::TryAgain when
     * fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x20.field_0x0 == 0 (requires entry 0
     * non-null) or StageAction::Restart otherwise. */
    virtual void fn_8017458C(); /* 0x80351BDC */

    /* 0x4 */ s32 m_state; /* name inferred; 0 = countdown, 1 = waiting for fade */
    /* 0x8 */ s32 m_timer; /* name inferred; initialized to 1 */

  private:
    TimeupAction(const TimeupAction &);
    TimeupAction &operator=(const TimeupAction &);
};
CHECK_SIZEOF(TimeupAction, 0xC);

class EndAction : public IAction {
  public:
    /* Starts fade-out (fn_80173878(1.0f, 0, 1)), locks stage action requests, disables the pause
     * menu (requires non-null TPauseManager), sets
     * UnkManager_8003A840::Instance()->field_0x1810 = 1, and restricts sound via
     * AudioManager::Instance()->SetMute() (requires live sound manager). */
    EndAction();
    /* Releases sound restriction via AudioManager::Instance()->ReleaseMute()
     * (requires live sound manager), clears g_gameState.splitScreen.screenMode, and calls
     * fn_80178778(fn_80177D14()). */
    ~EndAction();

    /* While fn_80044E10() returns STATE_COVERED, resets m_timer to 10 if
     * fn_8025D104(InitManagerSingleton::Instance(), 2) returns true, TOneFileAsyncManager still has
     * tasks or lbl_805EE194 is nonzero. Otherwise counts down to zero, requests StageAction::Reset
     * and unlocks stage action requests. */
    virtual void fn_8017458C(); /* 0x80204950 */

    /* 0x4 */ u8 m_flag;   /* name inferred */
    /* 0x8 */ s32 m_timer; /* name inferred; initialized to 10 */

  private:
    EndAction(const EndAction &);
    EndAction &operator=(const EndAction &);
};
CHECK_SIZEOF(EndAction, 0xC);

} // namespace StageAction

/* Only the vtable pointer: InitAction, PlayAction and PauseAction are 4-byte allocations. */
CHECK_SIZEOF(StageAction::IAction, 0x4);

/* Forward declaration of the bullet manager defined in Game/BulletManagerTask.h. */
struct UnkManager_800522A8;

extern "C" {
/* Clears all active bullets via UnkBulletList_80058C60::Clear on manager's implementation (USA
 * (GUPE8P) 0x80058B38; requires manager to be non-null). */
void fn_80058B38(UnkManager_800522A8 *manager);
/* Returns whether the current stage has loaded its archive (USA 0x80177CB8). */
bool fn_80177CB8(void);
/* Returns the current StageManager, or null when there is none (USA 0x80177D14). */
StageManager *fn_80177D14(void);
/* Teardown callback invoked by StageAction::EndAction::~EndAction (USA 0x80178778; requires
 * manager to be non-null). */
void fn_80178778(StageManager *manager);
/* Releases the stage's collision data, table and file; manager is not used (USA 0x8017743C). */
void fn_8017743C(StageManager *manager);
void fn_8017786C(void);
}

#endif
