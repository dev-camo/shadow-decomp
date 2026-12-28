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
    /* Reads the record of the current stage (g_gameState.currentStage.stage, unchecked). In a stage
     * with StageInfo::FLAG_SPLIT_SCREEN it divides the screen into a left and a right half and, on
     * Japan and PAL builds, locks the hero and the dark gauge. */
    PlayAction();
    /* On Japan and PAL builds (#if !defined(VERSION_GUPE8P)), reads the record of the current stage
     * again to unlock both gauges in such a stage; currentStage.stage must still be the stage whose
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
    /* Ends Chaos Control, stops the play (CurrentStage::SetStopped, play speed 0) and the split
     * screen, disables the pause menu and the messages, which get the layout for events
     * (MessageManager::m_useCutsceneLayout), mutes the sounds for the event, removes the bullets,
     * hides the players, locks both gauges and clears g_gameState.displayFlags.isShown[0]. The
     * sound mode of the event stands in a variable of the file, so only one EventAction can exist
     * at a time. */
    EventAction();
    /* Unlocks the gauges, ends the mute (AudioManager::ReleaseMuteForEvent), sets the play speed to
     * 1, shows the players, enables the messages, clears m_useCutsceneLayout and restores
     * g_gameState.displayFlags.isShown[0]. */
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
    /* Goal sequence states (names inferred from Update; 4-byte enumeration in GameCube releases,
     * single-byte enumeration in the PS2 release (SLUS-21261): sb at 0x4CF7D4, lbu at
     * 0x4CF98C). */
    enum State {
        STATE_WAIT_FADE_OUT = 0,
        STATE_WAIT_EVENT_START = 1,
        STATE_WAIT_BLOCK_LOAD = 2,
        STATE_WAIT_CLEAR_JINGLE = 3,
        STATE_WAIT_RESULT = 4,
        STATE_WAIT_LAST_STORY = 5,
        STATE_WAIT_HARD_MODE = 6,
        STATE_START_POST_EVENT = 7,
        STATE_WAIT_POST_EVENT_START = 8,
        STATE_WAIT_POST_EVENT_END = 9,
        STATE_FINISH = 10
    };

    /* Freezes players, stops the play (CurrentStage::SetStopped), locks stage action requests,
     * stops sound (requires live sound manager), runs InitGoal(), saves/clears
     * g_gameState.sequence.canSkipEvent, sets g_gameState.currentStage.isDeathDisabled, and calls
     * fn_801D3928(). */
    GoalAction();
    /* Shows the players, restores g_gameState.sequence.canSkipEvent, calls LandManager::FreeAll,
     * sets LandManager::m_loadingStopped, clears g_gameState.currentStage.isDeathDisabled, enables
     * the messages and stops all sounds (AudioManager::StopAll). */
    ~GoalAction();

    /* Drives the 11-state goal sequence (STATE_WAIT_FADE_OUT..STATE_FINISH): white fade-out, goal
     * event playback, result screen, optional post-stage event, save-data update (SaveResult), and
     * the request of the next action (StageAction::Save or StageAction::End). Requires live sound
     * manager, a live block manager, and a matching stage record from
     * StageInfoTable::Instance()->FindRecord(-1). */
    virtual void Update(); /* 0x8020523C */

    /* Starts white fade-out (scale 3.0f), initializes m_state = STATE_WAIT_FADE_OUT and
     * m_timer = 60, selects m_missionType (0..2) from completed missions (or the save data's
     * lastEndMode when g_gameState.currentStage.isBoss is set), and stores m_missionType in
     * g_gameState.currentStage.clearedMission (name inferred). */
    void InitGoal(); /* 0x802050A0 */
    /* Commits stage completion, route progression, rank/score/time records, secret keys, and A-rank
     * count to UnkObject_800BB74C::Instance() (name inferred). Preconditions: when the stage
     * sequence mode is MODE_STORY and the stage is not one of the last story
     * (StageInfo::FLAG_LAST_STORY), incoming signed data->field_0x0 must be in 0..0x16 (writes
     * field_0x4[index] and field_0x4[index + 1] unchecked); without the hard mode
     * (g_gameState.sequence.isHardMode clear), g_gameState.currentStage.stage must be a stage (it
     * indexes the save records unchecked), m_missionType must be in 0..2 when
     * g_gameState.currentStage.isBoss is clear, and g_gameState.clock.stageTime must be finite with
     * a truncated value fitting in s32 for UnkGameTime_801E45A4(float). */
    void SaveResult(); /* 0x80204D00 */

    /* 0x04 */ s32 m_timer;      /* name inferred; countdown/elapsed ticks */
    /* 0x08 */ s32 m_prevTimer;  /* name inferred; m_timer from previous update */
    /* 0x0C */ s32 m_waitFrames; /* name inferred; frames waited in STATE_WAIT_BLOCK_LOAD */
    /* 0x10 */ Mission::Type::Id m_missionType; /* name inferred */
    /* 0x14 */ bool m_savedCanSkipEvent;        /* name inferred; saved sequence.canSkipEvent */
    /* 0x15 */ u8 field_0x15[0x18 - 0x15];
    /* 0x18 */ s32 m_voiceId; /* name inferred; clear voice ID or -1 */
    /* 0x1C */ State m_state; /* name inferred */

  private:
    GoalAction(const GoalAction &);
    GoalAction &operator=(const GoalAction &);
};
CHECK_SIZEOF(GoalAction, 0x20);

