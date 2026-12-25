#ifndef GAME_TPAUSEMANAGER_H
#define GAME_TPAUSEMANAGER_H

#include <dolphin/types.h>
#include "Game/HandleUser.h"
#include "Game/Task.h"
#include "layout_check.h"

/* The two selection words of the pause menu (placeholder name). They are one record: the
 * constructors of folderPause and folderStoryRoute copy it whole, loading both words before storing
 * either. The array member is inferred. */
struct UnkPair_800BADE8 {
    /* [0]: folderPause compares it with its own copy to play the arrow motions, switches on its
     * values 0, 1 and 2 for the selection motions of the dark, normal and hero icons, and uses
     * it as the index of the entry in UnkRecord_80176C3C::field_0x1C and as the second number
     * for fn_80049BC0. [1]: folderPause switches on its values 0, 1 and 2 for the "Resume",
     * "Restart" and "Quit" motions of the pause text (meanings unknown). */
    /* 0x0 */ s32 field_0x0[2];
};
CHECK_SIZEOF(UnkPair_800BADE8, 0x8);

/* What the pause manager is doing (names inferred from TPauseManager::Update, which runs it). An
 * enum: it takes four bytes here and one byte in the PS2 release (SLUS-21261), where fn_801E2E88
 * stores it at 0x2CE718. */
enum UnkPauseState {
    /* No pad opens the menu. */
    PAUSE_STATE_DISABLED,
    /* Waits for a pad that opens the menu (fn_801E3A28). */
    PAUSE_STATE_READY,
    /* The pause menu of the first or second pad (fn_801E3404). folderPause is open. */
    PAUSE_STATE_MENU_PAD_1,
    PAUSE_STATE_MENU_PAD_2,
    /* folderStoryRoute is open, until the first pad returns to its menu (fn_801E3260). */
    PAUSE_STATE_STORY_ROUTE,
    /* The questions before a restart (fn_801E31E8) and before quitting (fn_801E3120). Nothing sets
     * these two. */
    PAUSE_STATE_CONFIRM_RESTART,
    PAUSE_STATE_CONFIRM_QUIT,
    /* Paused without a menu, from fn_801E2E88 to fn_801E2E30. For key 0x47 of the first keyboard
     * fn_801E30C4 resumes the tasks and goes to STEP, which pauses them again one frame later. */
    PAUSE_STATE_SUSPENDED,
    PAUSE_STATE_STEP,
    /* The menu is closed. The game goes on once the pad has no button of fn_803560C8's set 1
     * pressed. */
    PAUSE_STATE_CLOSING
};

/* The status of the pause menu (placeholder name; member names inferred). TPauseManager holds it,
 * and folderPause and folderStoryRoute keep a copy of the one they last acted on. Their
 * constructors copy the whole record: that assignment is an implicit inline function, which is why
 * TPauseManager::Instance stays a call there. */
struct UnkPauseStatus_800BADE8 {
    /* 0x0 */ UnkPauseState state;
    /* 0x4 */ UnkPair_800BADE8 selections;
};
CHECK_SIZEOF(UnkPauseStatus_800BADE8, 0xC);

/* TPauseManager (class name and bases from RTTI): the 0x58-byte task that opens and runs the pause
 * menu. fn_801E3F24, the only function that sets s_instance, allocates it and runs its constructor
 * (0x801E3FF4 in USA (GUPE8P)), which installs its vtable at 0x18 with HandleUser's part at
 * 0x28. Update (0x801E3BBC) runs the state machine of m_status.state. Member names are
 * placeholders; their meanings are inferred from the code that uses them. */
class TPauseManager : public Task, public HandleUser {
  public:
    /* What fn_801E3EC4 shall do with the tasks (names inferred). An enum, as UnkPauseState is: one
     * byte in the PS2 release, stored at 0x2CE71C. */
    enum Request { REQUEST_NONE, REQUEST_PAUSE, REQUEST_RESUME };

    TPauseManager(Task *parent);
    virtual ~TPauseManager();
    virtual void Update(float dt);

