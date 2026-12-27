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

/* The numbers of the stage actions, as StageActionManager uses them. The North American Xbox
 * release prints each requested one as "Change Entry -> %s" with the enumerator, for example
 * "StageAction :: Play" (0x16DB80, table at 0x5012A0). It is an enumeration in the original too:
 * the manager stores a request as a word in the GameCube releases (USA (GUPE8P) 0x80175F10) and as
 * a single byte in the PS2 release (SLUS-21261, 0x2F84F4). The name of the type is inferred. */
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

/* StageAction::IAction (class name from RTTI): the base of the StageAction classes. Its vtable (USA
 * (GUPE8P) 0x80543CDC) has the two functions and no destructor. The destructor is implicit and
 * therefore not virtual: the concrete destructors (for example InitAction's, 0x80205D10) store only
 * their own vtable, as this compiler emits for a base without a declared destructor, while a
 * declared protected ~IAction() {} adds a store of IAction's vtable (measured). The boost deleters
 * in Game/StageAction.cpp destroy actions through their concrete classes. */
class IAction {
  public:
    /* Runs the action for one frame (name inferred). Every action has its own. */
    virtual void Update() {}
    /* Whether the action has already put the players back to the start of the stage or to the last
     * save point (name inferred). Only RestartAction and ContinueAction do that and have their own
     * function; the shooting game then clears its table (ShootingGame::ManagerTask). */
    virtual bool IsStageReset() {
        return false;
    }
};

/* The action classes (class names from RTTI) that StageActionManager::ApplyRequest creates. Their
 * constructors, destructors and overrides are defined elsewhere; the destructors are not virtual
 * (the boost deleters call them directly). The numbers in the comments are USA addresses. Sizes are
 * the ones ApplyRequest allocates; the members are not recovered here. As safeguards for these
 * partial views, copying and assignment are private and undefined; the original copy behaviour is
 * not established. */
class InitAction : public IAction {
  public:
    /* An enumeration in the original too: s_state is a word in the GameCube releases (USA (GUPE8P)
     * 0x805EFC20) and a single byte in the PS2 release (SLUS-21261, sb at 0x2F9AB0), as the
     * enumerations of the two compilers are. The names are inferred. */
    enum State { STATE_WAIT, STATE_READY };

    /* Stops the play (CurrentStage::SetStopped) and sets STATE_WAIT. */
    InitAction();
    ~InitAction();

    /* In STATE_READY requests the action with which the stage begins: StageAction::Show in a stage
     * for two players, StageAction::Flashback in a flashback, and StageAction::Play otherwise,
     * where the event in front of the stage follows (StageTriggerEvent::StartEvent) and the screen
     * is covered (FadeManager::SetAlpha). */
    virtual void Update(); /* 0x80205C70 */

    /* TStageInitalizeTask sets STATE_READY when the stage is set up. That it is a static member is
     * inferred. */
    static State s_state;

  private:
    InitAction(const InitAction &);
    InitAction &operator=(const InitAction &);
};
CHECK_SIZEOF(InitAction, 0x4);

class PlayAction : public IAction {
  public:
    /* Reads the stage record at g_gameState.currentStage.stageIndex unchecked (must be in 0..0x3A).
     * In a stage with StageInfo::FLAG_SPLIT_SCREEN it divides the screen into a left and a right
     * half and, on Japan and PAL builds, locks the hero and the dark gauge. */
    PlayAction();
    /* On Japan and PAL builds (#if !defined(VERSION_GUPE8P)), repeats the unchecked record lookup
     * with g_gameState.currentStage.stageIndex to unlock both gauges in such a stage;
     * currentStage.stageIndex must remain in 0..0x3A and still identify the stage record whose
     * flags governed setup. */
    ~PlayAction();

    virtual void Update(); /* 0x80205DDC */

  private:
    PlayAction(const PlayAction &);
    PlayAction &operator=(const PlayAction &);
};
CHECK_SIZEOF(PlayAction, 0x4);

