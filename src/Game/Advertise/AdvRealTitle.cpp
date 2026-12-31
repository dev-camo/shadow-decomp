/* AdvReal::Title::Phase (file name inferred from the namespace/class name): the title screen with
 * its main menu, the one player menu and the hard mode menu. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Advertise/AdvRealTitle.h"
#include "Game/Advertise/AdvCsdEffect.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/System/Singleton.h"
#include "Game/Stage/StageManager.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/System/TCsdSystem.h"
#include "Game/Event/TPjsSceneTour.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Advertise/MenuSettings.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Common/SaveData.h"
#include "Game/Common/SystemModeManager.h"
#include "Game/Advertise/CsdProjectCache.h"
#include "Game/Advertise/AdvModeManager.h"
#include "Game/SaveCycle/SaveCycleController.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Advertise/MenuInput.h"
#include "Game/Advertise/fn_802C8308.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

using Chao::CSD::CNode;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;
using Sonicteam::System::Peripheral::PadEntry;
using Sonicteam::System::Peripheral::SAMPLE_STATUS_DISCONNECTED;
using SonicteamUSA::System::Fade::FadeManager;

namespace AdvReal {
namespace Title {

/* The indices of TitleValues::subMenu (names inferred). */
enum { kOnePlayer, kHard };

/* The menu selections (struct and member names inferred). */
struct TitleValues {
    /* 0x0 */ int field_0x0; /* never changed by this file */
    /* 0x4 */ int menu;      /* the selected item of the main menu (s_menuItems) */
    /* The selected items of the submenus: [kOnePlayer] of the one player menu (s_onePlayerItems)
     * and [kHard] of the hard mode menu (s_hardItems). An array: the original copies these two
     * words together (USA 0x802BD7F0). */
    /* 0x8 */ int subMenu[2];
};
CHECK_SIZEOF(TitleValues, 0x10);

static MenuSettings<TitleValues> s_settings;
CHECK_SIZEOF(MenuSettings<TitleValues>, 0x28);

class Phase::phaseImpl {
  public:
    /* Menu state (names inferred from the per-state update functions; one byte in the PS2 release
     * (SLUS-21261) at 0x59AC18, 0x59AC24 and 0x59AC5C). */
    enum State {
        STATE_WAIT = 0,
        STATE_LOAD = 1,
        STATE_TITLE = 2,
        STATE_MAIN_MENU = 3,
        STATE_ONE_PLAYER = 4,
        STATE_HARD_MODE = 5,
        STATE_LOGO = 6,
        STATE_START_HARD = 7,
        STATE_CHECK_BATTLE = 8,
        STATE_RETURN_TITLE = 9,
        STATE_FAILED = 10
    };

    /* Sub-step within the current state (names inferred; one byte at offset 2 in the PS2 release
     * (SLUS-21261) at 0x59AC2C and 0x59AC34). */
    enum Step { STEP_0 = 0, STEP_1 = 1, STEP_2 = 2, STEP_3 = 3, STEP_4 = 4 };

    phaseImpl();
    ~phaseImpl();
    bool Update();
    bool Draw();
    void ChangeState(State state, bool restart);
    void ApplyNextState();
    void UpdateWait();
    void UpdateLoad();
    void UpdateTitle();
    void UpdateStartHard();
    void UpdateMainMenu();
    void UpdateOnePlayer();
    void UpdateHardMode();
    void UpdateLogo();
    void UpdateCheckBattle();
    void StartHardMode(bool resume);
    bool LoadProject();
    void StartScenes();
    void RefreshHardModeNodes();
    bool HasTwoPads();

    /* 0x00 */ State m_state;
    /* 0x04 */ State m_nextState; /* the state ApplyNextState enters (name inferred) */
    /* 0x08 */ Step m_step;
    /* 0x0C */ Chao::CSD::CProject *m_project;
    /* 0x10 */ TPjsSceneTourList m_tours;
    /* 0x1C */ bool m_busy;       /* the last result of m_tours.Update (name inferred) */
    /* 0x1D */ bool m_restart;    /* ApplyNextState's restart argument (name inferred) */
    /* 0x1E */ bool m_hardMode;   /* the one player menu offers "1P_Hard" (name inferred) */
    /* 0x1F */ bool m_hardResume; /* the hard mode menu offers "Hard_Resume" (name inferred) */
    /* Set by StartHardMode; the destructor then stops the music (name inferred). */
    /* 0x20 */ bool m_stageStarted;
    /* 0x24 */ boost::shared_ptr<AdvCsdEffect> m_effect;
    /* 0x2C */ bool m_loaded; /* set once UpdateLoad has loaded the project (name inferred) */
                              /* Only deleted here, by the destructor (never set by this file). */
    /* 0x30 */ SaveCycle::CycleController *field_0x30;
    /* The seconds until the first title after the start of the game takes a button (see
     * GameState::isFirstTitle; name inferred). */
    /* 0x34 */ float m_firstTitleDelay;
};
CHECK_SIZEOF(Phase::phaseImpl, 0x38);

