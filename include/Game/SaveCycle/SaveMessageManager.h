#ifndef GAME_SAVECYCLE_SAVEMESSAGEMANAGER_H
#define GAME_SAVECYCLE_SAVEMESSAGEMANAGER_H

#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class TMessageDisp;

/* The message that is shown and its state (class name inferred; constructor USA (GUPE8P)
 * 0x802E5B74); defined in SaveMessageManager.cpp. */
class SaveMessageState;

/* What PollMessage reports: nothing yet, or the answer that the message's table gives for the
 * chosen option (enum and enumerator names inferred; one byte in the PS2 release (SLUS-21261),
 * 0x60AA10). */
enum SaveMessageAnswer { ANSWER_NONE, ANSWER_1, ANSWER_2, ANSWER_3 };

/* Indices into SaveMessageManager's 0x4B-entry message table (enum and enumerator names inferred
 * from fonts/Save/Save_EN.fnt, Save_JP.fnt and callers; four-byte enumeration in the GameCube
 * builds, single-byte enumeration in the PS2 release (SLUS-21261), where RequestMessage masks id
 * with andi 0xff at 0x60B080 and 0x60B0D4, PollMessage masks id with andi 0xff at 0x60B100 and
 * 0x60B134, and SaveCycle::Save::phaseImpl::PollUnlockNotices loads WeaponUnlock::message[index]
 * as a byte at 0x6078DC from 12-byte rows at 0x7D26D0). SaveMessageState::m_requestedId and
 * m_currentId stay s32 (-1 and -2 when inactive; 4-byte lw/sw in SLUS-21261 at 0x60B0A0..0x60B160).
 * Only the 56 indices referenced by code are listed; the remaining 19 entries of s_entries are
 * unused in the GameCube builds. CHECK / SAVE / LOAD prefixes group phase-specific prompts (whose
 * Japanese cancel options distinguish "Start without saving/loading" in Check from "Continue
 * without saving" in Save and "Continue without loading" in Load). */
enum SaveMessageId {
    SAVE_MSG_SAVING = 0x00,
    SAVE_MSG_CHECK_NO_CARD = 0x01,
    SAVE_MSG_CHECK_WRONG_DEVICE = 0x02,
    SAVE_MSG_CREATE_DATA = 0x03,
    SAVE_MSG_CHECK_DAMAGED = 0x04,
    SAVE_MSG_CHECK_WRONG_ENCODING = 0x05,
    SAVE_MSG_CHECK_UNFORMATTED = 0x06,
    SAVE_MSG_SAVE_NO_CARD = 0x07,
    SAVE_MSG_CHECK_NO_SPACE = 0x08,
    SAVE_MSG_CHECK_CONFIRM_NO_SAVE = 0x09,
    SAVE_MSG_SAVE_WRONG_DEVICE = 0x0B,
    SAVE_MSG_LOAD_NO_DATA = 0x0D,
    SAVE_MSG_SAVE_DAMAGED = 0x0E,
    SAVE_MSG_SAVE_WRONG_ENCODING = 0x0F,
    SAVE_MSG_LOAD_WRONG_DEVICE = 0x10,
    SAVE_MSG_LOAD_NO_CARD = 0x11,
    SAVE_MSG_LOAD_DAMAGED = 0x12,
    SAVE_MSG_SAVE_UNFORMATTED = 0x13,  /* also polled by TPauseManager::ConfirmRestart */
    SAVE_MSG_LOAD_DATA_CORRUPT = 0x14, /* also polled by TPauseManager::ConfirmQuit */
    SAVE_MSG_SAVE_NO_SPACE = 0x15,
    SAVE_MSG_FORMATTING = 0x17,
    SAVE_MSG_UNLOCK_LAST_STORY = 0x18,
    SAVE_MSG_UNLOCK_EXPERT_MODE = 0x1A,
    SAVE_MSG_FORMAT_SUCCESS = 0x1E,
    /* Progress notice during SaveCycle::Save STATE_WAIT_WRITE (Japanese "Autosaving..."). */
    SAVE_MSG_AUTOSAVING = 0x20,
    SAVE_MSG_LOADING = 0x22,
    SAVE_MSG_CHECK_LOAD_FAILED = 0x24,
    SAVE_MSG_DATA_DELETED = 0x25,
    SAVE_MSG_DELETE_FAILED = 0x26,
    SAVE_MSG_SAVE_DATA_CORRUPT = 0x27,
    SAVE_MSG_AUTOSAVE_NOTICE = 0x28,
    SAVE_MSG_LOAD_UNFORMATTED = 0x29,
    SAVE_MSG_CONFIRM_FORMAT = 0x2A,
    SAVE_MSG_CHECK_DATA_CORRUPT = 0x2F,
    SAVE_MSG_DATA_CREATED = 0x30,
    SAVE_MSG_SAVE_OVERWRITE = 0x31,
    SAVE_MSG_LOAD_WRONG_ENCODING = 0x32,
    SAVE_MSG_DELETING = 0x33,
    SAVE_MSG_DELETE_FAILED_RETRY = 0x34,
    SAVE_MSG_SAVE_CONFIRM_NO_SAVE = 0x35,
    /* Special weapon unlock notices (SaveCycle::Save::phaseImpl::PollUnlockNotices). */
    SAVE_MSG_UNLOCK_SAMURAI_BLADE = 0x3A,
    SAVE_MSG_UNLOCK_SAMURAI_BLADE_LV2 = 0x3B,
    SAVE_MSG_UNLOCK_SATELLITE_LASER = 0x3C,
    SAVE_MSG_UNLOCK_SATELLITE_LASER_LV2 = 0x3D,
    SAVE_MSG_UNLOCK_VACUUM_EGG = 0x3E,
    SAVE_MSG_UNLOCK_VACUUM_EGG_LV2 = 0x3F,
    SAVE_MSG_UNLOCK_OMOCHAO_GUN = 0x40,
    SAVE_MSG_UNLOCK_OMOCHAO_GUN_LV2 = 0x41,
    SAVE_MSG_UNLOCK_HEAL_CANNON = 0x42,
    SAVE_MSG_UNLOCK_HEAL_CANNON_LV2 = 0x43,
    SAVE_MSG_UNLOCK_SHADOW_RIFLE = 0x44,
    /* Priority override range in RequestMessage (ports 1..4 in PS2 SLUS-21261 table entries
     * 0x45..0x48 at 0x85B644..0x85B6D3; in the GameCube builds all four entries use port 1 text
     * 0x1598 with OK and are unused). */
    SAVE_MSG_CONTROLLER_1_DISCONNECTED = 0x45,
    SAVE_MSG_CONTROLLER_2_DISCONNECTED = 0x46,
    SAVE_MSG_CONTROLLER_3_DISCONNECTED = 0x47,
    SAVE_MSG_CONTROLLER_4_DISCONNECTED = 0x48,
    SAVE_MSG_CONNECT_CONTROLLER_2 = 0x4A,
    SAVE_MSG_COUNT = 0x4B
};