class RestartAction : public IAction {
  public:
    /* Restart sequence states (names inferred from Update; 4-byte enumeration in GameCube
     * releases, single-byte enumeration in the PS2 release (SLUS-21261): sb at 0x4D163C, lbu at
     * 0x4D109C). */
    enum State { STATE_WAIT_FADE = 0, STATE_RESET_PLAYERS = 1, STATE_REINIT = 2 };

    /* Locks stage action requests, fades out with the logo (FadeOut), stops the play
     * (CurrentStage::SetStopped), sets g_gameState.frameTime.play.scale = 0.0f, deletes all bullets
     * (BulletManager::Clear), and initializes m_state = STATE_WAIT_FADE and m_timer = 0. */
    RestartAction();
    /* Unlocks stage action requests, restores g_gameState.frameTime.play.scale = 1.0f, and resets
     * timer via g_gameState.clock.ResetStageTime(). */
    ~RestartAction();

    /* STATE_WAIT_FADE: once the screen is covered (GetFadeState), clears messages/owners/effects
     * and enters STATE_RESET_PLAYERS (m_timer = 2). STATE_RESET_PLAYERS: after countdown, calls
     * StageStatus::Reset(false), puts the players back to their start positions
     * (PlacePlayers(false)) and resets them, and enters STATE_REINIT (m_timer = 2). STATE_REINIT:
     * after countdown, creates a TStageInitalizeTask that keeps the players, requests
     * StageAction::Init, resets owners/missions/switches/enemies/renderer/players, calls the
     * stage's own startOver function (StageInfo) if it has one, sets the three time scales of
     * g_gameState.frameTime to 1.0f, and calls GameClock::ResetStageTime. */
    virtual void Update(); /* 0x80205F28 */
    /* Returns true when m_state == STATE_REINIT. */
    virtual bool IsStageReset(); /* 0x80205F14 */

    /* 0x4 */ State m_state; /* name inferred */
    /* 0x8 */ s32 m_timer;   /* name inferred; countdown ticks */

  private:
    RestartAction(const RestartAction &);
    RestartAction &operator=(const RestartAction &);
};
CHECK_SIZEOF(RestartAction, 0xC);

class ContinueAction : public IAction {
  public:
    /* Continue sequence states (names inferred from Update; 4-byte enumeration in GameCube
     * releases, single-byte enumeration in the PS2 release (SLUS-21261): sb at 0x4CE8DC, lbu at
     * 0x4CE2AC). */
    enum State { STATE_WAIT_FADE = 0, STATE_RESET_PLAYERS = 1, STATE_REINIT = 2 };

    /* Locks stage action requests, fades out (FadeOut), stops the play (CurrentStage::SetStopped),
     * sets g_gameState.frameTime.play.scale = 0.0f, and initializes m_state = STATE_WAIT_FADE and
     * m_timer = 0. */
    ContinueAction();
    /* Unlocks stage action requests and restores g_gameState.frameTime.play.scale = 1.0f. */
    ~ContinueAction();

