/* AdvReal::StoryLibrary::Phase (file name inferred from the namespace/class name): the story
 * library of the title screen. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/AdvRealStoryLibrary.h"
#include "Game/AdvCsdEffect.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/StageSequenceManager.h"
#include "Game/TCsdSystem.h"
#include "Game/TPjsSceneTour.h"
#include "Game/GameState.h"
#include "Game/Fade.h"
#include "Game/UnkObject_80051734.h"
#include "Game/StageInfoTable.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_801E59B8.h"
#include "Game/CsdProjectCache.h"
#include "Game/AdvModeManager.h"
#include "Game/AdvMessageManager.h"
#include "Game/AudioManager.h"
#include "Game/fn_80169BB0.h"

#include "Game/MenuInput.h"
#include "Game/fn_802C8308.h"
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
    /* 0x004 */ u8 field_0x4[0x8 - 0x4];
    /* 0x008 */ Step m_step;
    /* 0x00C */ Chao::CSD::CProject *m_project;
    /* 0x010 */ TPjsSceneTourList m_tours;
    /* 0x01C */ bool m_busy;      /* the last result of m_tours.fn_8003CDF4 */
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
CHECK_SIZEOF(Phase::phaseImpl, 0x11C);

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
    m_busy = m_tours.fn_8003CDF4();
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
        m_tours.GetTour(s_sceneNames[SCENE_WINDOW])->fn_8003DA58("Open", 1);
        m_tours.fn_8003C8D8(s_sceneNames[SCENE_WINDOW], true);
        m_tours.GetTour(s_sceneNames[SCENE_BACKGROUND])->fn_8003DA58("StoryOpen", 1);
        m_tours.fn_8003C8D8(s_sceneNames[SCENE_BACKGROUND], true);
        m_tours.GetTour(s_sceneNames[SCENE_STORY_ROUTE])->fn_8003DA58("StoryOpen", 1);
        m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->fn_8003DA58("StoryOpen", 1);
        m_tours.GetTour(s_sceneNames[SCENE_BUTTONS])->fn_8003DA58("DefaultAnim", 1);
        m_tours.fn_8003C8D8(s_sceneNames[SCENE_BUTTONS], true);
        if (HasStoryInProgress()) {
            m_item = ITEM_CONTINUE;
        }
        m_step = STEP_1;
        break;
    case STEP_1:
        if (m_tours.GetTour(s_sceneNames[SCENE_WINDOW])->fn_8003DBB0()) {
            m_tours.GetTour(s_sceneNames[SCENE_WINDOW])->fn_8003DA58("Select", 2);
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
                AudioManager::Instance()->Play(0xE002, 0, NULL);
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 4)) {
            switch (m_item) {
            case ITEM_NEW:
                SetupNewStory();
                m_state = STATE_START;
                m_step = STEP_0;
                AudioManager::Instance()->Play(0xE003, 0, NULL);
                Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                    ->SetUserPad(GetLastDecidePad());
                break;
            case ITEM_CONTINUE:
                m_state = STATE_CONTINUE;
                m_step = STEP_0;
                AudioManager::Instance()->Play(0xE003, 0, NULL);
                Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                    ->SetUserPad(GetLastDecidePad());
                break;
            case ITEM_LIBRARY:
                SetupLibraryStory();
                m_state = STATE_LIBRARY;
                m_step = STEP_0;
                AudioManager::Instance()->Play(0xE003, 0, NULL);
                break;
            case ITEM_LAST_STORY:
                SetupLastStory();
                m_state = STATE_START;
                m_step = STEP_0;
                AudioManager::Instance()->Play(0xE003, 0, NULL);
                Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                    ->SetUserPad(GetLastDecidePad());
                break;
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4)) {
            m_step = STEP_3;
            AudioManager::Instance()->Play(0xE004, 0, NULL);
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
            m_tours.GetTour(s_sceneNames[SCENE_BACKGROUND])->fn_8003DA58("LibraryOpen", 1);
            m_tours.fn_8003C8D8(s_sceneNames[SCENE_BACKGROUND], true);
            m_tours.GetTour(s_sceneNames[SCENE_BUTTONS])->fn_8003DA58("DefaultAnim", 1);
            m_tours.fn_8003C8D8(s_sceneNames[SCENE_BUTTONS], true);
            Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
                AdvBgmSelector::BGM_LIBRARY);
        } else {
            m_tours.GetTour(s_sceneNames[SCENE_BACKGROUND])->fn_8003DA58("LibraryOpen", 1);
            m_tours.GetTour(s_sceneNames[SCENE_WINDOW])->fn_8003DA58("Close", 1);
        }
        m_tours.GetTour(s_sceneNames[SCENE_WINDOW_LIB])->fn_8003DA58("Open", 1);
        m_tours.fn_8003C8D8(s_sceneNames[SCENE_WINDOW_LIB], true);
        m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->fn_8003DA58("Open", 1);
        m_tours.fn_8003C8D8(s_sceneNames[SCENE_PAGE_NUMBER], true);
        m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])
            ->fn_8003CBEC()
            ->GetNode("R2")
            ->SetPattern(1);
        m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])
            ->fn_8003CBEC()
            ->GetNode("L1")
            ->SetPattern(1);
        m_tours.GetTour(s_sceneNames[SCENE_STORY_ROUTE])->fn_8003DA58("LibraryOpen", 1);
        m_tours.fn_8003C8D8(s_sceneNames[SCENE_STORY_ROUTE], true);
        m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->fn_8003DA58("LibraryOpen", 1);
        m_tours.fn_8003C8D8(s_sceneNames[SCENE_SR_ICONS_BG], true);
        m_openLibrary = 0;
        m_moveDelay = 0;
        m_step = STEP_1;
        break;
    case STEP_1:
        if (m_tours.GetTour(s_sceneNames[SCENE_WINDOW_LIB])->fn_8003DBB0()) {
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
            AudioManager::Instance()->Play(0xE003, 0, NULL);
            Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                ->SetUserPad(GetLastDecidePad());
        } else if (IsMenuButtonRepeated(MENU_BUTTON_UP, 4)) {
            if (m_entry > 1) {
                m_entry--;
                m_page = m_entry / 8 + (m_entry % 8 != 0 ? 1 : 0);
                m_moveDelay = 2;
                AudioManager::Instance()->Play(0xE002, 0, NULL);
            }
        } else if (IsMenuButtonRepeated(MENU_BUTTON_DOWN, 4)) {
            if (m_entry < m_entryCount) {
                m_entry++;
                m_page = m_entry / 8 + (m_entry % 8 != 0 ? 1 : 0);
                m_moveDelay = 2;
                AudioManager::Instance()->Play(0xE002, 0, NULL);
            }
        } else if (IsMenuButtonRepeated(MENU_BUTTON_L, 4)) {
            if (m_page > 1) {
                m_page--;
                m_entry -= 8;
                m_moveDelay = 2;
                AudioManager::Instance()->Play(0xE002, 0, NULL);
                m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->fn_8003D9B0();
                m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->fn_8003DA58("arrowL", 1);
            }
        } else if (IsMenuButtonRepeated(MENU_BUTTON_R, 4)) {
            if (m_page < m_pageCount) {
                m_page++;
                m_entry += 8;
                if (m_entry > m_entryCount) {
                    m_entry = m_entryCount;
                }
                m_moveDelay = 2;
                AudioManager::Instance()->Play(0xE002, 0, NULL);
                m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->fn_8003D9B0();
                m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->fn_8003DA58("arrowR", 1);
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4)) {
            m_tours.GetTour(s_sceneNames[SCENE_WINDOW_LIB])->fn_8003DA58("Close", 1);
            m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->fn_8003DA58("Close", 1);
            m_tours.GetTour(s_sceneNames[SCENE_STORY_ROUTE])->fn_8003DA58("LibraryClose", 1);
            m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->fn_8003DA58("LibraryClose", 1);
            m_tours.GetTour(s_sceneNames[SCENE_BACKGROUND])->fn_8003DA58("StoryOpen", 1);
            m_tours.GetTour(s_sceneNames[SCENE_WINDOW])->fn_8003DA58("Open", 1);
            m_tours.fn_8003C8D8(s_sceneNames[SCENE_WINDOW], true);
            m_step = STEP_3;
            AudioManager::Instance()->Play(0xE004, 0, NULL);
        }
        break;
    case STEP_3:
        if (!m_busy) {
            m_tours.fn_8003C8D8(s_sceneNames[SCENE_WINDOW_LIB], false);
            m_tours.fn_8003C8D8(s_sceneNames[SCENE_PAGE_NUMBER], false);
            m_tours.fn_8003C8D8(s_sceneNames[SCENE_STORY_ROUTE], false);
            m_tours.fn_8003C8D8(s_sceneNames[SCENE_SR_ICONS_BG], false);
            m_tours.GetTour(s_sceneNames[SCENE_STORY_ROUTE])->fn_8003DA58("StoryOpen", 1);
            m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->fn_8003DA58("StoryOpen", 1);
            m_tours.GetTour(s_sceneNames[SCENE_WINDOW])->fn_8003DA58("Select", 2);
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
        m_tours.GetTour(s_sceneNames[SCENE_WINDOW])->fn_8003DA58("Close", 1);
        m_tours.GetTour(s_sceneNames[SCENE_BACKGROUND])->fn_8003DA58("StoryClose", 1);
        m_tours.GetTour(s_sceneNames[SCENE_STORY_ROUTE])->fn_8003DA58("StoryClose", 1);
        m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->fn_8003DA58("StoryClose", 1);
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
    if (!Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Contains(
            m_project)) {
        return false;
    }
    if (m_project->GetTexList() == lbl_805EE110) {
        return false;
    }
    m_effect->Draw(m_project->GetTexList());
    m_tours.fn_8003C92C(m_project->GetTexList());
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
    if (m_project != NULL) {
        RCPtr<CSceneList> scenes = m_project->CreateScenes(0);
        m_tours.fn_8003CEF8(scenes, s_sceneNames, SCENE_COUNT);
        m_effect = boost::shared_ptr<AdvCsdEffect>(new AdvCsdEffect(scenes));
        return true;
    }
    return false;
}