static const char *s_projectName = "csdFiles/honban";

/* Scene indices into s_sceneNames (names from the CSD scene strings). */
enum Scene { SCENE_TITLE = 0, SCENE_MENU = 1, SCENE_COUNT = 2 };

/* Main menu item indices into s_menuItems (names from the CSD motion strings). */
enum MainMenuItem { MAIN_1P = 0, MAIN_2P = 1, MAIN_OPTIONS = 2, MAIN_COUNT = 3 };

/* One-player submenu item indices into s_onePlayerItems (names from the CSD motion strings). */
enum OnePlayerItem {
    ONE_PLAYER_STORY = 0,
    ONE_PLAYER_SELECT = 1,
    ONE_PLAYER_HARD = 2,
    ONE_PLAYER_COUNT = 3
};

/* Hard mode submenu item indices into s_hardItems (names from the CSD motion strings). */
enum HardModeItem { HARD_ITEM_NEW = 0, HARD_ITEM_RESUME = 1, HARD_ITEM_COUNT = 2 };

/* The scenes of the project. */
static const char *const s_sceneNames[SCENE_COUNT] = {"Title", "Menu"};

/* The node animations of the items of the main, one player and hard mode menus. */
static const char *s_menuItems[MAIN_COUNT] = {"Menu_1P", "Menu_2P", "Menu_Options"};
static const char *s_onePlayerItems[ONE_PLAYER_COUNT] = {"1P_Story", "1P_Selct", "1P_Hard"};
static const char *s_hardItems[HARD_ITEM_COUNT] = {"Hard_new", "Hard_Resume"};

Phase::phaseImpl::phaseImpl()
    : m_state(STATE_WAIT), m_loaded(false), field_0x30(NULL), m_firstTitleDelay(4.2f) {
    FadeManagerSingleton::Instance()->SetAlpha(1.0f);
}

Phase::phaseImpl::~phaseImpl() {
    if (field_0x30) {
        delete field_0x30;
        field_0x30 = NULL;
    }
    if (m_stageStarted) {
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_NONE);
    }
}

/* Runs the step of the state, then updates the scenes and the effect; returns true. STATE_WAIT
 * returns before the update. Unchecked contract: m_effect must exist. When the project fails to
 * load, UpdateLoad enters STATE_FAILED without creating m_effect (LoadProject returns false
 * first), and the m_effect call at the end of that same step goes through an empty pointer. No
 * state handles STATE_FAILED afterwards; this is the shipped control flow. */
bool Phase::phaseImpl::Update() {
    switch (m_state) {
    case STATE_WAIT:
        UpdateWait();
        return true;
    case STATE_LOAD:
        UpdateLoad();
        break;
    case STATE_TITLE:
        UpdateTitle();
        break;
    case STATE_MAIN_MENU:
        UpdateMainMenu();
        break;
    case STATE_ONE_PLAYER:
        UpdateOnePlayer();
        break;
    case STATE_HARD_MODE:
        UpdateHardMode();
        break;
    case STATE_LOGO:
        UpdateLogo();
        break;
    case STATE_START_HARD:
        UpdateStartHard();
        break;
    case STATE_CHECK_BATTLE:
        UpdateCheckBattle();
        break;
    case STATE_RETURN_TITLE:
        ChangeState(STATE_TITLE, true);
        break;
    }
    m_busy = m_tours.Update();
    m_effect->Update();
    return true;
}

/* Enters state at step 0 when restart is true, otherwise at step 1, and asks for a redraw (name
 * inferred). */
void Phase::phaseImpl::ChangeState(State state, bool restart) {
    m_state = state;
    if (restart) {
        m_step = STEP_0;
    } else {
        m_step = STEP_1;
    }
    s_settings.RequestRedraw();
}

