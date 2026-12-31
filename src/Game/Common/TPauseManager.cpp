/* TPauseManager (class name from RTTI): the task that opens and runs the pause menu. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Common/TPauseManager.h"
#include "Game/Mission/Mission.h"
#include "Game/System/Singleton.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/GameState/GameState.h"
#include "Game/Mission/MissionManager.h"
#include "Game/System/Fade.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"
#include "Game/Sound/AudioManager.h"
#include "Game/System/LandManager.h"
#include "Game/Peripheral/PadButtonSet.h"
#include "Game/Peripheral/KeyboardManager.h"
#include "Game/Common/MessageManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;
using Sonicteam::System::Peripheral::KeyboardEntry;
using Sonicteam::System::Peripheral::PadState;
using SonicteamUSA::System::Fade::FadeManager;

/* The class name that the constructor stores in m_name (name inferred). */
static const char *s_name = "TPauseManager";

/* While it is set, PAUSE_STATE_DISABLED calls StartSuspension and PAUSE_STATE_SUSPENDED calls
 * EndSuspension. Update clears it at the end of each frame it runs the state machine, and nothing
 * sets it (name inferred). */
static bool s_toggleSuspension;

TPauseManager *TPauseManager::s_instance;

/* The file has Min, Max and Clamp of its own (0x801E40D0 to 0x801E4133 in USA (GUPE8P)). With
 * the shared ones of MinMax.h the linker would have kept an earlier file's copy of Max
 * (0x80088094). The PS2 release (SLUS-21261) has separate ones for this file too, at 0x2D09E0.
 * They are templates, because GC/2.7 would expand an ordinary Min into Clamp. The names and the
 * unnamed namespace are inferred. */
namespace {

template <typename T> const T &Min(const T &a, const T &b) {
    return a < b ? a : b;
}

template <typename T> const T &Max(const T &a, const T &b) {
    return a < b ? b : a;
}

template <typename T> const T &Clamp(const T &value, const T &low, const T &high) {
    return Min(Max(value, low), high);
}

} // namespace

TPauseManager::TPauseManager(Task *parent)
    : Task(parent), m_isBlocked(false), m_canRestart(true), m_isOpenSoundPlayed(true),
      m_openSoundTimer(0.0f), m_request(REQUEST_NONE), m_isMenuOpen(false), m_isInputEnabled(true),
      m_requestedPad(-1) {
    m_name = s_name;
    SetUpdateWhilePaused();
    Disable();
}

TPauseManager::~TPauseManager() {}

/* The parent is fetched only when the allocation succeeds; when it fails, the null result is
 * stored and the next call tries again. */
void TPauseManager::Create() {
    if (!s_instance) {
        s_instance = new TPauseManager(TaskManager::Instance()->GetTaskRoot(TaskRoot::System));
    }
}

void TPauseManager::ApplyRequest() {
    switch (m_request) {
    case REQUEST_PAUSE:
        TaskManager::Instance()->Pause();
        break;
    case REQUEST_RESUME:
        TaskManager::Instance()->Resume();
        break;
    }
    m_request = REQUEST_NONE;
}

