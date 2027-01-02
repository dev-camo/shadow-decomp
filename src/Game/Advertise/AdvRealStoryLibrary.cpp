/* AdvReal::StoryLibrary::Phase (file name inferred from the namespace/class name): the story
 * library of the title screen. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Advertise/AdvRealStoryLibrary.h"
#include "Game/Advertise/AdvCsdEffect.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/System/Singleton.h"
#include "Game/Stage/StageManager.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/System/CsdSystem.h"
#include "Game/Event/PjsSceneTour.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"
#include "Game/Common/SystemModeManager.h"
#include "Game/Advertise/AdvCsdProjectCache.h"
#include "Game/Advertise/AdvModeManager.h"
#include "Game/Advertise/AdvMessageManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"

#include "Game/Advertise/MenuInput.h"
#include "Game/Advertise/fn_802C8308.h"
#include "boost/shared_ptr.hpp"
#include <cstdio>
#include <dolphin/types.h>
#include "layout_check.h"

using Chao::CSD::CNode;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;
using SonicteamUSA::System::Fade::FadeManager;

namespace AdvReal {
namespace StoryLibrary {

class Phase::phaseImpl {
  public:
    /* Menu state (names inferred from the per-state update functions). */
    enum State {
        STATE_LOAD,
        STATE_MENU,
        STATE_LIBRARY,
        STATE_START,
        STATE_CLOSE,
        STATE_CONTINUE,
        STATE_FAILED
    };

    /* Sub-step within the current state (names inferred; one byte at offset 2 in the PS2 release
     * (SLUS-21261) at 0x5A0FE4 and 0x5A1010). */
    enum Step { STEP_0 = 0, STEP_1 = 1, STEP_2 = 2, STEP_3 = 3 };

    phaseImpl(int openLibrary);
    ~phaseImpl();
    bool Update();
    bool Draw();
    void UpdateLoad();
    void UpdateMenu();
    void UpdateLibrary();
    void UpdateStart();
    void UpdateClose();
    void UpdateContinue();
    void DrawEntries();
    void ShowContinueRoute();
    void UpdateMenuItems();
    void UpdatePageDisplay();
    void UpdatePageCount();
    void ShowEntryRoute();
    void ShowClearedRoutes();
    bool LoadProject();
    bool IsLastStoryUnlocked();
    bool HasLibraryEntries();
    bool HasStoryInProgress();
    void SetupLastStory();
    void SetupLibraryStory();
    void SetupNewStory();
    void StartScenes();

    /* 0x000 */ State m_state;
    /* Unused State slot matching AdvReal::Title::Phase::phaseImpl::m_nextState (one byte at 0x01
     * in the PS2 release (SLUS-21261), placing m_step at 0x02 at 0x5A0FE4 and sizeof at 0x114). */
    /* 0x004 */ State field_0x4;
    /* 0x008 */ Step m_step;
    /* 0x00C */ Chao::CSD::CProject *m_project;
    /* 0x010 */ TPjsSceneTourList m_tours;
    /* 0x01C */ bool m_busy;      /* the last result of m_tours.Update */
    /* 0x01D */ u8 m_openLibrary; /* the constructor's argument: open the library directly */
    /* 0x020 */ RCPtr<CNode> m_nodes[55];
    /* 0x0FC */ boost::shared_ptr<AdvCsdEffect> m_effect;
    /* 0x104 */ int m_item;       /* selected story menu item (name inferred) */
    /* 0x108 */ int m_entry;      /* selected entry, counted from 1 (name inferred) */
    /* 0x10C */ int m_page;       /* page of m_entry, counted from 1 (name inferred) */
    /* 0x110 */ int m_pageCount;  /* name inferred */
    /* 0x114 */ int m_entryCount; /* unlocked entries (name inferred) */
    /* 0x118 */ int m_moveDelay;  /* frames left before the next move (name inferred) */
};
CHECK_SIZEOF_GC(Phase::phaseImpl, 0x11C);
CHECK_SIZEOF_PS2(Phase::phaseImpl, 0x114);

static const char *s_projectName = "csdFiles/Story_Library";

/* Scene indices into s_sceneNames (names from the CSD scene strings). */
enum Scene {
    SCENE_BACKGROUND = 0,
    SCENE_STORY_ROUTE = 1,
    SCENE_SR_ICONS_BG = 2,
    SCENE_WINDOW = 3,
    SCENE_PAGE_NUMBER = 4,
    SCENE_WINDOW_LIB = 5,
    SCENE_BUTTONS = 6,
    SCENE_COUNT = 7
};

/* Story menu item indices into s_menuItems (names from the CSD node strings). */
enum MenuItem {
    ITEM_NEW = 0,
    ITEM_CONTINUE = 1,
    ITEM_LIBRARY = 2,
    ITEM_LAST_STORY = 3,
    ITEM_COUNT = 4
};

/* The scenes of the project. */
static const char *const s_sceneNames[SCENE_COUNT] = {
    "Background", "StoryRoute", "SRIconsBG", "Window", "PageNumber", "WindowLib", "Buttons"};