/* Enters m_nextState (see ChangeState; name inferred). */
void Phase::phaseImpl::ApplyNextState() {
    ChangeState(m_nextState, m_restart);
}

/* Waits for SaveMessageManager::IsHidden before loading (STATE_LOAD; name inferred). */
void Phase::phaseImpl::UpdateWait() {
    if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->IsHidden()) {
        m_state = STATE_LOAD;
    }
}

/* Loads the project and opens the menu it returns to, or fails (STATE_FAILED; name inferred). */
void Phase::phaseImpl::UpdateLoad() {
    if (LoadProject()) {
        StartScenes();
        FadeIn(TRUE, 0.0f);
        m_loaded = true;
    } else {
        ChangeState(STATE_FAILED, true);
    }
}

/* Runs the title (STATE_TITLE; name inferred): opens it (step 0). While the scenes play (m_busy),
 * start closes the title to the main menu (STATE_MAIN_MENU), but while g_gameState.isFirstTitle is
 * set only after m_firstTitleDelay seconds; once they have ended, goes to STATE_LOGO (step 1).
 * Step 2 enters m_nextState once the scenes have ended. */
void Phase::phaseImpl::UpdateTitle() {
    switch (m_step) {
    case STEP_0:
        m_tours.Stop();
        m_tours.GetTour(s_sceneNames[SCENE_TITLE])
            ->AddMotion("TitleOpen", TPjsSceneTour::REPEAT_ONCE);
        m_tours.SetVisible(s_sceneNames[SCENE_TITLE], true);
        m_tours.SetVisible(s_sceneNames[SCENE_MENU], false);
        m_step = STEP_1;
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_TITLE);
        break;
    case STEP_1:
        if (m_busy) {
            if (g_gameState.isFirstTitle) {
                m_firstTitleDelay -= g_gameState.frameTime.character.time;
                if (m_firstTitleDelay > 0.0f) {
                    break;
                }
                g_gameState.isFirstTitle = false;
            }
            if (IsMenuButtonPressed(MENU_BUTTON_START, 4)) {
                m_tours.GetTour(s_sceneNames[SCENE_TITLE])
                    ->AddMotion("TitleClose", TPjsSceneTour::REPEAT_ONCE);
                m_tours.GetTour(s_sceneNames[SCENE_TITLE])->StartNextMotion();
                m_nextState = STATE_MAIN_MENU;
                m_restart = true;
                m_step = STEP_2;
                AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
            }
        } else {
            m_nextState = STATE_LOGO;
            m_restart = true;
            m_step = STEP_2;
        }
        break;
    case STEP_2:
        if (!m_busy) {
            ApplyNextState();
        }
        break;
    }
}

/* Fades out, then stops the music and requests MODE_NONE (STATE_START_HARD; name inferred). */
void Phase::phaseImpl::UpdateStartHard() {
    FadeOut(FALSE, TRUE, 1.0f);
    if (GetFadeState() == FadeManager::STATE_COVERED) {
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_NONE);
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_NONE);
    }
}

/* Runs the main menu (STATE_MAIN_MENU; name inferred): opens it (step 0). Once
 * SaveMessageManager::IsHidden allows it, browses the items with up and down, chooses with decide
 * and goes back to the title (STATE_TITLE) with cancel; choosing "Menu_2P" when HasTwoPads is
 * false shows SAVE_MSG_CONNECT_CONTROLLER_2 instead (step 1). Step 2 goes to the one player menu
 * (STATE_ONE_PLAYER), to MODE_BATTLE_MODE or to MODE_OPTION; step 3 waits for the message to be
 * answered with 2. */