void TPauseManager::Update(float dt) {
    if (!m_isOpenSoundPlayed) {
        m_openSoundTimer -= dt;
        if (m_openSoundTimer <= 0.0f) {
            AudioManager::Instance()->Play(SE_SY00_WINOPEN, 0, 0);
            m_isOpenSoundPlayed = true;
        }
    }

    if (m_isBlocked) {
        return;
    }

    PauseState state = m_status.state;
    switch (state) {
    case PAUSE_STATE_READY: {
        /* GetPausePad returns 0 or 1 here, or m_requestedPad; the clamp keeps the state one of the
         * menu's two. */
        int pad = GetPausePad();
        if (pad >= 0) {
            pad = Clamp(pad, 0, 1);
            StartPause();
            m_status.state = static_cast<PauseState>(PAUSE_STATE_MENU_PAD_1 + pad);
            m_status.selections.entry = PAUSE_ENTRY_RESUME;
        }
        break;
    }
    case PAUSE_STATE_CLOSING:
        if (!IsButtonSetHeld(BUTTON_SET_DECIDE, m_menuPad)) {
            EndPause();
            m_status.state = PAUSE_STATE_READY;
            StageActionManager::Instance()->ChangeEntry(StageAction::Play, true);
        }
        break;
    case PAUSE_STATE_DISABLED:
        if (s_toggleSuspension) {
            StartSuspension();
        }
        break;
    case PAUSE_STATE_MENU_PAD_1:
    case PAUSE_STATE_MENU_PAD_2:
        if (state != PAUSE_STATE_MENU_PAD_1) {
            m_menuPad = GamePeripheralSingleton::Instance()->m_userPads[1];
        } else {
            m_menuPad = GamePeripheralSingleton::Instance()->m_userPads[0];
        }
        switch (UpdateMenu()) {
        case MENU_RESULT_RESUME:
            CloseMenu();
            m_status.state = PAUSE_STATE_CLOSING;
            break;
        case MENU_RESULT_STORY_ROUTE:
            m_status.state = PAUSE_STATE_STORY_ROUTE;
            break;
        case MENU_RESULT_RESTART:
            CloseMenu();
            EndPause();
            StageActionManager::Instance()->ChangeEntry(StageAction::Restart, true);
            m_status.state = PAUSE_STATE_READY;
            break;
        case MENU_RESULT_QUIT:
            /* ExecuteEntry has already requested the action. */
            break;
        }
        break;
    case PAUSE_STATE_STORY_ROUTE:
        if (UpdateStoryRoute()) {
            m_status.state = PAUSE_STATE_MENU_PAD_1;
        }
        break;
    case PAUSE_STATE_CONFIRM_RESTART:
        switch (ConfirmRestart()) {
        case CONFIRM_RESULT_YES:
            CloseMenu();
            EndPause();
            m_status.state = PAUSE_STATE_READY;
            break;
        case CONFIRM_RESULT_NO: {
            GamePeripheral *peripheral = GamePeripheralSingleton::Instance();
            if (m_menuPad == peripheral->m_userPads[1]) {
                m_status.state = PAUSE_STATE_MENU_PAD_2;
            } else {
                m_status.state = PAUSE_STATE_MENU_PAD_1;
            }
            break;
        }
        }
        break;
    case PAUSE_STATE_CONFIRM_QUIT:
        switch (ConfirmQuit()) {
        case CONFIRM_RESULT_YES:
            CloseMenu();
            EndPause();
            m_status.state = PAUSE_STATE_READY;
            break;
        case CONFIRM_RESULT_NO: {
            GamePeripheral *peripheral = GamePeripheralSingleton::Instance();
            if (m_menuPad == peripheral->m_userPads[1]) {
                m_status.state = PAUSE_STATE_MENU_PAD_2;
            } else {
                m_status.state = PAUSE_STATE_MENU_PAD_1;
            }
            break;
        }
        }
        break;
    case PAUSE_STATE_SUSPENDED:
        if (s_toggleSuspension) {
            EndSuspension();
        } else {
            CheckStepKey();
        }
        break;
    case PAUSE_STATE_STEP:
        m_request = REQUEST_PAUSE;
        m_status.state = PAUSE_STATE_SUSPENDED;
        break;
    }

    s_toggleSuspension = false;
    m_requestedPad = -1;
}

void TPauseManager::RequestPause(u32 pad) {
    if (StageActionManager::Instance()->m_actionId == StageAction::Play &&
        StageActionManager::Instance()->m_entry == StageAction::None &&
        GetFadeState() == FadeManager::STATE_CLEAR && m_status.state != PAUSE_STATE_DISABLED) {
        m_requestedPad = GamePeripheralSingleton::Instance()->m_userPads[1] == pad ? 1 : 0;
    }
}