    /* STATE_WAIT_FADE: once the screen is covered (GetFadeState), clears
     * messages/effects/owners/switch counter and enters STATE_RESET_PLAYERS (m_timer = 2).
     * STATE_RESET_PLAYERS: after countdown, requests StageAction::TryAgain if player 0 has no
     * lives left; otherwise resets stage state (including MissionManager::Instance()->Continue()
     * on USA), puts the players back to their start positions (PlacePlayers(true)) and resets
     * them, and enters STATE_REINIT (m_timer = 2). STATE_REINIT: after countdown, creates a
     * TStageInitalizeTask that keeps the players, requests StageAction::Init, resets enemies (and
     * calls MissionManager::Instance()->Continue() on Japan/PAL)/renderer, calls the stage's own
     * resume function (StageInfo) if it has one, and sets character.scale and field_0x24 of
     * g_gameState.frameTime to 1.0f. */
    virtual void Update(); /* 0x802043AC */
    /* Returns true when m_state == STATE_REINIT. */
    virtual bool IsStageReset(); /* 0x80204398 */

    /* 0x4 */ State m_state; /* name inferred */
    /* 0x8 */ s32 m_timer;   /* name inferred; countdown ticks */

  private:
    ContinueAction(const ContinueAction &);
    ContinueAction &operator=(const ContinueAction &);
};
CHECK_SIZEOF(ContinueAction, 0xC);

class DeadAction : public IAction {
  public:
    /* Death sequence states (names inferred from Update; 4-byte enumeration in GameCube releases,
     * single-byte enumeration in the PS2 release (SLUS-21261): sb at 0x4CEB50, lbu at 0x4CE9F4,
     * sb at 0x4CEA30). */
    enum State { STATE_COUNTDOWN = 0, STATE_WAIT_FADE = 1 };

    DeadAction();
    ~DeadAction();

    /* Reads the record of the current stage (g_gameState.currentStage.stage, unchecked) and
     * requests StageAction::Result2P in a stage for two players (StageInfo::FLAG_TWO_PLAYER);
     * otherwise counts down m_timer from 30, fades out to black (SetFadeColor, FadeOut), and
     * requests StageAction::Continue once the screen is covered (GetFadeState). */
    virtual void Update(); /* 0x80204794 */

    /* 0x4 */ State m_state; /* name inferred */
    /* 0x8 */ s32 m_timer;   /* name inferred; initialized to 30 */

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
    /* Try-again menu states (names inferred from Update; 4-byte enumeration in GameCube releases,
     * single-byte enumeration in the PS2 release (SLUS-21261): sb at 0x60B8F0, lbu at 0x60B884).
     * Update has no case for STATE_DONE. */
    enum State {
        STATE_CREATE_MENU = 0,
        STATE_SELECT = 1,
        STATE_WAIT_CLOSE = 2,
        STATE_DONE = 3,
        STATE_NO_MENU = 4
    };

    /* Locks stage action requests, stops the play (CurrentStage::SetStopped), sets
     * g_gameState.frameTime.play.scale = 0.0f, disables the messages (MessageManager::Disable),
     * sets the end mode of the action manager to EndMode::Exit, and calls
     * PlayerManager::StopChaosControl on players. */
    TryAgainAction();
    /* Restores g_gameState.frameTime.play.scale = 1.0f, enables the messages, unlocks stage action
     * requests, and marks the GiGameOver task finished via GiGameOver::Close(). */
    ~TryAgainAction();

    /* When g_gameState.sequence.isHardMode is set, clears field_0x6C of the save data's
     * UnkProgress_801E5040 (the one in its first half), requests StageAction::Save, and sets the
     * end mode to EndMode::Exit. Otherwise reads the record of the current stage
     * (g_gameState.currentStage.stage, unchecked) and drives the try-again menu (requires live
     * sound manager from AudioManager::Instance() for menu sounds). STATE_CREATE_MENU enters
     * STATE_SELECT whenever GiGameOver::Create() returns true, including when allocating the
     * GiGameOver task fails and leaves no instance (SetChoice/IsBusy/Confirm/Close all tolerate
     * that). */
    virtual void Update(); /* 0x802E5E0C */