Phase::phaseImpl::phaseImpl(int openLibrary)
    : m_state(STATE_LOAD), m_openLibrary(openLibrary), m_item(ITEM_NEW), m_entry(0), m_page(0) {
    FadeIn(TRUE, 0.0f);
}

Phase::phaseImpl::~phaseImpl() {}

/* Runs the step of the state, then updates the scenes and the effect; always returns true.
 * Unchecked contract: m_effect must exist. When the project fails to load, UpdateLoad enters
 * STATE_FAILED without creating m_effect (LoadProject returns false first), and the m_effect call
 * at the end of that same step goes through an empty pointer. No state handles STATE_FAILED
 * afterwards; this is the shipped control flow. */
bool Phase::phaseImpl::Update() {
    switch (m_state) {
    case STATE_LOAD:
        UpdateLoad();
        break;
    case STATE_MENU:
        UpdateMenu();
        break;
    case STATE_LIBRARY:
        UpdateLibrary();
        break;
    case STATE_START:
        UpdateStart();
        break;
    case STATE_CLOSE:
        UpdateClose();
        break;
    case STATE_CONTINUE:
        UpdateContinue();
        break;
    }
    m_busy = m_tours.Update();
    m_effect->Update();
    return true;
}

/* Loads the project and opens the library (STATE_LIBRARY) when m_openLibrary is set, otherwise
 * the story menu (STATE_MENU, with AdvBgmSelector::BGM_MENU); fails to STATE_FAILED. */
void Phase::phaseImpl::UpdateLoad() {
    if (LoadProject()) {
        StartScenes();
        if (m_openLibrary) {
            m_state = STATE_LIBRARY;
            m_step = STEP_0;
        } else {
            m_state = STATE_MENU;
            m_step = STEP_0;
            Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
                AdvBgmSelector::BGM_MENU);
        }
    } else {
        m_state = STATE_FAILED;
        m_step = STEP_0;
    }
}

/* Runs the story menu (STATE_MENU): opens the window and the story route (step 0), waits for the
 * window and plays "Select" (step 1), then browses the items with up/down, skipping unavailable
 * ones, starts the chosen item with decide and closes with cancel (step 2); step 3 goes to
 * STATE_CLOSE. */
void Phase::phaseImpl::UpdateMenu() {
    switch (m_step) {
    case STEP_0:
        m_tours.GetTour(s_sceneNames[SCENE_WINDOW])->AddMotion("Open", TPjsSceneTour::REPEAT_ONCE);
        m_tours.SetVisible(s_sceneNames[SCENE_WINDOW], true);
        m_tours.GetTour(s_sceneNames[SCENE_BACKGROUND])
            ->AddMotion("StoryOpen", TPjsSceneTour::REPEAT_ONCE);
        m_tours.SetVisible(s_sceneNames[SCENE_BACKGROUND], true);
        m_tours.GetTour(s_sceneNames[SCENE_STORY_ROUTE])
            ->AddMotion("StoryOpen", TPjsSceneTour::REPEAT_ONCE);
        m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])
            ->AddMotion("StoryOpen", TPjsSceneTour::REPEAT_ONCE);
        m_tours.GetTour(s_sceneNames[SCENE_BUTTONS])
            ->AddMotion("DefaultAnim", TPjsSceneTour::REPEAT_ONCE);
        m_tours.SetVisible(s_sceneNames[SCENE_BUTTONS], true);
        if (HasStoryInProgress()) {
            m_item = ITEM_CONTINUE;
        }
        m_step = STEP_1;
        break;
    case STEP_1:
        if (m_tours.GetTour(s_sceneNames[SCENE_WINDOW])->IsFinished()) {
            m_tours.GetTour(s_sceneNames[SCENE_WINDOW])
                ->AddMotion("Select", TPjsSceneTour::REPEAT_LOOP);
            m_step = STEP_2;
        }
        break;
    case STEP_2:
        if (IsMenuButtonPressed(MENU_BUTTON_UP, 4) || IsMenuButtonPressed(MENU_BUTTON_DOWN, 4)) {
            int previous = m_item;
            int direction = 1;
            if (IsMenuButtonPressed(MENU_BUTTON_UP, 4)) {
                direction = -1;
            }
            while (direction != 0) {
                m_item += direction;
                if (m_item > ITEM_LAST_STORY) {
                    m_item = ITEM_NEW;
                } else if (m_item < ITEM_NEW) {
                    m_item = ITEM_LAST_STORY;
                }
                if (m_item == previous) {
                    break;
                }
                switch (m_item) {
                case ITEM_CONTINUE:
                    if (HasStoryInProgress()) {
                        direction = 0;
                    }
                    break;
                case ITEM_LIBRARY:
                    if (HasLibraryEntries()) {
                        direction = 0;
                    }
                    break;
                case ITEM_LAST_STORY:
                    if (IsLastStoryUnlocked()) {
                        direction = 0;
                    }
                    break;
                default:
                    direction = 0;
                    break;
                }
            }
            if (m_item != previous) {
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 4)) {
            switch (m_item) {
            case ITEM_NEW:
                SetupNewStory();
                m_state = STATE_START;
                m_step = STEP_0;
                AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
                GamePeripheralSingleton::Instance()->SetUserPad(0, GetLastDecidePad());
                break;
            case ITEM_CONTINUE:
                m_state = STATE_CONTINUE;
                m_step = STEP_0;
                AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
                GamePeripheralSingleton::Instance()->SetUserPad(0, GetLastDecidePad());
                break;
            case ITEM_LIBRARY:
                SetupLibraryStory();
                m_state = STATE_LIBRARY;
                m_step = STEP_0;
                AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
                break;
            case ITEM_LAST_STORY:
                SetupLastStory();
                m_state = STATE_START;
                m_step = STEP_0;
                AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
                GamePeripheralSingleton::Instance()->SetUserPad(0, GetLastDecidePad());
                break;
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4)) {
            m_step = STEP_3;
            AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, NULL);
        }
        break;
    case STEP_3:
        m_state = STATE_CLOSE;
        m_step = STEP_0;
        break;
    }
    UpdateMenuItems();
    ShowContinueRoute();
}