class EventAction : public IAction {
  public:
    /* Freezes players/pause/sound/message managers (requires live sound manager from
     * AudioManager::Instance()), caches sound mode (UnkObject_801723E0::Instance()->field_0x0 == 0)
     * in file-local state (requires non-overlapping EventAction lifetimes), locks the hero and the
     * dark gauge, and saves/clears g_gameState.displayFlags.isShown[0]. */
    EventAction();
    /* Unlocks the hero and the dark gauge, restores sound via
     * AudioManager::Instance()->ReleaseMuteForEvent(cachedMode) (requires live sound manager),
     * restores g_gameState.frameTime.play.scale = 1.0f and g_gameState.displayFlags.isShown[0], and
     * unfreezes players and the message manager. */
    ~EventAction();

    virtual void Update(); /* 0x80204B20 */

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

    virtual void Update(); /* 0x80209024 */

  private:
    PauseAction(const PauseAction &);
    PauseAction &operator=(const PauseAction &);
};
CHECK_SIZEOF(PauseAction, 0x4);

class GoalAction : public IAction {
  public:
    /* Freezes players, stops the play (CurrentStage::SetStopped), locks stage action requests,
     * stops sound (requires live sound manager), runs InitGoal(), saves/clears
     * g_gameState.sequence.canSkipEvent, sets g_gameState.currentStage.isDeathDisabled, and calls
     * fn_801D3928(). */
    GoalAction();
    /* Unfreezes players, restores g_gameState.sequence.canSkipEvent, calls
     * LandManager::Instance()->FreeAll(), sets LandManager::Instance()->m_loadingStopped, clears
     * g_gameState.currentStage.isDeathDisabled, resumes message manager, and stops all sounds via
     * AudioManager::Instance()->StopAll() (requires live sound manager). */
    ~GoalAction();

    /* Drives the 11-state goal sequence (0..10): white fade-out, goal event playback, result
     * screen, optional post-stage event, save-data update (SaveResult), and the request of the next
     * action (StageAction::Save or StageAction::End). Requires live sound manager, a live block
     * manager, and a matching stage record from StageInfoTable::Instance()->FindRecord(-1). */
    virtual void Update(); /* 0x8020523C */

    /* Starts white fade-out (scale 3.0f), initializes m_state = 0 and m_timer = 60, selects
     * m_missionType (0..2) from completed missions (or the save data's lastEndMode when
     * g_gameState.currentStage.isBoss is set), and stores m_missionType in
     * g_gameState.currentStage.clearedMission (name inferred). */
    void InitGoal(); /* 0x802050A0 */
    /* Commits stage completion, route progression, rank/score/time records, secret keys, and A-rank
     * count to UnkObject_800BB74C::Instance() (name inferred). Preconditions: when the stage
     * sequence mode is MODE_STORY and the stage is not one of the last story
     * (StageInfo::FLAG_LAST_STORY), incoming signed data->field_0x0 must be in 0..0x16 (writes
     * field_0x4[index] and field_0x4[index + 1] unchecked); on the stage-record path
     * (g_gameState.sequence.isHardMode clear), g_gameState.currentStage.stageIndex must be in
     * 0..0x3A (indexes 59 rows unchecked), m_missionType must be in 0..2 when
     * g_gameState.currentStage.isBoss is clear, and g_gameState.clock.stageTime must be finite with
     * a truncated value fitting in s32 for UnkGameTime_801E45A4(float). */
    void SaveResult(); /* 0x80204D00 */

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
    /* Locks stage action requests, fades out with the logo (FadeOut), stops the play
     * (CurrentStage::SetStopped), sets g_gameState.frameTime.play.scale = 0.0f, deletes all bullets
     * (BulletManager::Clear), and initializes m_state/m_timer = 0. */
    RestartAction();
    /* Unlocks stage action requests, restores g_gameState.frameTime.play.scale = 1.0f, and resets
     * timer via g_gameState.clock.ResetStageTime(). */
    ~RestartAction();

    /* State 0: once the screen is covered (GetFadeState), clears messages/owners/effects and enters
     * state 1 (m_timer = 2). State 1: after countdown, calls StageStatus::Reset(false), puts the
     * players back to their start positions (PlacePlayers(false)) and resets them, and enters state
     * 2 (m_timer = 2). State 2: after countdown, creates a TStageInitalizeTask that keeps the
     * players, requests StageAction::Init, resets
     * owners/missions/switches/enemies/renderer/players, calls the stage's own startOver function
     * (StageInfo) if it has one, sets the three time scales of g_gameState.frameTime to 1.0f, and
     * calls GameClock::ResetStageTime. */
    virtual void Update(); /* 0x80205F28 */
    /* Returns true when m_state == 2. */
    virtual bool IsStageReset(); /* 0x80205F14 */