    /* 0x4 */ State m_state;    /* name inferred */
    /* 0x8 */ bool m_selection; /* name inferred; true = retry, false = quit */

  private:
    TryAgainAction(const TryAgainAction &);
    TryAgainAction &operator=(const TryAgainAction &);
};
CHECK_SIZEOF(TryAgainAction, 0xC);

/* StageAction::ShowAction is declared in Game/StageActionShowAction.h. */

class FlashbackAction : public IAction {
  public:
    /* Flashback queue states (names inferred from Update; 4-byte enumeration in GameCube
     * releases, single-byte enumeration in the PS2 release (SLUS-21261): sb at 0x65E060, lbu at
     * 0x65DDA4). */
    enum State { STATE_POLL_QUEUE = 0, STATE_WAIT_LAUNCH = 1 };

    /* Ends the players' DarkAwake and HeroAwake states (PlayerManager::EndAwake), stops the play
     * (CurrentStage::SetStopped, play speed 0) and the split screen, disables the pause menu and
     * the messages, which get the layout for events (MessageManager::m_useCutsceneLayout), mutes
     * the sounds, removes the bullets and hides the players. */
    FlashbackAction();
    /* Ends the mute (AudioManager::ReleaseMute), sets the play speed to 1, shows the players,
     * enables the messages and clears m_useCutsceneLayout. */
    ~FlashbackAction();

    /* STATE_POLL_QUEUE: when no event runs (EventControl::Instance()->m_manager == 0), peeks
     * g_stageSequenceArgs.m_flashbackQueue.Front() into m_entry (borrowed pointer to queue slot 0).
     * If non-null and entry->stageNumber matches g_gameState.currentStage.stageNumber (and is
     * non-zero), transitions to STATE_WAIT_LAUNCH; otherwise requests StageAction::End.
     * STATE_WAIT_LAUNCH: when the stage's archive has been read (IsStageDataLoaded), launches
     * m_entry->eventId via StartEvent, pops the queue, and returns to STATE_POLL_QUEUE. The
     * selected entry must remain at the front of g_stageSequenceArgs.m_flashbackQueue (no external
     * Pop, Clear, or queue rebuild) between STATE_POLL_QUEUE and STATE_WAIT_LAUNCH so m_entry still
     * refers to the same entry when launched and popped. */
    virtual void Update(); /* 0x80353BF4 */

    /* 0x4 */ State m_state;           /* name inferred */
    /* 0x8 */ FlashbackEntry *m_entry; /* name inferred; borrowed pointer from m_flashbackQueue */

  private:
    FlashbackAction(const FlashbackAction &);
    FlashbackAction &operator=(const FlashbackAction &);
};
CHECK_SIZEOF(FlashbackAction, 0xC);

/* StageAction::Result2PAction is declared in Game/StageActionResult2PAction.h. */

class TimeupAction : public IAction {
  public:
    /* Time-up sequence states (names inferred from Update; 4-byte enumeration in GameCube releases,
     * single-byte enumeration in the PS2 release (SLUS-21261): sb at 0x6614C0, lbu at 0x6612E4,
     * sb at 0x661320). */
    enum State { STATE_COUNTDOWN = 0, STATE_WAIT_FADE = 1 };

    /* Locks stage action requests, freezes players (PlayerManager::EndAwake +
     * PlayerManager::StopChaosControl), and initializes m_state = STATE_COUNTDOWN and
     * m_timer = 1. */
    TimeupAction();
    ~TimeupAction();

    /* Reads the record of the current stage (g_gameState.currentStage.stage, unchecked) and
     * requests StageAction::Result2P in a stage for two players (StageInfo::FLAG_TWO_PLAYER);
     * otherwise counts down m_timer from 1, fades out to black with the logo (SetFadeColor,
     * FadeOut), and once the screen is covered (GetFadeState) requests StageAction::TryAgain when
     * player 0 has no lives left and StageAction::Restart otherwise. */
    virtual void Update(); /* 0x80351BDC */

    /* 0x4 */ State m_state; /* name inferred */
    /* 0x8 */ s32 m_timer;   /* name inferred; initialized to 1 */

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
     * manager), ends the split screen (SplitScreen::screenMode), and has the stage end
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