/* Runs the library (STATE_LIBRARY). Step 0 opens the library (from the story menu, or directly
 * when the constructor's flag is set, with AdvBgmSelector::BGM_LIBRARY), step 1 waits for the
 * window, step 2 browses the entries: decide starts the selected one, up and down move by one
 * entry and L and R by one page (with a two-frame delay after each move), cancel goes back to the
 * story menu; step 3 waits for the scenes and returns to STATE_MENU. The page display and the
 * route are redrawn every frame. */
void Phase::phaseImpl::UpdateLibrary() {
    UpdatePageCount();
    switch (m_step) {
    case STEP_0:
        if (m_openLibrary) {
            m_item = ITEM_LIBRARY;
            UpdateMenuItems();
            m_tours.GetTour(s_sceneNames[SCENE_BACKGROUND])
                ->AddMotion("LibraryOpen", TPjsSceneTour::REPEAT_ONCE);
            m_tours.SetVisible(s_sceneNames[SCENE_BACKGROUND], true);
            m_tours.GetTour(s_sceneNames[SCENE_BUTTONS])
                ->AddMotion("DefaultAnim", TPjsSceneTour::REPEAT_ONCE);
            m_tours.SetVisible(s_sceneNames[SCENE_BUTTONS], true);
            Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
                AdvBgmSelector::BGM_LIBRARY);
        } else {
            m_tours.GetTour(s_sceneNames[SCENE_BACKGROUND])
                ->AddMotion("LibraryOpen", TPjsSceneTour::REPEAT_ONCE);
            m_tours.GetTour(s_sceneNames[SCENE_WINDOW])
                ->AddMotion("Close", TPjsSceneTour::REPEAT_ONCE);
        }
        m_tours.GetTour(s_sceneNames[SCENE_WINDOW_LIB])
            ->AddMotion("Open", TPjsSceneTour::REPEAT_ONCE);
        m_tours.SetVisible(s_sceneNames[SCENE_WINDOW_LIB], true);
        m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])
            ->AddMotion("Open", TPjsSceneTour::REPEAT_ONCE);
        m_tours.SetVisible(s_sceneNames[SCENE_PAGE_NUMBER], true);
#ifndef PLATFORM_PS2
        /* The GameCube's buttons; the PS2 keeps the first pattern. */
        m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->GetScene()->GetNode("R2")->SetPattern(1);
        m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->GetScene()->GetNode("L1")->SetPattern(1);