/* Caches the 55 route line nodes of the story route and, when UsesJapaneseButtons is true (never),
 * sets pattern 3 on the select and exit buttons. */
void Phase::phaseImpl::StartScenes() {
    m_tours.fn_8003CE5C();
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
            m_tours.GetTour(s_sceneNames[SCENE_STORY_ROUTE])->fn_8003CBEC()->GetNode(lines[i]);
    }
    if (UsesJapaneseButtons()) {
        RCPtr<CNode> node;
        node = m_tours.GetTour(s_sceneNames[SCENE_BUTTONS])->fn_8003CBEC()->GetNode("select_btn");
        node->SetPattern(3);
        node = m_tours.GetTour(s_sceneNames[SCENE_BUTTONS])->fn_8003CBEC()->GetNode("exit_btn");
        node->SetPattern(3);
    }
}

/* Prepares the story stage sequence for a new story (g_stageSequenceArgs.m_storyStart =
 * STORY_NEW, starting at stage 100) and resets the stage records. */
void Phase::phaseImpl::SetupNewStory() {
    UnkObject_801E59B8::Instance()->SetNextMode(UnkObject_801E59B8::MODE_STAGESEQUENCE);
    StageSequence::Manager::SetNextMode(StageSequence::Manager::MODE_STORY);
    g_stageSequenceArgs.m_storyStart = StageSequenceArgs::STORY_NEW;
    g_gameState.sequence.Reset();
    Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
}