    /* 0x4 */ s32 m_state; /* name inferred; 0=fade, 1=reset, 2=init */
    /* 0x8 */ s32 m_timer; /* name inferred; countdown ticks */

  private:
    RestartAction(const RestartAction &);
    RestartAction &operator=(const RestartAction &);
};
CHECK_SIZEOF(RestartAction, 0xC);

class ContinueAction : public IAction {
  public:
    /* Locks stage action requests, fades out (FadeOut), stops the play (CurrentStage::SetStopped),
     * sets g_gameState.frameTime.play.scale = 0.0f, and initializes m_state/m_timer = 0. */
    ContinueAction();
    /* Unlocks stage action requests and restores g_gameState.frameTime.play.scale = 1.0f. */
    ~ContinueAction();

    /* State 0: once the screen is covered (GetFadeState), clears messages/effects/owners/switch
     * counter and enters state 1 (m_timer = 2). State 1: after countdown, requests
     * StageAction::TryAgain if player 0 has no lives left; otherwise resets stage state (including
     * MissionManager::Instance()->fn_8016DF7C() on USA), puts the players back to their start
     * positions (PlacePlayers(true)) and resets them, and enters state 2 (m_timer = 2). State 2:
     * after countdown, creates a TStageInitalizeTask that keeps the players, requests
     * StageAction::Init, resets enemies (and calls MissionManager::Instance()->fn_8016DF7C() on
     * Japan/PAL)/renderer, calls the stage's own resume function (StageInfo) if it has one, and
     * sets character.scale and field_0x24 of g_gameState.frameTime to 1.0f. */
    virtual void Update(); /* 0x802043AC */
    /* Returns true when m_state == 2. */
    virtual bool IsStageReset(); /* 0x80204398 */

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
     * and requests StageAction::Result2P in a stage for two players (StageInfo::FLAG_TWO_PLAYER);
     * otherwise counts down m_timer from 30, fades out to black (SetFadeColor, FadeOut), and
     * requests StageAction::Continue once the screen is covered (GetFadeState). */
    virtual void Update(); /* 0x80204794 */

    /* 0x4 */ s32 m_state; /* name inferred; 0 = countdown, 1 = waiting for fade */
    /* 0x8 */ s32 m_timer; /* name inferred; initialized to 30 */

  private:
    DeadAction(const DeadAction &);
    DeadAction &operator=(const DeadAction &);
};
CHECK_SIZEOF(DeadAction, 0xC);

class SaveAction : public IAction {
  public:
    /* Stops sound via AudioManager::Instance()->StopBGM() (requires live sound manager), locks
     * stage action requests, fades out (FadeOut), and initializes m_state = 0 and m_started =
     * false. */
    SaveAction();
    ~SaveAction();

    /* Waits until the screen is covered (GetFadeState), loads the "Save" messages
     * (LoadStageMessageDisp), spawns SaveCycle::CycleTask under
     * RenderLevelManager::Instance()->GetLevel(RenderLevel_Gindows) (requires
     * RenderLevelManager::Instance() non-null), and sets m_started = true. Once started with
     * m_state == 0, polls m_saveTask->IsCycleFinished() (requires task allocation to succeed and
     * the task tree to keep the borrowed m_saveTask and its cycle (m_cycle) alive until this action
     * finishes m_saveTask). In m_state != 0, polls SaveMessageManager::IsHidden (requires its inner
     * object to be live) before requesting StageAction::End. */
    virtual void Update(); /* 0x802E5C60 */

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
     * g_gameState.frameTime.play.scale = 0.0f, disables the messages
     * (UnkManager_80109D64::Disable), sets the end mode of the action manager to EndMode::Exit, and
     * calls PlayerManager::StopChaosControl on players. */
    TryAgainAction();
    /* Restores g_gameState.frameTime.play.scale = 1.0f, enables the messages, unlocks stage action
     * requests, and marks the GiGameOver task finished via GiGameOver::Close(). */
    ~TryAgainAction();