#endif
        m_tours.GetTour(s_sceneNames[SCENE_STORY_ROUTE])
            ->AddMotion("LibraryOpen", TPjsSceneTour::REPEAT_ONCE);
        m_tours.SetVisible(s_sceneNames[SCENE_STORY_ROUTE], true);
        m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])
            ->AddMotion("LibraryOpen", TPjsSceneTour::REPEAT_ONCE);
        m_tours.SetVisible(s_sceneNames[SCENE_SR_ICONS_BG], true);
        m_openLibrary = 0;
        m_moveDelay = 0;
        m_step = STEP_1;
        break;
    case STEP_1:
        if (m_tours.GetTour(s_sceneNames[SCENE_WINDOW_LIB])->IsFinished()) {
            m_step = STEP_2;
        }
        break;
    case STEP_2:
        if (m_moveDelay != 0) {
            m_moveDelay--;
        } else if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 4)) {
            SetupLibraryStory();
            m_state = STATE_START;
            m_step = STEP_0;
            AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
            GamePeripheralSingleton::Instance()->SetUserPad(0, GetLastDecidePad());
        } else if (IsMenuButtonRepeated(MENU_BUTTON_UP, 4)) {
            if (m_entry > 1) {
                m_entry--;
                m_page = m_entry / 8 + (m_entry % 8 != 0 ? 1 : 0);
                m_moveDelay = 2;
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
            }
        } else if (IsMenuButtonRepeated(MENU_BUTTON_DOWN, 4)) {
            if (m_entry < m_entryCount) {
                m_entry++;
                m_page = m_entry / 8 + (m_entry % 8 != 0 ? 1 : 0);
                m_moveDelay = 2;
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
            }
        } else if (IsMenuButtonRepeated(MENU_BUTTON_L, 4)) {
            if (m_page > 1) {
                m_page--;
                m_entry -= 8;
                m_moveDelay = 2;
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
                m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->Stop();
                m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])
                    ->AddMotion("arrowL", TPjsSceneTour::REPEAT_ONCE);
            }
        } else if (IsMenuButtonRepeated(MENU_BUTTON_R, 4)) {
            if (m_page < m_pageCount) {
                m_page++;
                m_entry += 8;
                if (m_entry > m_entryCount) {
                    m_entry = m_entryCount;
                }
                m_moveDelay = 2;
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
                m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->Stop();
                m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])
                    ->AddMotion("arrowR", TPjsSceneTour::REPEAT_ONCE);
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4)) {
            m_tours.GetTour(s_sceneNames[SCENE_WINDOW_LIB])
                ->AddMotion("Close", TPjsSceneTour::REPEAT_ONCE);
            m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])
                ->AddMotion("Close", TPjsSceneTour::REPEAT_ONCE);
            m_tours.GetTour(s_sceneNames[SCENE_STORY_ROUTE])
                ->AddMotion("LibraryClose", TPjsSceneTour::REPEAT_ONCE);
            m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])
                ->AddMotion("LibraryClose", TPjsSceneTour::REPEAT_ONCE);
            m_tours.GetTour(s_sceneNames[SCENE_BACKGROUND])
                ->AddMotion("StoryOpen", TPjsSceneTour::REPEAT_ONCE);
            m_tours.GetTour(s_sceneNames[SCENE_WINDOW])
                ->AddMotion("Open", TPjsSceneTour::REPEAT_ONCE);
            m_tours.SetVisible(s_sceneNames[SCENE_WINDOW], true);
            m_step = STEP_3;
            AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, NULL);
        }
        break;
    case STEP_3:
        if (!m_busy) {
            m_tours.SetVisible(s_sceneNames[SCENE_WINDOW_LIB], false);
            m_tours.SetVisible(s_sceneNames[SCENE_PAGE_NUMBER], false);
            m_tours.SetVisible(s_sceneNames[SCENE_STORY_ROUTE], false);
            m_tours.SetVisible(s_sceneNames[SCENE_SR_ICONS_BG], false);
            m_tours.GetTour(s_sceneNames[SCENE_STORY_ROUTE])
                ->AddMotion("StoryOpen", TPjsSceneTour::REPEAT_ONCE);
            m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])
                ->AddMotion("StoryOpen", TPjsSceneTour::REPEAT_ONCE);
            m_tours.GetTour(s_sceneNames[SCENE_WINDOW])
                ->AddMotion("Select", TPjsSceneTour::REPEAT_LOOP);
            m_state = STATE_MENU;
            m_step = STEP_2;
        }
        break;
    }
    UpdatePageDisplay();
    ShowEntryRoute();
}

/* Fades out, then stops the music and requests MODE_NONE (STATE_START). */
void Phase::phaseImpl::UpdateStart() {
    switch (m_step) {
    case STEP_0:
        FadeOut(TRUE, TRUE, 1.0f);
        m_step = STEP_2;
        break;
    case STEP_2:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
                AdvBgmSelector::BGM_NONE);
            Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
                AdvModeManager::MODE_NONE);
        }
        break;
    }
}

/* Closes the window and the story route, then requests MODE_TITLE (STATE_CLOSE). */
void Phase::phaseImpl::UpdateClose() {
    switch (m_step) {
    case STEP_0:
        m_tours.GetTour(s_sceneNames[SCENE_WINDOW])->AddMotion("Close", TPjsSceneTour::REPEAT_ONCE);
        m_tours.GetTour(s_sceneNames[SCENE_BACKGROUND])
            ->AddMotion("StoryClose", TPjsSceneTour::REPEAT_ONCE);
        m_tours.GetTour(s_sceneNames[SCENE_STORY_ROUTE])
            ->AddMotion("StoryClose", TPjsSceneTour::REPEAT_ONCE);
        m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])
            ->AddMotion("StoryClose", TPjsSceneTour::REPEAT_ONCE);
        m_step = STEP_2;
        break;
    case STEP_2:
        if (!m_busy) {
            Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
                AdvModeManager::MODE_TITLE);
        }
        break;
    }
}

/* Fades out, then releases the cached projects and requests MODE_SYNOPSIS (STATE_CONTINUE). */
void Phase::phaseImpl::UpdateContinue() {
    switch (m_step) {
    case STEP_0:
        FadeOut(TRUE, TRUE, 1.0f);
        m_step = STEP_2;
        break;
    case STEP_2:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->ReleaseAll();
            Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
                AdvModeManager::MODE_SYNOPSIS);
        }
        break;
    }
}