/* Singleton that shows the messages of the save system, one at a time (class, method and file
 * names inferred; singleton accessor USA (GUPE8P) 0x80117514 in SavePoint.cpp). None of the
 * methods checks that m_state is set. A message is asked for by its id, an index into a table of
 * SAVE_MSG_COUNT (0x4B) entries that is not checked (the North American Xbox release asserts
 * 0 <= id < 0x4B at 0x2A5690), and has to be asked for in every frame in which it is to stay. All
 * nine methods take this in ecx in the North American Xbox release (0x2A5690..0x2A63F8). */
class SaveMessageManager {
  public:
    SaveMessageManager();
    ~SaveMessageManager();

    /* True while no message can be seen. */
    bool IsHidden();
    /* Takes the message away without a fade-out. NowLoading calls it when it shows the loading
     * screen. */
    void HideImmediate();
    /* Asks for a message. SAVE_MSG_CONTROLLER_1_DISCONNECTED through
     * SAVE_MSG_CONTROLLER_4_DISCONNECTED (0x45..0x48) are always taken, others only as long as
     * nothing has asked for the message that is shown in this frame. pad is the pad state that
     * answers the message; with isDelayed set the message appears only after 0.5 seconds. */
    void RequestMessage(SaveMessageId id, int pad, int isDelayed);
    /* Asks for a message as RequestMessage does and returns its answer: ANSWER_NONE while no option
     * is chosen, and ANSWER_2 at once for a message without options. */
    SaveMessageAnswer PollMessage(SaveMessageId id, int pad, int isDelayed);
    /* Takes the text window for the messages away. */
    void ClearMessageDisp();
    /* Sets the text window for the messages. */
    void SetMessageDisp(boost::weak_ptr<TMessageDisp> message);
    /* Creates the task that shows the messages (SaveCycle::MessageDrawTask), unless it exists. */
    void CreateDrawTask();
    /* Steps input and fade for the active message (called by SaveCycle::MessageDrawTask). */
    void Update();
    /* Draws the window and active message text (called by SaveCycle::MessageDrawTask). */
    void Draw();

    /* 0x0 */ SaveMessageState *m_state;
};
CHECK_SIZEOF(SaveMessageManager, 0x4);

#endif