    /* The manager, or null until fn_801E3F24 has created it (name inferred). It is an inline
     * function: the GameCube releases have its one copy behind folderPause's constructor
     * (0x800BADE8 in USA (GUPE8P)), the PS2 release (SLUS-21261) behind fn_801E1EB8 of
     * GameSystem.cpp (0x2CC9A0). */
    static TPauseManager *Instance() {
        return s_instance;
    }

    /* Disable ends the pause and keeps the pads from opening the menu; Enable lets them open it
     * again (names of both inferred). The manager's own constructor calls the copy of Disable at
     * 0x801E4094. The other files, which do not see the bodies of fn_801E2F28 and fn_801E2EDC, have
     * its three steps in place.
     *
     * Matching workaround: Enable is inferred, because no release has a copy. At six places,
     * SavePoint::OnCancel (USA (GUPE8P) 0x8011764C) and StageManager::UnkSlot1 (0x801786E8) among
     * them, Instance stays a call in front of the store of the state. The compiler leaves it there
     * when the whole statement is one inline call, as with Disable. Revisit when a release with a
     * copy turns up. */
    void Disable() {
        fn_801E2F28();
        fn_801E2EDC();
        m_status.state = PAUSE_STATE_DISABLED;
    }
    void Enable() {
        m_status.state = PAUSE_STATE_READY;
    }

    /* The methods below have placeholder names. That they are members is shown by the North
     * American Xbox release, which passes the manager in ecx (to fn_801E3EC4 at 0x5A1E0 and
     * fn_801E2F88 at 0x5A990, for example). The descriptions come from their bodies. */

    /* Creates the manager under task root 0 unless it exists. */
    static void fn_801E3F24();
    /* Ends PAUSE_STATE_SUSPENDED: clears g_gameState.isPaused, makes the menu ready, asks for
     * the tasks to resume, lets the play go on (CurrentStage::SetStopped) and requests
     * StageAction::Play. */
    void fn_801E2E30();
    /* Goes from PAUSE_STATE_DISABLED to PAUSE_STATE_SUSPENDED: sets g_gameState.isPaused, asks
     * for the tasks to pause, stops the play (CurrentStage::SetStopped) and requests
     * StageAction::Pause. */
    void fn_801E2E88();
    /* Asks for the tasks to resume, clears g_gameState.isPaused, lets the streams go on
     * (AudioManager::ReleaseADX) and clears g_gameState.currentStage.isDeathDisabled. */
    void fn_801E2EDC();
    /* Clears byte 0x180A of UnkManager_8003A840 and, when field_0x4C is set, plays sound 0xE001
     * through AudioManager::Play and clears field_0x4C. */
    void fn_801E2F28();
    /* Opens the pause menu: sets or clears field_0x3D, sets the two selections, calls fn_801FABE4,
     * sets the task system's flag, g_gameState.isPaused, g_gameState.currentStage.isDeathDisabled
     * and byte 0x180A of UnkManager_8003A840, starts the sound timer, pauses the streams
     * (AudioManager::PauseADX), sets field_0x4C and requests StageAction::Pause. */
    void fn_801E2F88();
    /* Asks for the tasks to resume and goes to PAUSE_STATE_STEP when fn_8040D4AC returns an object
     * for index 0 of fn_80177D1C's keyboard manager and that object's halfword at 0x2 is 0x47. */
    void fn_801E30C4();
    /* Asks SaveMessageManager::PollMessage about id 0x14 for the pad in field_0x50. For the answer
     * 2 it stores 2 in the word at 0x10 of UnkManager_80074470, requests StageAction::Save (after
     * copying a word into UnkObject_800BB74C) when g_gameState.sequence.isHardMode is set and
     * StageAction::End otherwise, and returns 1; it returns 2 for the answer 1 and 0 otherwise. */
    int fn_801E3120();
    /* Asks SaveMessageManager::PollMessage about id 0x13 for the pad in field_0x50: requests
     * StageAction::Restart and returns 1 for the answer 2, returns 2 for the answer 1 and 0
     * otherwise. */
    int fn_801E31E8();
    /* True when field_0x4D is set and bit 0x10 of the word at 0x8 of the first pad's element is
     * set. */
    bool fn_801E3260();
    /* Unless g_gameState.sequence.isHardMode is set, reads field_0x48 of the stage record
     * FindRecord returns for -1; when that field is positive, calls fn_801FABE4 and then passes the
     * field and the selected mission icon to UnkManager_80109D64::EntryMessage. */
    void fn_801E32C4();
    /* Acts on the selected pause text entry (the second selection word): returns 1 for entry 0 and
     * 3 for entry 1; for entry 2 it does what fn_801E3120 does for the answer 2 and returns 4;
     * other values return 1. */
    int fn_801E333C() const;
    /* One frame of the pause menu for the pad of the state: moves the selections and returns 0 to
     * stay, 2 to open the story route, or fn_801E333C's result (1, 3 or 4) for a confirmed
     * entry. */
    int fn_801E3404();
    /* Returns -1 unless the running stage action is StageAction::Play, no action is requested,
     * fn_80044E10 returns STATE_CLEAR and the menu is not disabled. Then it returns 0 when
     * field_0x4D is set and bit 0x400 of the first pad's word at 0x8 is set, 1 when
     * g_gameState.currentStage.isTwoPlayer and field_0x4D are set and that bit of the second pad's
     * word is set, otherwise field_0x54 when it is not negative, or -1. */
    int fn_801E3A28();
    /* Under the same conditions as fn_801E3A28's first checks, stores in field_0x54 1 when pad
     * equals the second pad's index (word 1 of UnkObject_80051734's field_0x11C) and 0
     * otherwise. */
    void fn_801E3B40(u32 pad);
    /* Does what m_request asks for (TaskManager::Pause or Resume) and clears it. */
    void fn_801E3EC4();