/* Draws the effect and the scenes once the project is loaded and has a texture list, and the
 * entry list in STATE_LIBRARY at step 2; returns false until then. Requires the first Update
 * step to have written m_project, which is passed to Contains before anything checks it. */
bool Phase::phaseImpl::Draw() {
    if (Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Contains(
            m_project) == false) {
        return false;
    }
    if (m_project->GetTexList() == g_nullTexList) {
        return false;
    }
    m_effect->Draw(m_project->GetTexList());
    m_tours.Draw(m_project->GetTexList());
    switch (m_state) {
    case STATE_LIBRARY:
        switch (m_step) {
        case STEP_2:
            DrawEntries();
            break;
        }
        break;
    }
    return true;
}

/* Loads the project, registers its seven scenes and creates the effect; false when the project is
 * not loaded. */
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

/* Caches the 55 route line nodes of the story route and, when UsesJapaneseButtons is true (never),
 * sets pattern 3 on the select and exit buttons. */
void Phase::phaseImpl::StartScenes() {
    m_tours.Stop();
    const char *lines[55] = {
        "hsline10",    "hsline9",     "hsline8",     "hsline7",     "hsline6",     "hsline5",
        "hsline4",     "hsline3",     "hsline2",     "hsline1",     "line100-200", "line100-201",
        "line100-202", "line200-300", "line200-301", "line201-300", "line201-301", "line201-302",
        "line202-301", "line202-302", "line300-400", "line300-401", "line300-402", "line301-401",
        "line301-402", "line301-403", "line302-402", "line302-403", "line302-404", "line400-500",
        "line400-501", "line401-500", "line401-501", "line401-502", "line402-501", "line402-502",
        "line402-503", "line403-502", "line403-503", "line403-504", "line404-503", "line404-504",
        "line500-600", "line500-601", "line501-600", "line501-601", "line501-602", "line502-601",
        "line502-602", "line502-603", "line503-602", "line503-603", "line503-604", "line504-603",
        "line504-604"};
    for (int i = 0; i < 55; i++) {
        m_nodes[i] =
            m_tours.GetTour(s_sceneNames[SCENE_STORY_ROUTE])->GetScene()->GetNode(lines[i]);
    }
    if (UsesJapaneseButtons()) {
        RCPtr<CNode> node;
        node = m_tours.GetTour(s_sceneNames[SCENE_BUTTONS])->GetScene()->GetNode("select_btn");
        node->SetPattern(3);
        node = m_tours.GetTour(s_sceneNames[SCENE_BUTTONS])->GetScene()->GetNode("exit_btn");
        node->SetPattern(3);
    }
}

/* Prepares the story stage sequence for a new story (g_stageSequenceArgs.m_storyStart =
 * STORY_NEW, starting at stage 100) and resets the stage records. */
void Phase::phaseImpl::SetupNewStory() {
    SystemModeManager::Instance()->SetNextMode(SystemModeManager::MODE_STAGESEQUENCE);
    StageSequence::Manager::SetNextMode(StageSequence::MODE_STORY);
    g_stageSequenceArgs.m_storyStart = StageSequenceArgs::STORY_NEW;
    g_gameState.sequence.Reset();
    Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
}

/* Starts the library stage sequence (MODE_FLASHBACK) for the selected entry:
 * g_stageSequenceArgs.m_flashbackRouteId gets the index of entry m_entry of page m_page
 * (SaveData::ROUTE_COUNT when it is not found). */
void Phase::phaseImpl::SetupLibraryStory() {
    SystemModeManager::Instance()->SetNextMode(SystemModeManager::MODE_STAGESEQUENCE);
    StageSequence::Manager::SetNextMode(StageSequence::MODE_FLASHBACK);
    int count = 0;
    int page = 1;
    int row = 0;
    SaveData *save = SaveData::Instance();
    int i;
    for (i = 0; i < SaveData::ROUTE_COUNT; i++) {
        if (save->m_current.game.clearedRoutes.Test(i)) {
            row++;
            count++;
            if (row > 8) {
                row -= 8;
                page++;
            }
            if (page == m_page && count == m_entry) {
                break;
            }
        }
    }
    g_stageSequenceArgs.m_flashbackRouteId = i;
    g_gameState.sequence.Reset();
}

/* Prepares the story stage sequence for the last story (g_stageSequenceArgs.m_storyStart =
 * STORY_LAST, starting at stage 700) and resets the stage records. */
void Phase::phaseImpl::SetupLastStory() {
    SystemModeManager::Instance()->SetNextMode(SystemModeManager::MODE_STAGESEQUENCE);
    StageSequence::Manager::SetNextMode(StageSequence::MODE_STORY);
    g_stageSequenceArgs.m_storyStart = StageSequenceArgs::STORY_LAST;
    g_gameState.sequence.Reset();
    Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
}

/* Returns whether a story is in progress in the save data (StoryProgress::clearedStageCount is not
 * 0). */
bool Phase::phaseImpl::HasStoryInProgress() {
    return SaveData::Instance()->m_current.game.progress.clearedStageCount != 0;
}