int TPauseManager::GetPausePad() {
    if (StageActionManager::Instance()->m_actionId != StageAction::Play) {
        return -1;
    }
    if (StageActionManager::Instance()->m_entry != StageAction::None) {
        return -1;
    }
    if (GetFadeState() != FadeManager::STATE_CLEAR) {
        return -1;
    }
    if (m_status.state == PAUSE_STATE_DISABLED) {
        return -1;
    }

    /* Both m_userPads words must be 0 to 5: they index m_states unchecked at 0x801E3AB4 and
     * 0x801E3B00 (USA). */
    u32 pad = GamePeripheralSingleton::Instance()->m_userPads[0];
    if (m_isInputEnabled) {
        if (GamePeripheralSingleton::Instance()->IsPressed(pad, PadState::BUTTON_START)) {
            return 0;
        }
    }
    if (g_gameState.currentStage.isTwoPlayer) {
        pad = GamePeripheralSingleton::Instance()->m_userPads[1];
        if (m_isInputEnabled) {
            if (GamePeripheralSingleton::Instance()->IsPressed(pad, PadState::BUTTON_START)) {
                return 1;
            }
        }
    }

    if (m_requestedPad >= 0) {
        return m_requestedPad;
    }
    return -1;
}

TPauseManager::MenuResult TPauseManager::UpdateMenu() {
    if (!m_isInputEnabled ||
        !Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->IsHidden() ||
        StageActionManager::Instance()->m_actionId == StageAction::Save) {
        return MENU_RESULT_NONE;
    }

    /* The selected mission must be 0 to 2: the one before it (raised to 0 only when negative) and
     * the one after it (lowered to 2 only when above it) index the record's missions unchecked at
     * 0x801E36BC and 0x801E378C (USA). This record and those of the later FindRecord calls are used
     * without a null test (first at 0x801E36BC, 0x801E378C, 0x801E3944, 0x801E3814, 0x801E382C and
     * 0x801E38D4). GamePeripheral::m_userPads must be 0 to 5: it indexes m_states unchecked (first
     * at 0x801E3490). */
    const StageInfo *record = StageInfoTable::Instance()->FindRecord(-1);
    u32 pad;
    if (m_status.state != PAUSE_STATE_MENU_PAD_1) {
        pad = GamePeripheralSingleton::Instance()->m_userPads[1];
    } else {
        pad = GamePeripheralSingleton::Instance()->m_userPads[0];
    }

    if (GamePeripheralSingleton::Instance()->IsPressed(pad, PadState::DIRECTION_DOWN)) {
        m_status.selections.entry++;
        if (!m_canRestart && m_status.selections.entry == PAUSE_ENTRY_RESTART) {
            m_status.selections.entry = PAUSE_ENTRY_QUIT;
            AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, 0);
        } else if (m_status.selections.entry >= PAUSE_ENTRY_COUNT) {
            m_status.selections.entry = PAUSE_ENTRY_QUIT;
        } else {
            AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, 0);
        }
    } else if (GamePeripheralSingleton::Instance()->IsPressed(pad, PadState::DIRECTION_UP)) {
        m_status.selections.entry--;
        if (!m_canRestart && m_status.selections.entry == PAUSE_ENTRY_RESTART) {
            m_status.selections.entry = PAUSE_ENTRY_RESUME;
            AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, 0);
        } else if (m_status.selections.entry < PAUSE_ENTRY_RESUME) {
            m_status.selections.entry = PAUSE_ENTRY_RESUME;
        } else {
            AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, 0);
        }
    } else if (GamePeripheralSingleton::Instance()->IsPressed(pad, PadState::DIRECTION_LEFT)) {
        int selection = m_status.selections.mission;
        int next = selection - 1;
        if (next < Mission::Type::Dark) {
            next = Mission::Type::Dark;
        }
        if (record->missions[next].missionId == -1) {
            next--;
            if (next < Mission::Type::Dark) {
                next = Mission::Type::Dark;
            }
            if (record->missions[next].missionId == -1) {
                next = selection;
            }
        }
        if (next != selection) {
            m_status.selections.mission = next;
            m_status.selections.entry = PAUSE_ENTRY_RESUME;
            ShowMissionMessage();
        }
    } else if (GamePeripheralSingleton::Instance()->IsPressed(pad, PadState::DIRECTION_RIGHT)) {
        int selection = m_status.selections.mission;
        int next = selection + 1;
        if (next >= Mission::Type::Count) {
            next = Mission::Type::Hero;
        }
        if (record->missions[next].missionId == -1) {
            next++;
            if (next >= Mission::Type::Count) {
                next = Mission::Type::Hero;
            }
            if (record->missions[next].missionId == -1) {
                next = selection;
            }
        }
        if (next != selection) {
            m_status.selections.mission = next;
            m_status.selections.entry = PAUSE_ENTRY_RESUME;
            ShowMissionMessage();
        }
    }

    if (g_gameState.sequence.mode == StageSequence::Manager::MODE_STORY &&
        !g_gameState.currentStage.isBoss && !g_gameState.sequence.isHardMode &&
        (StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_LAST_STORY) == 0 &&
        (StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_TWO_PLAYER) == 0 &&
        GamePeripheralSingleton::Instance()->IsPressed(pad, PadState::BUTTON_Y)) {
        switch (g_gameState.buildSettings.rom) {
        case ROM_E3_MEDIA:
        case ROM_E3_TITLE:
        case ROM_TGS:
            break;
        default:
            return MENU_RESULT_STORY_ROUTE;
        }
    } else if (IsButtonSetPressed(BUTTON_SET_START, pad)) {
        return ExecuteEntry();
    } else if (IsButtonSetPressed(BUTTON_SET_DECIDE, pad)) {
        if (m_status.selections.entry == PAUSE_ENTRY_RESUME) {
            if (g_gameState.currentStage.isBoss ||
                (StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_LAST_STORY) !=
                    0) {
                return ExecuteEntry();
            }

            Mission::Type::Id selection =
                static_cast<Mission::Type::Id>(m_status.selections.mission);
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(selection).lock();
            if (selection == Mission::Type::Normal && record->missions[selection].missionId == -1) {
                AudioManager::Instance()->Play(SE_SY05_CANT, 0, 0);
            } else if (selection != Mission::Type::Normal && mission && !mission->IsInProgress()) {
                AudioManager::Instance()->Play(SE_SY05_CANT, 0, 0);
            } else {
                MissionManager::Instance()->SelectMission(
                    static_cast<Mission::Type::Id>(m_status.selections.mission));
                AudioManager::Instance()->Play(SE_SY03_OK, 0, 0);
                return ExecuteEntry();
            }
        } else {
            return ExecuteEntry();
        }
    }
    return MENU_RESULT_NONE;
}