void Phase::phaseImpl::UpdateMainMenu() {
    TitleValues &current = s_settings.Get();
    switch (m_step) {
    case STEP_0:
        m_tours.Stop();
        m_tours.GetTour(s_sceneNames[SCENE_MENU])
            ->AddMotion("MenuOpen", TPjsSceneTour::REPEAT_ONCE);
        m_tours.SetVisible(s_sceneNames[SCENE_TITLE], false);
        m_tours.SetVisible(s_sceneNames[SCENE_MENU], true);
        m_step = STEP_1;
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_MENU);
        break;
    case STEP_1:
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->IsHidden()) {
            if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 4)) {
                if (current.menu == MAIN_2P && !HasTwoPads()) {
                    m_step = STEP_3;
                    AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, NULL);
                } else {
                    m_step = STEP_2;
                    AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
                }
            } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4)) {
                ChangeState(STATE_TITLE, true);
                AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, NULL);
            } else if (IsMenuButtonPressed(MENU_BUTTON_UP, 4)) {
                if (current.menu > MAIN_1P) {
                    current.menu--;
                    AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
                }
            } else if (IsMenuButtonPressed(MENU_BUTTON_DOWN, 4)) {
                if (current.menu < MAIN_OPTIONS) {
                    current.menu++;
                    AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
                }
            }
        }
        if (s_settings.IsChanged()) {
            m_tours.GetTour(s_sceneNames[SCENE_MENU])
                ->AddMotion(s_menuItems[current.menu], TPjsSceneTour::REPEAT_ONCE);
            m_tours.SetVisible(s_sceneNames[SCENE_TITLE], false);
            m_tours.SetVisible(s_sceneNames[SCENE_MENU], true);
            s_settings.Commit();
        }
        break;
    case STEP_2:
        switch (current.menu) {
        case MAIN_1P:
            ChangeState(STATE_ONE_PLAYER, true);
            break;
        case MAIN_2P:
            s_settings.m_returnState = m_state;
            Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
                AdvModeManager::MODE_BATTLE_MODE);
            break;
        case MAIN_OPTIONS:
            s_settings.m_returnState = m_state;
            Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
                AdvModeManager::MODE_OPTION);
            break;
        }
        break;
    case STEP_3:
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->PollMessage(SAVE_MSG_CONNECT_CONTROLLER_2, 0, 0) == ANSWER_2) {
            m_step = STEP_1;
        }
        break;
    }
}

/* Runs the one player menu (STATE_ONE_PLAYER; name inferred): opens it (step 0); browses the items
 * with up and down ("1P_Hard" only when m_hardMode is set), chooses with decide and closes to the
 * main menu with cancel (step 1); step 4 goes to MODE_STORY_MODE or MODE_SELECT_MODE, or to the
 * hard mode menu (STATE_HARD_MODE); step 2 enters m_nextState once the scenes are idle. */
void Phase::phaseImpl::UpdateOnePlayer() {
    TitleValues &current = s_settings.Get();
    int hardItems = m_hardMode ? 1 : 0; /* the number of items after "1P_Selct" */
    switch (m_step) {
    case STEP_0:
        m_tours.Stop();
        m_tours.GetTour(s_sceneNames[SCENE_MENU])->AddMotion("1POpen", TPjsSceneTour::REPEAT_ONCE);
        m_tours.SetVisible(s_sceneNames[SCENE_TITLE], false);
        m_tours.SetVisible(s_sceneNames[SCENE_MENU], true);
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_MENU);
        m_step = STEP_1;
        break;
    case STEP_1:
        if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 4)) {
            m_step = STEP_4;
            AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
        } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4)) {
            m_tours.GetTour(s_sceneNames[SCENE_MENU])
                ->AddMotion("1PClose", TPjsSceneTour::REPEAT_ONCE);
            m_nextState = STATE_MAIN_MENU;
            m_restart = false;
            m_step = STEP_2;
            AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, NULL);
        } else if (IsMenuButtonPressed(MENU_BUTTON_UP, 4)) {
            if (current.subMenu[kOnePlayer] > ONE_PLAYER_STORY) {
                current.subMenu[kOnePlayer]--;
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_DOWN, 4)) {
            if (current.subMenu[kOnePlayer] < hardItems + ONE_PLAYER_SELECT) {
                current.subMenu[kOnePlayer]++;
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
            }
        }
        if (s_settings.IsChanged()) {
            m_tours.GetTour(s_sceneNames[SCENE_MENU])
                ->AddMotion(s_onePlayerItems[current.subMenu[kOnePlayer]],
                            TPjsSceneTour::REPEAT_ONCE);
            m_tours.SetVisible(s_sceneNames[SCENE_TITLE], false);
            m_tours.SetVisible(s_sceneNames[SCENE_MENU], true);
            s_settings.Commit();
        }
        break;
    case STEP_4:
        switch (current.subMenu[kOnePlayer]) {
        case ONE_PLAYER_STORY:
            Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
                AdvModeManager::MODE_STORY_MODE);
            s_settings.m_returnState = m_state;
            break;
        case ONE_PLAYER_SELECT:
            Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
                AdvModeManager::MODE_SELECT_MODE);
            s_settings.m_returnState = m_state;
            break;
        case ONE_PLAYER_HARD:
            m_nextState = STATE_HARD_MODE;
            m_restart = true;
            break;
        }
        m_step = STEP_2;
        break;
    case STEP_2:
        if (!m_busy) {
            ApplyNextState();
        }
        break;
    }
}