    /* When g_gameState.sequence.isHardMode is set, clears field_0x6C of the save data's
     * UnkProgress_801E5040 (the one in its first half), requests StageAction::Save, and sets the
     * end mode to EndMode::Exit. Otherwise reads the stage record at
     * g_gameState.currentStage.stageIndex unchecked (must be in 0..0x3A) and drives the try-again
     * menu (requires live sound manager from AudioManager::Instance() for menu sounds). State 0
     * enters state 1 whenever GiGameOver::Create() returns true, including when allocating the
     * GiGameOver task fails and leaves no instance (SetChoice/IsBusy/Confirm/Close all tolerate
     * that). */
    virtual void Update(); /* 0x802E5E0C */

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
     * AudioManager::Instance()), sets g_gameState.frameTime.play.scale = 0.0f, clears
     * g_gameState.splitScreen.screenMode, and initializes m_state to 0. */
    FlashbackAction();
    /* Releases sound restriction via AudioManager::Instance()->ReleaseMute() (requires live sound
     * manager), restores g_gameState.frameTime.play.scale = 1.0f, and unfreezes players and the
     * message manager. */
    ~FlashbackAction();

    /* State 0: when no TPjsEventActionManager is active (UnkObject_801723E0::Instance()->field_0x0
     * == 0), peeks g_stageSequenceArgs.m_flashbackQueue.Front() into m_entry (borrowed pointer to
     * queue slot 0). If non-null and entry->stageNumber matches
     * g_gameState.currentStage.stageNumber (and is non-zero), transitions to state 1; otherwise
     * requests StageAction::End. State 1: when the stage's archive has been read
     * (IsStageDataLoaded), launches m_entry->eventId via StartEvent, pops the queue, and returns to
     * state 0. The selected entry must remain at the front of g_stageSequenceArgs.m_flashbackQueue
     * (no external Pop, Clear, or queue rebuild) between state 0 and state 1 so m_entry still
     * refers to the same entry when launched and popped. */
    virtual void Update(); /* 0x80353BF4 */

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
    /* Locks stage action requests, freezes players (PlayerManager::EndAwake +
     * PlayerManager::StopChaosControl), and initializes m_state = 0 and m_timer = 1. */
    TimeupAction();
    ~TimeupAction();

    /* Reads the stage record at g_gameState.currentStage.stageIndex unchecked (must be in 0..0x3A)
     * and requests StageAction::Result2P in a stage for two players (StageInfo::FLAG_TWO_PLAYER);
     * otherwise counts down m_timer from 1, fades out to black with the logo (SetFadeColor,
     * FadeOut), and once the screen is covered (GetFadeState) requests StageAction::TryAgain when
     * player 0 has no lives left and StageAction::Restart otherwise. */
    virtual void Update(); /* 0x80351BDC */

    /* 0x4 */ s32 m_state; /* name inferred; 0 = countdown, 1 = waiting for fade */
    /* 0x8 */ s32 m_timer; /* name inferred; initialized to 1 */

  private:
    TimeupAction(const TimeupAction &);
    TimeupAction &operator=(const TimeupAction &);
};
CHECK_SIZEOF(TimeupAction, 0xC);

class EndAction : public IAction {
  public:
    /* Fades out (FadeOut), locks stage action requests, disables the pause menu (requires non-null
     * TPauseManager), sets LandManager::Instance()->m_loadingStopped, and restricts sound via
     * AudioManager::Instance()->SetMute() (requires live sound manager). */
    EndAction();
    /* Releases sound restriction via AudioManager::Instance()->ReleaseMute() (requires live sound
     * manager), clears g_gameState.splitScreen.screenMode, and has the stage end
     * (StageManager::RequestFinalize). */
    ~EndAction();

    /* While the screen is covered (GetFadeState), resets m_timer to 10 if
     * InitManagerSingleton::Instance()->HasActive(2) returns true, TOneFileAsyncManager still has
     * tasks or g_oneFileLoadCount is nonzero. Otherwise counts down to zero, requests
     * StageAction::Reset and unlocks stage action requests. */
    virtual void Update(); /* 0x80204950 */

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

#endif