TPauseManager::MenuResult TPauseManager::ExecuteEntry() const {
    switch (m_status.selections.entry) {
    case PAUSE_ENTRY_RESUME:
        return MENU_RESULT_RESUME;
    case PAUSE_ENTRY_RESTART:
        return MENU_RESULT_RESTART;
    case PAUSE_ENTRY_QUIT: {
        StageActionManager *stage = StageActionManager::Instance();
        stage->m_endMode = StageBase::EndMode::Exit;
        if (g_gameState.sequence.isHardMode) {
            SaveData *save = SaveData::Instance();
            save->m_current.game.progress.hardModeLives =
                StageStatus::Instance()->GetPlayer(0)->m_lives.m_count;
            StageActionManager::Instance()->ChangeEntry(StageAction::Save, true);
        } else {
            StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
        }
        return MENU_RESULT_QUIT;
    }
    }
    return MENU_RESULT_RESUME;
}

void TPauseManager::ShowMissionMessage() {
    if (!g_gameState.sequence.isHardMode) {
        /* The record is used without a null test (0x801E32FC, USA). */
        const StageInfo *record = StageInfoTable::Instance()->FindRecord(-1);
        if (record->missionMessage > 0) {
            MessageManager::Instance()->Clear();
            MessageManager::Instance()->EntryMessage(record->missionMessage,
                                                     m_status.selections.mission, 0, 0);
        }
    }
}

bool TPauseManager::UpdateStoryRoute() {
    /* m_userPads[0] must be 0 to 5: it indexes m_states unchecked at 0x801E3294 (USA). */
    u32 pad = GamePeripheralSingleton::Instance()->m_userPads[0];
    if (m_isInputEnabled) {
        if (GamePeripheralSingleton::Instance()->IsPressed(pad, PadState::BUTTON_Y)) {
            return true;
        }
    }
    return false;
}

TPauseManager::ConfirmResult TPauseManager::ConfirmRestart() {
    switch (
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->PollMessage(
            SAVE_MSG_SAVE_UNFORMATTED, m_menuPad, 0)) {
    case ANSWER_2:
        StageActionManager::Instance()->ChangeEntry(StageAction::Restart, true);
        return CONFIRM_RESULT_YES;
    case ANSWER_1:
        return CONFIRM_RESULT_NO;
    }
    return CONFIRM_RESULT_NONE;
}

