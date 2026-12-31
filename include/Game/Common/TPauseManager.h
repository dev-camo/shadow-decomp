#ifndef GAME_COMMON_TPAUSEMANAGER_H
#define GAME_COMMON_TPAUSEMANAGER_H

#include <dolphin/types.h>
#include "Game/System/HandleUser.h"
#include "Game/System/Task.h"
#include "layout_check.h"

/* The entries of the pause text (names inferred from the motions "Resume", "Restart" and "Quit" of
 * its scene). */
enum PauseEntry { PAUSE_ENTRY_RESUME, PAUSE_ENTRY_RESTART, PAUSE_ENTRY_QUIT, PAUSE_ENTRY_COUNT };

/* What is selected in the pause menu (struct and member names inferred). One record: the
 * constructors of folderPause and folderStoryRoute copy it whole, loading both words before storing
 * either. */
struct PauseSelections {
    /* The mission whose icon is selected (Mission::Type). */
    /* 0x0 */ s32 mission;
    /* The selected entry of the pause text (PauseEntry). */
    /* 0x4 */ s32 entry;
};
CHECK_SIZEOF(PauseSelections, 0x8);

/* What the pause manager is doing (names inferred from TPauseManager::Update, which runs it). An
 * enum: it takes four bytes here and one byte in the PS2 release (SLUS-21261), where
 * StartSuspension stores it at 0x2CE718. */
enum PauseState {
    /* No pad opens the menu. */
    PAUSE_STATE_DISABLED,
    /* Waits for a pad that opens the menu (GetPausePad). */
    PAUSE_STATE_READY,
    /* The pause menu of the first or second pad (UpdateMenu). folderPause is open. */
    PAUSE_STATE_MENU_PAD_1,
    PAUSE_STATE_MENU_PAD_2,
    /* folderStoryRoute is open, until the first pad returns to its menu (UpdateStoryRoute). */
    PAUSE_STATE_STORY_ROUTE,
    /* The questions before a restart (ConfirmRestart) and before quitting (ConfirmQuit). Nothing
     * sets these two. */
    PAUSE_STATE_CONFIRM_RESTART,
    PAUSE_STATE_CONFIRM_QUIT,
    /* Paused without a menu, from StartSuspension to EndSuspension. When Scroll Lock is pressed on
     * the first keyboard, CheckStepKey resumes the tasks and goes to STEP, which pauses them again
     * one frame later. */
    PAUSE_STATE_SUSPENDED,
    PAUSE_STATE_STEP,
    /* The menu is closed. The game goes on once no button of BUTTON_SET_DECIDE is down on the
     * pad. */
    PAUSE_STATE_CLOSING
};

/* The status of the pause menu (struct and member names inferred). TPauseManager holds it, and
 * folderPause and folderStoryRoute keep a copy of the one they last acted on. Their constructors
 * copy the whole record: that assignment is an implicit inline function, which is why
 * TPauseManager::Instance stays a call there. */
struct PauseStatus {
    /* 0x0 */ PauseState state;
    /* 0x4 */ PauseSelections selections;
};
CHECK_SIZEOF(PauseStatus, 0xC);

/* TPauseManager (class name and bases from RTTI): the 0x58-byte task that opens and runs the pause
 * menu. Create, the only function that sets s_instance, allocates it and runs its constructor
 * (0x801E3FF4 in USA (GUPE8P)), which installs its vtable at 0x18 with HandleUser's part at 0x28.
 * Update (0x801E3BBC) runs the state machine of m_status.state. The names of its members are
 * inferred. */
class TPauseManager : public Task, public HandleUser {
  public:
    /* What ApplyRequest shall do with the tasks (names inferred). An enum, as PauseState is: one
     * byte in the PS2 release, stored at 0x2CE71C. */
    enum Request { REQUEST_NONE, REQUEST_PAUSE, REQUEST_RESUME };

    /* What Update does after a frame of the pause menu (names inferred). An enum too: Update
     * compares a single byte in the PS2 release (0x2D03B8). */
    enum MenuResult {
        MENU_RESULT_NONE, /* the menu stays open */
        MENU_RESULT_RESUME,
        MENU_RESULT_STORY_ROUTE,
        MENU_RESULT_RESTART,
        MENU_RESULT_QUIT /* nothing more: ExecuteEntry has requested the stage action */
    };