/* Runs the hard mode menu (STATE_HARD_MODE; name inferred): opens it (step 0); browses "Hard_new"
 * and "Hard_Resume" (only when m_hardResume is set) with up and down, starts the hard mode stage
 * sequence with decide and closes to the one player menu with cancel (step 1); step 2 enters
 * m_nextState once the scenes are idle. */
void Phase::phaseImpl::UpdateHardMode() {
    TitleValues &current = s_settings.Get();
    switch (m_step) {
    case STEP_0:
        m_tours.Stop();
        m_tours.GetTour(s_sceneNames[SCENE_MENU])
            ->AddMotion("HardOpen", TPjsSceneTour::REPEAT_ONCE);
        m_tours.SetVisible(s_sceneNames[SCENE_TITLE], false);
        m_tours.SetVisible(s_sceneNames[SCENE_MENU], true);
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_MENU);
        m_step = STEP_1;
        break;
    case STEP_1:
        if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 4)) {
            s_settings.m_returnState = m_state;
            AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
            StartHardMode(current.subMenu[kHard] != HARD_ITEM_NEW);
            m_nextState = STATE_START_HARD;
            m_restart = false;
            m_step = STEP_2;
            GamePeripheralSingleton::Instance()->SetUserPad(GetLastDecidePad());
        } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4)) {
            m_tours.GetTour(s_sceneNames[SCENE_MENU])
                ->AddMotion("HardClose", TPjsSceneTour::REPEAT_ONCE);
            m_nextState = STATE_ONE_PLAYER;
            m_restart = false;
            m_step = STEP_2;
            AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, NULL);
        } else if (IsMenuButtonPressed(MENU_BUTTON_UP, 4)) {
            if (current.subMenu[kHard] > HARD_ITEM_NEW) {
                current.subMenu[kHard]--;
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_DOWN, 4) && m_hardResume) {
            if (current.subMenu[kHard] < HARD_ITEM_RESUME) {
                current.subMenu[kHard]++;
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
            }
        }
        if (s_settings.IsChanged()) {
            m_tours.GetTour(s_sceneNames[SCENE_MENU])
                ->AddMotion(s_hardItems[current.subMenu[kHard]], TPjsSceneTour::REPEAT_ONCE);
            m_tours.SetVisible(s_sceneNames[SCENE_TITLE], false);
            m_tours.SetVisible(s_sceneNames[SCENE_MENU], true);
            s_settings.Commit();
        }
        break;
    case STEP_2:
        if (!m_busy) {
            ApplyNextState();
        }
        break;
    }
}

/* Requests MODE_LOGO (STATE_LOGO; name inferred). */
void Phase::phaseImpl::UpdateLogo() {
    Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
        AdvModeManager::MODE_LOGO);
}

/* STATE_CHECK_BATTLE (name inferred): at steps 0 and 1, goes to step 2 when HasTwoPads allows it,
 * otherwise shows SAVE_MSG_CONNECT_CONTROLLER_2; at step 2, requests MODE_BATTLE_MODE. */
void Phase::phaseImpl::UpdateCheckBattle() {
    switch (m_step) {
    case STEP_0:
    case STEP_1:
        /* The original compares the result with 1 (USA 0x802BD49C). */
        if (HasTwoPads() == true) {
            m_step = STEP_2;
        } else {
            Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->RequestMessage(SAVE_MSG_CONNECT_CONTROLLER_2, 0, 0);
        }
        break;
    case STEP_2:
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_BATTLE_MODE);
        break;
    }
}

/* Draws the effect and the scenes once the project is loaded and has a texture list; returns
 * false until then. */
bool Phase::phaseImpl::Draw() {
    if (m_loaded) {
        if (!Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Contains(
                m_project)) {
            return false;
        }
        if (m_project->GetTexList() == g_nullTexList) {
            return false;
        }
        m_effect->Draw(m_project->GetTexList());
        m_tours.Draw(m_project->GetTexList());
    }
    return true;
}

/* Starts the hard mode stage sequence (MODE_HARD; name inferred): g_stageSequenceArgs.m_hardStart
 * gets HARD_RESUME to resume and HARD_NEW to start a new game. */