/* Returns whether any library entry is unlocked. */
bool Phase::phaseImpl::HasLibraryEntries() {
    return SaveData::Instance()->m_current.game.clearedRoutes.Any();
}

/* Returns whether the last story is unlocked (GAME_DATA::isLastStoryUnlocked, set by
 * StageSequencePlayStory once ten endings have been reached); the story menu shows "laststory" only
 * when it is set. */
bool Phase::phaseImpl::IsLastStoryUnlocked() {
    return SaveData::Instance()->m_current.game.isLastStoryUnlocked;
}

/* The items of the story menu, in the scene "Window". */
static const char *s_menuItems[ITEM_COUNT] = {"new", "continue", "library", "laststory"};

static u32 s_disabled = 0x555555FF;
static u32 s_unselected = 0x990000FF;
static u32 s_tint = 0xFFFFFFFF;

/* Colours the four story menu items: unavailable ones grey (no story in progress for
 * "continue", nothing unlocked for "library"), the others red except the selected one; shows
 * "laststory" only when IsLastStoryUnlocked is set, and tints the items other than the selected
 * one at step 2. */
void Phase::phaseImpl::UpdateMenuItems() {
    for (int item = ITEM_NEW; item < ITEM_COUNT; item++) {
        RCPtr<CNode> node =
            m_tours.GetTour(s_sceneNames[SCENE_WINDOW])->GetScene()->GetNode(s_menuItems[item]);
        bool unavailable = false;
        switch (item) {
        case ITEM_CONTINUE:
            if (!HasStoryInProgress()) {
                unavailable = true;
            }
            break;
        case ITEM_LIBRARY:
            if (!HasLibraryEntries()) {
                unavailable = true;
            }
            break;
        case ITEM_LAST_STORY:
            if (IsLastStoryUnlocked()) {
                node->ClearHidden();
            } else {
                node->SetHidden(1);
            }
            break;
        }
        for (int corner = 0; corner < 4; corner++) {
            if (unavailable) {
                node->SetColor(corner, s_disabled);
            } else if (item != m_item) {
                node->SetColor(corner, s_unselected);
            } else {
                node->ClearColor(corner);
            }
        }
        if (item != m_item && m_step == STEP_2) {
            node->SetTint(s_tint);
        } else {
            node->ClearTint();
        }
    }
}

static u32 s_lineColor = 0x969696FF;
static u32 s_stageColor = 0x969696FF;
static u32 s_endingColor = 0x969696FF;
static u32 s_routeLineColor = 0xFFFFFFFF;
static u32 s_routeEndingColor = 0xFFFFFFFF;
static u32 s_clearedStageColor = 0xFFFFFFFF;
static u32 s_reachedEndingColor = 0xFFFFFFFF;

/* Resets the story route display to the save data: every line, stage icon and ending grey, then
 * the lines of each unlocked entry's route white, the stages that have been cleared white with
 * pattern 0, and the endings that have been reached with pattern 1. */