    /* The answer to one of the two questions (names inferred). An enum too (0x2D0474 and 0x2D04FC
     * in the PS2 release). */
    enum ConfirmResult { CONFIRM_RESULT_NONE, CONFIRM_RESULT_YES, CONFIRM_RESULT_NO };

    TPauseManager(Task *parent);
    virtual ~TPauseManager();
    virtual void Update(float dt);

    /* The manager, or null until Create has made it (name inferred). It is an inline function: the
     * GameCube releases have its one copy behind folderPause's constructor (0x800BADE8 in USA
     * (GUPE8P)), the PS2 release (SLUS-21261) behind UpdateGame of GameSystem.cpp (0x2CC9A0). */
    static TPauseManager *Instance() {
        return s_instance;
    }

    /* Disable ends the pause and keeps the pads from opening the menu; Enable lets them open it
     * again (names of both inferred). The manager's own constructor calls the copy of Disable at
     * 0x801E4094. The other files, which do not see the bodies of CloseMenu and EndPause, have its
     * three steps in place.
     *
     * Matching workaround: Enable is inferred, because no release has a copy. At six places,
     * SavePoint::OnCancel (USA (GUPE8P) 0x8011764C) and StageManager::Update (0x801786E8) among
     * them, Instance stays a call in front of the store of the state. The compiler leaves it there
     * when the whole statement is one inline call, as with Disable. Revisit when a release with a
     * copy turns up. */
    void Disable() {
        CloseMenu();
        EndPause();
        m_status.state = PAUSE_STATE_DISABLED;
    }
    void Enable() {
        m_status.state = PAUSE_STATE_READY;
    }

    /* The names of the methods below are inferred from their bodies. That they are members is shown
     * by the North American Xbox release, which passes the manager in ecx (to ApplyRequest at
     * 0x5A1E0 and StartPause at 0x5A990, for example). */

    /* Creates the manager under the System root unless it exists. */
    static void Create();
    /* Ends PAUSE_STATE_SUSPENDED: clears g_gameState.isPaused, makes the menu ready, asks for
     * the tasks to resume, lets the play go on (CurrentStage::SetStopped) and requests
     * StageAction::Play. */
    void EndSuspension();
    /* Goes from PAUSE_STATE_DISABLED to PAUSE_STATE_SUSPENDED: sets g_gameState.isPaused, asks
     * for the tasks to pause, stops the play (CurrentStage::SetStopped) and requests
     * StageAction::Pause. */
    void StartSuspension();
    /* Asks for the tasks to resume, clears g_gameState.isPaused, lets the streams go on
     * (AudioManager::ReleaseADX) and clears g_gameState.currentStage.isDeathDisabled. */
    void EndPause();
    /* Clears the LandManager's field_0x180A and, when m_isMenuOpen is set, plays SE_SY01_WINCLOSE
     * through AudioManager::Play and clears it. */
    void CloseMenu();
    /* Opens the pause menu (the North American Xbox release passes the text "Pause Start" to its
     * debug output here, 0x5A991): sets or clears m_canRestart, sets the two selections, clears the
     * messages (MessageManager::Clear), pauses the tasks (TaskManager::Pause), sets
     * g_gameState.isPaused, g_gameState.currentStage.isDeathDisabled and the LandManager's
     * field_0x180A, starts the timer of the opening sound, pauses the streams
     * (AudioManager::PauseADX), sets m_isMenuOpen and requests StageAction::Pause. */
    void StartPause();
    /* When Scroll Lock is pressed on the first keyboard, asks for the tasks to resume and goes to
     * PAUSE_STATE_STEP. */
    void CheckStepKey();
    /* The two questions ask SAVE_MSG_SAVE_UNFORMATTED (0x13) and SAVE_MSG_LOAD_DATA_CORRUPT (0x14)
     * for the pad in m_menuPad (SaveMessageManager::PollMessage). In the finished message table
     * these are questions about a damaged memory card and damaged save data, so the two functions
     * are probably left over from an earlier one. ANSWER_2 means yes: ConfirmQuit then sets the
     * stage action manager's end mode to EndMode::Exit and requests StageAction::Save (after
     * storing the player's lives in the save data) when g_gameState.sequence.isHardMode is set,
     * otherwise StageAction::End, and ConfirmRestart requests StageAction::Restart. */
    ConfirmResult ConfirmQuit();
    ConfirmResult ConfirmRestart();
    /* True when m_isInputEnabled is set and the first user presses Y, which closes the story
     * route. */
    bool UpdateStoryRoute();
    /* Unless g_gameState.sequence.isHardMode is set, queues the stage's message for the selected
     * mission (StageInfo::missionMessage), when there is one: it clears the messages
     * (MessageManager::Clear) and passes the message's number and the selected mission, as the
     * branch, to MessageManager::EntryMessage. */
    void ShowMissionMessage();
    /* Acts on the selected entry of the pause text: returns MENU_RESULT_RESUME or
     * MENU_RESULT_RESTART for the first two; for PAUSE_ENTRY_QUIT it does what ConfirmQuit does for
     * a yes and returns MENU_RESULT_QUIT. */
    MenuResult ExecuteEntry() const;
    /* One frame of the pause menu for the pad of the state: moves the selections and returns
     * MENU_RESULT_STORY_ROUTE for the button that opens the story route, ExecuteEntry's result for
     * a confirmed entry, otherwise MENU_RESULT_NONE. */
    MenuResult UpdateMenu();
    /* Returns the user (0 or 1) whose pad opens the menu, or -1: the running stage action has to be
     * StageAction::Play without a request for another one, the screen has to be clear
     * (GetFadeState) and the menu must not be disabled. The first user opens it with START while
     * m_isInputEnabled is set, and so does the second one when g_gameState.currentStage.isTwoPlayer
     * is set as well. Otherwise it is m_requestedPad. */
    int GetPausePad();
    /* Under the same conditions as GetPausePad's first checks, stores in m_requestedPad 1 when pad
     * equals the second user pad's index (GamePeripheral::m_userPads[1]) and 0 otherwise. The disc
     * error handler calls it, so that the game is paused once the disc can be read again. */
    void RequestPause(u32 pad);
    /* Does what m_request asks for (TaskManager::Pause or Resume) and clears it. */
    void ApplyRequest();