void Phase::phaseImpl::StartHardMode(bool resume) {
    SystemModeManager::Instance()->SetNextMode(SystemModeManager::MODE_STAGESEQUENCE);
    StageSequence::Manager::SetNextMode(StageSequence::Manager::MODE_HARD);
    if (resume) {
        g_stageSequenceArgs.m_hardStart = StageSequenceArgs::HARD_RESUME;
    } else {
        g_stageSequenceArgs.m_hardStart = StageSequenceArgs::HARD_NEW;
    }
    g_gameState.sequence.Reset();
    Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
    m_stageStarted = true;
}

/* Loads the project, registers its two scenes and creates the effect; false when the project is
 * not loaded (name inferred). */
bool Phase::phaseImpl::LoadProject() {
    m_project =
        Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Load(s_projectName);
    if (m_project) {
        RCPtr<CSceneList> scenes = m_project->CreateScenes(0);
        m_tours.AddScenes(scenes, s_sceneNames, SCENE_COUNT);
        m_effect = boost::shared_ptr<AdvCsdEffect>(new AdvCsdEffect(scenes));
        return true;
    }
    return false;
}

/* Opens the menu the title returns to (the return state, otherwise the title) and greys out the
 * select and back buttons when UsesJapaneseButtons says so (name inferred). */
void Phase::phaseImpl::StartScenes() {
    m_tours.Stop();
    if (s_settings.m_returnState > 0) {
        ChangeState(static_cast<State>(s_settings.m_returnState), true);
    } else {
        ChangeState(STATE_TITLE, true);
    }
    s_settings.m_returnState = -1;
    RefreshHardModeNodes();
    if (UsesJapaneseButtons()) {
        RCPtr<CNode> node;
        node = m_tours.GetTour(s_sceneNames[SCENE_MENU])->GetScene()->GetNode("select_button");
        node->SetPattern(3);
        node = m_tours.GetTour(s_sceneNames[SCENE_MENU])->GetScene()->GetNode("back_button");
        node->SetPattern(3);
    }
}

/* Clears m_stageStarted (name inferred). Shows "hardmode" in the one player menu when hard mode is
 * unlocked, otherwise hides it and moves a selection past "1P_Selct" back to the first item. Shows
 * "resume" in the hard mode menu and selects "Hard_Resume" when a hard mode game has been saved
 * (StoryProgress::hardModeClearedStageCount is not 0), otherwise hides it and selects
 * "Hard_new". */
void Phase::phaseImpl::RefreshHardModeNodes() {
    m_stageStarted = false;
    SaveData *save = SaveData::Instance();
    RCPtr<CNode> hardMode =
        m_tours.GetTour(s_sceneNames[SCENE_MENU])->GetScene()->GetNode("hardmode");
    if (save->m_current.game.isHardModeUnlocked) {
        m_hardMode = true;
        hardMode->SetHidden(0);
    } else {
        m_hardMode = false;
        hardMode->SetHidden(1);
        if (s_settings.Get().subMenu[kOnePlayer] > ONE_PLAYER_SELECT) {
            s_settings.Get().subMenu[kOnePlayer] = ONE_PLAYER_STORY;
        }
    }
    RCPtr<CNode> resume = m_tours.GetTour(s_sceneNames[SCENE_MENU])->GetScene()->GetNode("resume");
    if (save->m_current.game.progress.hardModeClearedStageCount == 0) {
        resume->SetHidden(1);
        s_settings.Get().subMenu[kHard] = HARD_ITEM_NEW;
        m_hardResume = false;
        if (s_settings.Get().subMenu[kHard] > HARD_ITEM_NEW) {
            s_settings.Get().subMenu[kHard] = HARD_ITEM_NEW;
        }
    } else {
        resume->SetHidden(0);
        s_settings.Get().subMenu[kHard] = HARD_ITEM_RESUME;
        m_hardResume = true;
    }
}

/* Returns whether both pad entries of m_entries of GamePeripheral are set and their status is not
 * SAMPLE_STATUS_DISCONNECTED (name inferred). */
bool Phase::phaseImpl::HasTwoPads() {
    unsigned int count = 0;
    for (unsigned int i = 0; i < 2; i++) {
        PadEntry *entry = GamePeripheralSingleton::Instance()->m_entries[i];
        if (entry && entry->status != SAMPLE_STATUS_DISCONNECTED) {
            count++;
        }
    }
    return count >= 2;
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

bool Phase::Draw() {
    return m_impl->Draw();
}

} // namespace Title
} // namespace AdvReal