void Phase::phaseImpl::ShowClearedRoutes() {
    for (int line = 0; line < 55; line++) {
        for (int corner = 0; corner < 4; corner++) {
            if (m_nodes[line]) {
                m_nodes[line]->SetColor(corner, s_lineColor);
            }
        }
    }

    RCPtr<CNode> node;
    char name[16];
    int stage;
    for (stage = Stage::City1; stage < Stage::DoomsCore; stage++) {
        sprintf(name, "%04d",
                StageInfoTable::Instance()->GetRecord(static_cast<Stage::Id>(stage))->stageNumber);
        node = m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->GetScene()->GetNode(name);
        for (int corner = 0; corner < 4; corner++) {
            node->SetColor(corner, s_stageColor);
        }
        node->SetPattern(0);
    }
    for (int ending = 0; ending < SaveData::ENDING_COUNT; ending++) {
        sprintf(name, "%d", ending + 1);
        node = m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->GetScene()->GetNode(name);
        for (int corner = 0; corner < 4; corner++) {
            node->SetColor(corner, s_endingColor);
        }
        node->SetPattern(0);
    }

    SaveData *save = SaveData::Instance();
    /* The index in m_nodes of the line from the stage of step k (0 to 4) on branch a to the stage
     * of step k + 1 on branch b, or -1: lines[k][a][b]. */
    const int lines[5][5][5] = {
        {
            {10, 11, 12, -1, -1},
            {-1, -1, -1, -1, -1},
            {-1, -1, -1, -1, -1},
            {-1, -1, -1, -1, -1},
            {-1, -1, -1, -1, -1},
        },
        {
            {13, 14, -1, -1, -1},
            {15, 16, 17, -1, -1},
            {-1, 18, 19, -1, -1},
            {-1, -1, -1, -1, -1},
            {-1, -1, -1, -1, -1},
        },
        {
            {20, 21, 22, -1, -1},
            {-1, 23, 24, 25, -1},
            {-1, -1, 26, 27, 28},
            {-1, -1, -1, -1, -1},
            {-1, -1, -1, -1, -1},
        },
        {
            {29, 30, -1, -1, -1},
            {31, 32, 33, -1, -1},
            {-1, 34, 35, 36, -1},
            {-1, -1, 37, 38, 39},
            {-1, -1, -1, 40, 41},
        },
        {
            {42, 43, -1, -1, -1},
            {44, 45, 46, -1, -1},
            {-1, 47, 48, 49, -1},
            {-1, -1, 50, 51, 52},
            {-1, -1, -1, 53, 54},
        },
    };
    for (int i = 0; i < SaveData::ROUTE_COUNT; i++) {
        if (save->m_current.game.clearedRoutes.Test(i)) {
            s8 branches[SaveData::ROUTE_STEP_COUNT];
            SaveData::Instance()->GetRoute(branches, i);
            int corner;
            int step;
            for (step = 1; step < 6; step++) {
                for (corner = 0; corner < 4; corner++) {
                    m_nodes[lines[step - 1][branches[step - 1]][branches[step]]]->SetColor(
                        corner, s_routeLineColor);
                }
            }
            for (corner = 0; corner < 4; corner++) {
                m_nodes[9 - branches[SaveData::ROUTE_STEP_ENDING]]->SetColor(corner,
                                                                             s_routeEndingColor);
            }
        }
    }

    for (stage = Stage::City1; stage < Stage::DoomsCore; stage++) {
        if (save->m_current.game.stageRecords[stage].missions[Mission::Type::Dark].isCleared ||
            save->m_current.game.stageRecords[stage].missions[Mission::Type::Normal].isCleared ||
            save->m_current.game.stageRecords[stage].missions[Mission::Type::Hero].isCleared) {
            sprintf(
                name, "%04d",
                StageInfoTable::Instance()->GetRecord(static_cast<Stage::Id>(stage))->stageNumber);
            node = m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->GetScene()->GetNode(name);
            for (int corner = 0; corner < 4; corner++) {
                node->SetColor(corner, s_clearedStageColor);
            }
            node->SetPattern(0);
        }
    }
    for (int ending = 0; ending < SaveData::ENDING_COUNT; ending++) {
        if (save->m_current.game.reachedEndings.Test(ending)) {
            sprintf(name, "%d", ending + 1);
            node = m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->GetScene()->GetNode(name);
            for (int corner = 0; corner < 4; corner++) {
                node->SetColor(corner, s_reachedEndingColor);
            }
            node->SetPattern(1);
        }
    }
}

/* Shows the story route scenes when "continue" (m_item == ITEM_CONTINUE) is selected and marks
 * the stages of the story in progress on them (pattern 1); hides them otherwise. */
void Phase::phaseImpl::ShowContinueRoute() {
    if (m_item == ITEM_CONTINUE) {
        m_tours.SetVisible(s_sceneNames[SCENE_STORY_ROUTE], true);
        m_tours.SetVisible(s_sceneNames[SCENE_SR_ICONS_BG], true);
    } else {
        m_tours.SetVisible(s_sceneNames[SCENE_STORY_ROUTE], false);
        m_tours.SetVisible(s_sceneNames[SCENE_SR_ICONS_BG], false);
        return;
    }
    ShowClearedRoutes();
    Stage::Id stage;
    int index = 0;
    SaveData *save = SaveData::Instance();
    RCPtr<CNode> node;
    while (index <= save->m_current.game.progress.clearedStageCount) {
        stage = save->m_current.game.progress.route[index];
        char name[8];
        sprintf(name, "%04d", StageInfoTable::Instance()->GetRecord(stage)->stageNumber);
        node = m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->GetScene()->GetNode(name);
        if (node) {
            node->SetPattern(1);
        }
        index++;
    }
}

/* Shows the route of the selected entry on the route icons: the six stages (pattern 1) and the
 * ending (pattern 2). */
void Phase::phaseImpl::ShowEntryRoute() {
    ShowClearedRoutes();
    int count = 0;
    SaveData *save = SaveData::Instance();
    for (int i = 0; i < SaveData::ROUTE_COUNT; i++) {
        if (save->m_current.game.clearedRoutes.Test(i)) {
            count++;
            if (count == m_entry) {
                char name[12];
                s8 branches[SaveData::ROUTE_STEP_COUNT];
                SaveData::Instance()->GetRoute(branches, i);
                RCPtr<CNode> node;
                for (int step = 0; step < 6; step++) {
                    sprintf(name, "%04d", (step + 1) * 100 + branches[step]);
                    node =
                        m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->GetScene()->GetNode(name);
                    node->SetPattern(1);
                }
                sprintf(name, "%d", branches[SaveData::ROUTE_STEP_ENDING] + 1);
                node = m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->GetScene()->GetNode(name);
                node->SetPattern(2);
                break;
            }
        }
    }
}