TPauseManager::ConfirmResult TPauseManager::ConfirmQuit() {
    switch (
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->PollMessage(
            SAVE_MSG_LOAD_DATA_CORRUPT, m_menuPad, 0)) {
    case ANSWER_2: {
        StageActionManager *stage = StageActionManager::Instance();
        stage->m_endMode = StageBase::EndMode::Exit;
        if (g_gameState.sequence.isHardMode) {
            SaveData *save = SaveData::Instance();
            save->m_current.game.progress.hardModeLives =
                StageStatus::Instance()->GetPlayer(0)->m_lives.m_count;
            StageActionManager::Instance()->ChangeEntry(StageAction::Save, true);
        } else {
            StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
        }
        return CONFIRM_RESULT_YES;
    }
    case ANSWER_1:
        return CONFIRM_RESULT_NO;
    }
    return CONFIRM_RESULT_NONE;
}

void TPauseManager::CheckStepKey() {
    KeyboardEntry *entry = GetKeyboardManager()->GetEntry(0);
    if (entry) {
        switch (entry->m_pressedKey) {
        case 0x47: /* Scroll Lock (USB HID usage id) */
            m_request = REQUEST_RESUME;
            m_status.state = PAUSE_STATE_STEP;
            break;
        }
    }
}

void TPauseManager::StartPause() {
    if (!g_gameState.currentStage.isTwoPlayer &&
        StageStatus::Instance()->GetPlayer(0)->m_lives.Get() > 0) {
        m_canRestart = true;
    } else {
        m_canRestart = false;
    }

    m_status.selections.entry = PAUSE_ENTRY_RESUME;
    m_status.selections.mission = MissionManager::Instance()->m_selected;
    MessageManager::Instance()->Clear();

    /* Moves the selection off the icon of a mission that the stage does not have. The record is
     * used without a null test, and the selection from MissionManager must be 0 to 2: it indexes
     * the record's missions unchecked at 0x801E3014 (USA). */
    const StageInfo *record = StageInfoTable::Instance()->FindRecord(-1);
    int selection = m_status.selections.mission;
    if (record->missions[selection].missionId == -1) {
        switch (selection) {
        case Mission::Type::Dark:
        case Mission::Type::Normal:
            m_status.selections.mission = selection + 1;
            break;
        default:
            m_status.selections.mission--;
            break;
        }
    }

    TaskManager::Instance()->Pause();
    g_gameState.isPaused = true;
    LandManager *landManager = LandManager::Instance();
    landManager->field_0x180A = true;
    m_isOpenSoundPlayed = false;
    m_openSoundTimer = 0.2f;
    AudioManager::Instance()->PauseADX();
    m_isMenuOpen = true;
    StageActionManager::Instance()->ChangeEntry(StageAction::Pause, true);
    g_gameState.currentStage.isDeathDisabled = true;
}

void TPauseManager::CloseMenu() {
    LandManager *landManager = LandManager::Instance();
    landManager->field_0x180A = false;
    if (m_isMenuOpen) {
        AudioManager::Instance()->Play(SE_SY01_WINCLOSE, 0, 0);
        m_isMenuOpen = false;
    }
}

void TPauseManager::EndPause() {
    m_request = REQUEST_RESUME;
    g_gameState.isPaused = false;
    AudioManager::Instance()->ReleaseADX();
    g_gameState.currentStage.isDeathDisabled = false;
}

void TPauseManager::StartSuspension() {
    g_gameState.isPaused = true;
    m_status.state = PAUSE_STATE_SUSPENDED;
    m_request = REQUEST_PAUSE;
    g_gameState.currentStage.SetStopped(true);
    StageActionManager::Instance()->ChangeEntry(StageAction::Pause, true);
}

void TPauseManager::EndSuspension() {
    g_gameState.isPaused = false;
    m_status.state = PAUSE_STATE_READY;
    m_request = REQUEST_RESUME;
    g_gameState.currentStage.SetStopped(false);
    StageActionManager::Instance()->ChangeEntry(StageAction::Play, true);
}