    /* 0x30 */ PauseStatus m_status;
    /* While it is set, Update skips the state machine and the per-frame resets after it. The
     * constructor clears it and nothing sets it. */
    /* 0x3C */ bool m_isBlocked;
    /* Whether the pause text has the entry "Restart": StartPause sets it when
     * g_gameState.currentStage.isTwoPlayer is clear and player 0 has a life left, and clears it
     * otherwise. Without the entry UpdateMenu skips it, and folderPause hides the "restart" node of
     * the pause text and places the "resume" and "quit" nodes for two entries. */
    /* 0x3D */ bool m_canRestart;
    /* StartPause clears it; Update plays SE_SY00_WINOPEN and sets it once m_openSoundTimer has
     * counted down to 0 or less. */
    /* 0x3E */ bool m_isOpenSoundPlayed;
    /* The time left before that sound: StartPause stores 0.2 and Update subtracts dt while
     * m_isOpenSoundPlayed is clear. */
    /* 0x40 */ float m_openSoundTimer;
    /* Nothing reads it. */
    /* 0x44 */ Handle m_handle;
    /* 0x48 */ Request m_request;
    /* StartPause sets it; CloseMenu plays SE_SY01_WINCLOSE when it is set and clears it. */
    /* 0x4C */ bool m_isMenuOpen;
    /* UpdateMenu, GetPausePad and UpdateStoryRoute read the pads only while it is set. The
     * constructor sets it. When its projects are loaded and the object exists, TGiPause's update
     * clears it when the update of its folderPause or its folderStoryRoute returns true (a scene
     * still moves), otherwise sets it; without loaded projects the update only finishes the task
     * and leaves it unchanged. */
    /* 0x4D */ bool m_isInputEnabled;
    /* The pad (an index of GamePeripheral's states) of the menu: Update copies m_userPads[0] or [1]
     * here while the menu is open. */
    /* 0x50 */ u32 m_menuPad;
    /* The user (0 or 1) for whom RequestPause asked for the menu, or -1. Update stores -1 at the
     * end of each frame it runs the state machine. */
    /* 0x54 */ s32 m_requestedPad;

    static TPauseManager *s_instance;
};
CHECK_SIZEOF(TPauseManager, 0x58);

#endif