/* Counts the unlocked entries and pages and clamps the selection to them. */
void Phase::phaseImpl::UpdatePageCount() {
    SaveData *save = SaveData::Instance();
    m_entryCount = 0;
    for (int i = 0; i < SaveData::ROUTE_COUNT; i++) {
        if (save->m_current.game.clearedRoutes.Test(i)) {
            m_entryCount++;
        }
    }
    m_pageCount = m_entryCount / 8;
    if (m_entryCount % 8 != 0) {
        m_pageCount++;
    }
    if (m_entry > m_entryCount) {
        m_entry = m_entryCount;
    }
    if (m_entry < 1) {
        m_entry = 1;
    }
    m_page = m_entry / 8;
    if (m_entry % 8 != 0) {
        m_page++;
    }
}

static u32 s_onlyPageLeft = 0x924649FF;
static u32 s_onlyPageRight = 0x924649FF;
static u32 s_firstPageLeft = 0x924649FF;
static u32 s_firstPageRight = 0xFFFFFFFF;
static u32 s_lastPageLeft = 0xFFFFFFFF;
static u32 s_lastPageRight = 0x924649FF;
static u32 s_middlePageLeft = 0xFFFFFFFF;
static u32 s_middlePageRight = 0xFFFFFFFF;

/* Shows the page number and the page count (two digits each) and colours the page arrows: an arrow
 * with no page in its direction is dimmed. */
void Phase::phaseImpl::UpdatePageDisplay() {
    RCPtr<CNode> digit;
    digit = m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->GetScene()->GetNode("number_ll");
    digit->SetPattern(m_page / 10);
    digit = m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->GetScene()->GetNode("number_lr");
    digit->SetPattern(m_page % 10);
    digit = m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->GetScene()->GetNode("number_rl");
    digit->SetPattern(m_pageCount / 10);
    digit = m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->GetScene()->GetNode("number_rr");
    digit->SetPattern(m_pageCount % 10);

    RCPtr<CNode> right;
    RCPtr<CNode> left;
    left = m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->GetScene()->GetNode("arrow_left");
    right = m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->GetScene()->GetNode("arrow_right");
    if (left && right) {
        int pageCount = m_pageCount;
        if (pageCount == 1) {
            for (int corner = 0; corner < 4; corner++) {
                left->SetColor(corner, s_onlyPageLeft);
            }
            for (int corner = 0; corner < 4; corner++) {
                right->SetColor(corner, s_onlyPageRight);
            }
        } else if (m_page == 1) {
            for (int corner = 0; corner < 4; corner++) {
                left->SetColor(corner, s_firstPageLeft);
            }
            for (int corner = 0; corner < 4; corner++) {
                right->SetColor(corner, s_firstPageRight);
            }
        } else if (m_page == pageCount) {
            for (int corner = 0; corner < 4; corner++) {
                left->SetColor(corner, s_lastPageLeft);
            }
            for (int corner = 0; corner < 4; corner++) {
                right->SetColor(corner, s_lastPageRight);
            }
        } else {
            for (int corner = 0; corner < 4; corner++) {
                left->SetColor(corner, s_middlePageLeft);
            }
            for (int corner = 0; corner < 4; corner++) {
                right->SetColor(corner, s_middlePageRight);
            }
        }
    }
}

/* The text positions of the eight entries of a page (x, y). */
struct Position {
    float x;
    float y;
};

/* Draws the titles of the unlocked entries (bits of GAME_DATA::clearedRoutes, text ids from 0x138F)
 * on page m_page, eight to a page, the selected entry (m_entry, counted from 1) at full alpha and
 * the others dimmed. */
void Phase::phaseImpl::DrawEntries() {
    Position positions[8] = {{100.0f, 110.0f}, {100.0f, 145.0f}, {100.0f, 180.0f},
                             {100.0f, 215.0f}, {100.0f, 250.0f}, {100.0f, 285.0f},
                             {100.0f, 320.0f}, {100.0f, 355.0f}};
    /* Matching workaround: the original multiplies each y position by 1.0 at run time (USA
     * 0x802BA184), which a named factor gives; a literal 1.0f is folded away. Name inferred.
     * Revisit if the factor turns out to be a setting or member that happens to hold 1.0. */
    float scale = 1.0f;
    SaveData *save = SaveData::Instance();
    int count = 0;
    int page = 1;
    int row = 0;
    for (int i = 0; i < SaveData::ROUTE_COUNT; i++) {
        if (save->m_current.game.clearedRoutes.Test(i)) {
            row++;
            count++;
            if (row > 8) {
                row -= 8;
                page++;
            }
            if (page == m_page) {
                if (count == m_entry) {
                    Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()
                        ->SetColor(AdvMessageManager::COLOR_WHITE, 1.0f);
                } else {
                    Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()
                        ->SetColor(AdvMessageManager::COLOR_RED, 0.6f);
                }
                Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
                    i + 0x138F, 1, positions[row - 1].x, positions[row - 1].y * scale, false);
            }
            if (page > m_page) {
                break;
            }
        }
    }
}

Phase::Phase(int openLibrary) : m_impl(new phaseImpl(openLibrary)) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

bool Phase::Draw() {
    return m_impl->Draw();
}

} // namespace StoryLibrary
} // namespace AdvReal