    /* 0x30 */ UnkPauseStatus_800BADE8 m_status;
    /* While it is set, Update skips the state machine and the per-frame resets after it; the
     * constructor clears it and nothing in this file sets it. */
    /* 0x3C */ u8 field_0x3C;
    /* fn_801E2F88 sets it when g_gameState.currentStage.isTwoPlayer is clear and fn_8016EF84
     * returns a positive value for the address of the word at 0x20 of entry 0 of
     * UnkManager_80079808, and clears it otherwise. While it is clear, fn_801E3404 skips entry 1 of
     * the pause text, and folderPause hides the "restart" node of the pause text and places the
     * "resume" and "quit" nodes for two entries. */
    /* 0x3D */ u8 field_0x3D;
    /* fn_801E2F88 clears it; Update plays sound 0xE000 and sets it once field_0x40 has counted down
     * to 0 or less. */
    /* 0x3E */ u8 field_0x3E;
    /* The time left before that sound: fn_801E2F88 stores 0.2 and Update subtracts dt while
     * field_0x3E is clear. */
    /* 0x40 */ float field_0x40;
    /* The constructor stores 0 and -1 in these halfwords; nothing in this file reads them. */
    /* 0x44 */ u16 field_0x44;
    /* 0x46 */ s16 field_0x46;
    /* 0x48 */ Request m_request;
    /* fn_801E2F88 sets it; fn_801E2F28 plays sound 0xE001 when it is set and clears it. */
    /* 0x4C */ u8 field_0x4C;
    /* The constructor sets it. When its projects are loaded and the object exists, TGiPause's
     * update sets it to 0 when the update of its folderPause or its folderStoryRoute returns true,
     * otherwise to 1; without loaded projects the update only sets the task's finished flag and
     * leaves it unchanged. fn_801E3404, fn_801E3A28 and fn_801E3260 read input only while it is
     * set. */
    /* 0x4D */ u8 field_0x4D;
    /* The pad index (an element index of UnkObject_80051734) of the menu: Update copies word 0 or
     * 1 of that object's field_0x11C here while the menu is open. */
    /* 0x50 */ u32 field_0x50;
    /* fn_801E3B40 stores 1 or 0 here; fn_801E3A28 returns it when it is not negative, and Update
     * stores -1 at the end of each frame it runs the state machine. */
    /* 0x54 */ s32 field_0x54;

    static TPauseManager *s_instance;
};
CHECK_SIZEOF(TPauseManager, 0x58);

#endif