/* Starts the library stage sequence (MODE_FLASHBACK) for the selected entry:
 * g_stageSequenceArgs.m_flashbackRouteId gets the index of entry m_entry of page m_page (0x146
 * when it is not found). */
void Phase::phaseImpl::SetupLibraryStory() {
    UnkObject_801E59B8::Instance()->SetNextMode(UnkObject_801E59B8::MODE_STAGESEQUENCE);
    StageSequence::Manager::SetNextMode(StageSequence::Manager::MODE_FLASHBACK);
    int count = 0;
    int page = 1;
    int row = 0;
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    int i;
    for (i = 0; i < 0x146; i++) {
        if (save->field_0x0.field_0x30.field_0x16A0.Test(i)) {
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
    UnkObject_801E59B8::Instance()->SetNextMode(UnkObject_801E59B8::MODE_STAGESEQUENCE);
    StageSequence::Manager::SetNextMode(StageSequence::Manager::MODE_STORY);
    g_stageSequenceArgs.m_storyStart = StageSequenceArgs::STORY_LAST;
    g_gameState.sequence.Reset();
    Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
}

/* Returns whether the save data has a story in progress (its first word is non-zero). */
bool Phase::phaseImpl::HasStoryInProgress() {
    return UnkObject_800BB74C::Instance()->field_0x0.field_0x30.progress.field_0x0 != 0;
}

/* Returns whether any library entry is unlocked. */
bool Phase::phaseImpl::HasLibraryEntries() {
    return UnkObject_800BB74C::Instance()->field_0x0.field_0x30.field_0x16A0.Any();
}

/* Returns whether the last story is unlocked (field_0x1698 of the save data, set by
 * StageSequencePlayStory once ten endings have been reached); the story menu shows "laststory"
 * only when it is set. */
bool Phase::phaseImpl::IsLastStoryUnlocked() {
    return UnkObject_800BB74C::Instance()->field_0x0.field_0x30.field_0x1698;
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
            m_tours.GetTour(s_sceneNames[SCENE_WINDOW])->fn_8003CBEC()->GetNode(s_menuItems[item]);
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
            if (m_nodes[line] != NULL) {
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
        node = m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->fn_8003CBEC()->GetNode(name);
        for (int corner = 0; corner < 4; corner++) {
            node->SetColor(corner, s_stageColor);
        }
        node->SetPattern(0);
    }
    for (int ending = 0; ending < 10; ending++) {
        sprintf(name, "%d", ending + 1);
        node = m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->fn_8003CBEC()->GetNode(name);
        for (int corner = 0; corner < 4; corner++) {
            node->SetColor(corner, s_endingColor);
        }
        node->SetPattern(0);
    }

    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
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
    for (int i = 0; i < 0x146; i++) {
        if (save->field_0x0.field_0x30.field_0x16A0.Test(i)) {
            s8 route[7];
            fn_801E515C(UnkObject_800BB74C::Instance(), route, i);
            int corner;
            int step;
            for (step = 1; step < 6; step++) {
                for (corner = 0; corner < 4; corner++) {
                    m_nodes[lines[step - 1][route[step - 1]][route[step]]]->SetColor(
                        corner, s_routeLineColor);
                }
            }
            for (corner = 0; corner < 4; corner++) {
                m_nodes[9 - route[6]]->SetColor(corner, s_routeEndingColor);
            }
        }
    }

    for (stage = Stage::City1; stage < Stage::DoomsCore; stage++) {
        if (save->field_0x0.field_0x30.field_0x78[stage].field_0x4[Mission::Type::Dark].field_0x0 ||
            save->field_0x0.field_0x30.field_0x78[stage]
                .field_0x4[Mission::Type::Normal]
                .field_0x0 ||
            save->field_0x0.field_0x30.field_0x78[stage].field_0x4[Mission::Type::Hero].field_0x0) {
            sprintf(
                name, "%04d",
                StageInfoTable::Instance()->GetRecord(static_cast<Stage::Id>(stage))->stageNumber);
            node = m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->fn_8003CBEC()->GetNode(name);
            for (int corner = 0; corner < 4; corner++) {
                node->SetColor(corner, s_clearedStageColor);
            }
            node->SetPattern(0);
        }
    }
    for (int ending = 0; ending < 10; ending++) {
        if (save->field_0x0.field_0x30.field_0x16E0.Test(ending)) {
            sprintf(name, "%d", ending + 1);
            node = m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->fn_8003CBEC()->GetNode(name);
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
        m_tours.fn_8003C8D8(s_sceneNames[SCENE_STORY_ROUTE], true);
        m_tours.fn_8003C8D8(s_sceneNames[SCENE_SR_ICONS_BG], true);
    } else {
        m_tours.fn_8003C8D8(s_sceneNames[SCENE_STORY_ROUTE], false);
        m_tours.fn_8003C8D8(s_sceneNames[SCENE_SR_ICONS_BG], false);
        return;
    }
    ShowClearedRoutes();
    Stage::Id stage;
    int index = 0;
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    RCPtr<CNode> node;
    while (index <= save->field_0x0.field_0x30.progress.field_0x0) {
        stage = save->field_0x0.field_0x30.progress.field_0x4[index];
        char name[8];
        sprintf(name, "%04d", StageInfoTable::Instance()->GetRecord(stage)->stageNumber);
        node = m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->fn_8003CBEC()->GetNode(name);
        if (node != NULL) {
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
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    for (int i = 0; i < 0x146; i++) {
        if (save->field_0x0.field_0x30.field_0x16A0.Test(i)) {
            count++;
            if (count == m_entry) {
                s8 route[7];
                char name[12];
                fn_801E515C(UnkObject_800BB74C::Instance(), route, i);
                RCPtr<CNode> node;
                for (int step = 0; step < 6; step++) {
                    sprintf(name, "%04d", (step + 1) * 100 + route[step]);
                    node = m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])
                               ->fn_8003CBEC()
                               ->GetNode(name);
                    node->SetPattern(1);
                }
                sprintf(name, "%d", route[6] + 1);
                node =
                    m_tours.GetTour(s_sceneNames[SCENE_SR_ICONS_BG])->fn_8003CBEC()->GetNode(name);
                node->SetPattern(2);
                break;
            }
        }
    }
}

/* Counts the unlocked entries and pages and clamps the selection to them. */
void Phase::phaseImpl::UpdatePageCount() {
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    m_entryCount = 0;
    for (int i = 0; i < 0x146; i++) {
        if (save->field_0x0.field_0x30.field_0x16A0.Test(i)) {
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
    digit = m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->fn_8003CBEC()->GetNode("number_ll");
    digit->SetPattern(m_page / 10);
    digit = m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->fn_8003CBEC()->GetNode("number_lr");
    digit->SetPattern(m_page % 10);
    digit = m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->fn_8003CBEC()->GetNode("number_rl");
    digit->SetPattern(m_pageCount / 10);
    digit = m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->fn_8003CBEC()->GetNode("number_rr");
    digit->SetPattern(m_pageCount % 10);

    RCPtr<CNode> right;
    RCPtr<CNode> left;
    left = m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->fn_8003CBEC()->GetNode("arrow_left");
    right = m_tours.GetTour(s_sceneNames[SCENE_PAGE_NUMBER])->fn_8003CBEC()->GetNode("arrow_right");
    if (left != NULL && right != NULL) {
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

/* Draws the titles of the unlocked entries (bits of the save data's field_0x16A0, text ids from
 * 0x138F) on page m_page, eight to a page, the selected entry (m_entry, counted from 1)
 * at full alpha and the others dimmed. */
void Phase::phaseImpl::DrawEntries() {
    Position positions[8] = {{100.0f, 110.0f}, {100.0f, 145.0f}, {100.0f, 180.0f},
                             {100.0f, 215.0f}, {100.0f, 250.0f}, {100.0f, 285.0f},
                             {100.0f, 320.0f}, {100.0f, 355.0f}};
    /* Matching workaround: the original multiplies each y position by 1.0 at run time (USA
     * 0x802BA184), which a named factor gives; a literal 1.0f is folded away. Name inferred.
     * Revisit if the factor turns out to be a setting or member that happens to hold 1.0. */
    float scale = 1.0f;
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    int count = 0;
    int page = 1;
    int row = 0;
    for (int i = 0; i < 0x146; i++) {
        if (save->field_0x0.field_0x30.field_0x16A0.Test(i)) {
            row++;
            count++;
            if (row > 8) {
                row -= 8;
                page++;
            }
            if (page == m_page) {
                if (count == m_entry) {
                    Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()
                        ->SetColor(1.0f, AdvMessageManager::COLOR_WHITE);
                } else {
                    Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()
                        ->SetColor(0.6f, AdvMessageManager::COLOR_RED);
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
