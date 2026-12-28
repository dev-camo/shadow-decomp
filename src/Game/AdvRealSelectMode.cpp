/* AdvReal::SelectMode::Phase (file name inferred from the namespace/class name): the mode select
 * menu. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/AdvRealSelectMode.h"
#include "Game/CSD/csdmNode.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"

#include "Game/MenuInput.h"
#include "Game/AdvSelectStageTable.h"
#include "Game/AdvDigitFontLoader.h"
#include "Game/TGiNumberDisplay.h"
#include "Game/AdvMessageManager.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/StageSequenceManager.h"
#include "Game/TCsdSystem.h"
#include "Game/GameState.h"
#include "Game/StageInfoTable.h"
#include "Game/UnkObject_801E59B8.h"
#include "Game/UnkObject_80051734.h"
#include "Game/AudioManager.h"
#include "Game/TPjsSceneTour.h"
#include "Game/Fade.h"
#include "Game/MenuSettings.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_801AC1B4.h"
#include "Game/CsdProjectCache.h"
#include "Game/AdvModeManager.h"
#include "Game/fn_802C8308.h"
#include "boost/shared_ptr.hpp"
#include <cstdio>
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

using Chao::CSD::CNode;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;
using SonicteamUSA::System::Fade::FadeManager;

namespace AdvReal {
namespace SelectMode {

/* The menu position (struct and member names inferred). */
struct SelectValues {
    /* 0x00 */ int column; /* the story stage */
    /* 0x04 */ int row;
    /* 0x08 */ bool expert; /* the expert icon below that stage */
    /* 0x0C */ int slot;    /* the place in the extra column */
    /* 0x10 */ bool extra;  /* the cursor is in the extra column */
};
CHECK_SIZEOF(SelectValues, 0x14);

static MenuSettings<SelectValues> s_settings;
CHECK_SIZEOF(MenuSettings<SelectValues>, 0x30);

static const char *s_projectName = "csdFiles/SelectMode";

/* Tour indices into s_tourNames (names from the CSD tour strings). */
enum Tour { TOUR_SELECT_MODE = 0, TOUR_ICONS_BG = 1, TOUR_STAR = 2, TOUR_COUNT = 3 };

/* The scene tours of the menu. */
static const char *const s_tourNames[TOUR_COUNT] = {"SelectMode", "IconsBG", "Star"};

/* The "mission_picture" pattern of each stage. */
static const int s_stagePatterns[Stage::Count] = {
    0,    0,    0,    0,    0,    0,    1,    2,    3,    4,    5,    6,    7,    8,    9,
    0xA,  0xB,  0xC,  0xD,  0xE,  0xF,  0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0,    0x16, 0x17,
    0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0};

class Phase::phaseImpl {
  public:
    /* Menu state (names inferred from the per-state update functions; one byte in the PS2 release
     * (SLUS-21261) at 0x5A8718, 0x5A872C and 0x5A874C). */
    enum State {
        STATE_LOAD = 0,
        STATE_SELECT = 1,
        STATE_EXIT = 2,
        STATE_START_STAGE = 3,
        STATE_FAILED = 4
    };

    /* Information panel mode (names inferred from DrawInfoPanel; one byte in the PS2 release
     * (SLUS-21261) at 0x5A78C4 and 0x5A4754). */
    enum PanelMode {
        PANEL_NONE = 0,
        PANEL_STORY_STAGE = 1,
        PANEL_SINGLE_RANK_STAGE = 2,
        PANEL_PROGRESS_COUNT = 3
    };

    /* Sub-step within the current state (names inferred; one byte at offset 2 in the PS2 release
     * (SLUS-21261) at 0x5A8734 and 0x5A873C). */
    enum Step { STEP_0 = 0, STEP_1 = 1, STEP_2 = 2, STEP_3 = 3, STEP_4 = 4 };

    /* Information panel state cleared together with memset(&m_panel, 0, sizeof(m_panel)) in the
     * constructor (struct and member names inferred; the PS2 release (SLUS-21261) passes 8 at
     * 0x5A8920, with one-byte mode and one-byte stage). */
    struct PanelInfo {
        /* 0x0 */ PanelMode mode;
        /* The stage that DrawInfoPanel shows (an enumeration in SLUS-21261 too, a byte at 0x5A64AC,
         * 0x5A6E88 and 0x5A4748). */
        /* 0x4 */ Stage::Id stage;
        /* 0x8 */ int idleFrames; /* frames elapsed while !m_busy before DrawInfoPanel runs */
    };

    phaseImpl();
    ~phaseImpl();
    bool Update();
    bool Draw();
    void ChangeState(State state, bool restart);
    void ApplyNextState();
    void UpdateLoad();
    void UpdateSelect();
    void UpdateGrid(bool panelOpen);
    void UpdateExpertStage(Stage::Id stage, int stageNumber, bool selected, bool panelOpen);
    void UpdateExtraStage(Stage::Id stage, int stageNumber, int slot, bool selected,
                          bool panelOpen);
    void UpdateExit();
    void UpdateStartStage();
    bool LoadProject();
    void StartScenes();
    static void ResetSelection();
    void StartSelectedStage();
    void DrawInfoPanel();
    void TintIconsAndLines(bool clearIcons, bool clearLines);
    void UpdateKeyIcons(Stage::Id stage);
    void UpdateStoryStage(Stage::Id stage, int stageNumber, bool selected, bool panelOpen);

    /* 0x00 */ State m_state;
    /* 0x04 */ State m_nextState; /* the state ApplyNextState enters (name inferred) */
    /* 0x08 */ Step m_step;
    /* 0x0C */ Chao::CSD::CProject *m_project;
    /* 0x10 */ TPjsSceneTourList m_tours;
    /* 0x1C */ bool m_busy;    /* a tour is still running (name inferred) */
    /* 0x1D */ bool m_restart; /* ApplyNextState's restart argument (name inferred) */
    /* 0x20 */ boost::shared_ptr<SavedataAnalyzer::StoryCheck> m_storyCheck;
    /* 0x28 */ PanelInfo m_panel;
};
CHECK_SIZEOF(Phase::phaseImpl, 0x34);

/* Clears the selections (name inferred; behaviour from the body). */
void Phase::phaseImpl::ResetSelection() {
    s_settings.Get().column = 0;
    s_settings.Get().row = 2;
    s_settings.Get().expert = false;
    s_settings.Get().slot = 5;
    s_settings.Get().extra = false;
}

Phase::phaseImpl::phaseImpl()
    : m_state(STATE_LOAD), m_storyCheck(boost::shared_ptr<SavedataAnalyzer::StoryCheck>(
                               new SavedataAnalyzer::StoryCheck(UnkObject_800BB74C::Instance()))) {
    memset(&m_panel, 0, sizeof(m_panel));
    FadeIn(TRUE, 0.0f);
    m_storyCheck->fn_801ABDB8();
}

Phase::phaseImpl::~phaseImpl() {}

/* Runs the state's step; returns true. */
bool Phase::phaseImpl::Update() {
    switch (m_state) {
    case STATE_LOAD:
        UpdateLoad();
        break;
    case STATE_SELECT:
        UpdateSelect();
        break;
    case STATE_EXIT:
        UpdateExit();
        break;
    case STATE_START_STAGE:
        UpdateStartStage();
        break;
    }
    m_busy = m_tours.fn_8003CDF4();
    return true;
}

/* Enters a state; the step restarts at 0 when restarting, otherwise at 1 (name inferred).
 * STATE_START_STAGE also starts a fade out. */
void Phase::phaseImpl::ChangeState(State state, bool restart) {
    m_state = state;
    if (restart) {
        m_step = STEP_0;
    } else {
        m_step = STEP_1;
    }
    s_settings.RequestRedraw();
    if (m_state == STATE_START_STAGE) {
        FadeOut(FALSE, TRUE, 1.0f);
    }
}

/* Enters the state stored in m_nextState (name inferred). */
void Phase::phaseImpl::ApplyNextState() {
    ChangeState(m_nextState, m_restart);
}

/* STATE_LOAD (name inferred): loads the project and enters STATE_SELECT (AdvBgmSelector::BGM_MENU),
 * otherwise STATE_FAILED. */
void Phase::phaseImpl::UpdateLoad() {
    if (LoadProject()) {
        StartScenes();
        ChangeState(STATE_SELECT, true);
        UpdateGrid(true);
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_MENU);
    } else {
        ChangeState(STATE_FAILED, true);
    }
}

/* Runs the menu (STATE_SELECT; name inferred): step 0 opens the three tours and goes to step 3;
 * step 3 moves the selection over the story grid (column, row), the expert icon below a story
 * stage (expert) and the extra column (slot, extra) with the pad directions, opens the panel on
 * confirm when the stage has save data and leaves on cancel (step 2); step 4 starts the stage on
 * confirm or closes the panel on cancel; step 2 closes the tours and hands over to ApplyNextState.
 * Steps 3 and 4 wait while m_busy is set (names of the steps inferred). The lookups must not
 * return -1 when the selection is confirmed (unchecked). */
void Phase::phaseImpl::UpdateSelect() {
    switch (m_step) {
    case STEP_0:
        m_tours.fn_8003C8D8(s_tourNames[TOUR_SELECT_MODE], true);
        m_tours.fn_8003C8D8(s_tourNames[TOUR_ICONS_BG], true);
        m_tours.fn_8003C8D8(s_tourNames[TOUR_STAR], true);
        m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])->fn_8003DA58("HiLiteOpen", 1);
        m_tours.GetTour(s_tourNames[TOUR_ICONS_BG])->fn_8003DA58("HiLiteOpen", 1);
        m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003DA58("HiLiteOpen", 1);
        TintIconsAndLines(true, true);
        m_step = STEP_3;
        break;
    case STEP_3:
        if (!m_busy) {
            int column = s_settings.Get().column;
            int row = s_settings.Get().row;
            bool expert = s_settings.Get().expert;
            int slot = s_settings.Get().slot;
            bool extra = s_settings.Get().extra;
            if (IsMenuButtonPressed(MENU_BUTTON_UP, 4)) {
                if (extra) {
                    if (--slot < 0) {
                        slot = 0;
                    }
                } else if (expert) {
                    expert = false;
                } else {
                    row--;
                    if (GetRouteBoss(column, row, true) != Stage::None) {
                        expert = true;
                    } else {
                        expert = false;
                    }
                }
            } else if (IsMenuButtonPressed(MENU_BUTTON_DOWN, 4)) {
                if (extra) {
                    if (++slot > 9) {
                        slot = 9;
                    }
                } else if (expert) {
                    row++;
                    if (GetRouteStage(column, row, false) != Stage::None) {
                        expert = false;
                    }
                } else if (GetRouteBoss(column, row, true) != Stage::None) {
                    expert = true;
                } else {
                    row++;
                }
            } else if (IsMenuButtonPressed(MENU_BUTTON_LEFT, 4)) {
                if (extra) {
                    extra = false;
                } else {
                    column--;
                    if (expert && GetRouteStage(column, row, false) != Stage::None) {
                        expert = false;
                    }
                }
            } else if (IsMenuButtonPressed(MENU_BUTTON_RIGHT, 4)) {
                if (!extra && column == 5) {
                    extra = true;
                } else {
                    column++;
                    if (expert && GetRouteStage(column, row, false) != Stage::None) {
                        expert = false;
                    }
                }
            } else if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 4)) {
                UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
                bool played = false;
                if (extra) {
                    if (save->field_0x0.field_0x30.field_0x78[GetFinalStage(slot, false)]
                            .field_0x0 > 0) {
                        played = true;
                    }
                } else if (save->field_0x0.field_0x30.field_0x78[GetRouteStage(column, row, false)]
                               .field_0x0 > 0) {
                    played = true;
                }
                if (played) {
                    m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])->fn_8003DA58("SelectOpen", 1);
                    m_tours.GetTour(s_tourNames[TOUR_ICONS_BG])->fn_8003DA58("SelectOpen", 1);
                    m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003DA58("SelectOpen", 1);
                    TintIconsAndLines(true, false);
                    m_step = STEP_4;
                    AudioManager::Instance()->Play(0xE003, 0, NULL);
                } else {
                    AudioManager::Instance()->Play(0xE005, 0, NULL);
                }
            } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4)) {
                m_nextState = STATE_EXIT;
                m_restart = true;
                m_step = STEP_2;
                AudioManager::Instance()->Play(0xE004, 0, NULL);
            }

            if (column != s_settings.Get().column || row != s_settings.Get().row ||
                expert != s_settings.Get().expert || slot != s_settings.Get().slot ||
                extra != s_settings.Get().extra) {
                bool moved = false;
                if (GetRouteStage(column, row, false) != Stage::None) {
                    s_settings.Get().column = column;
                    s_settings.Get().row = row;
                    s_settings.Get().expert = expert;
                    moved = true;
                }
                if (extra != s_settings.Get().extra) {
                    /* The extra column has two slots per story row. */
                    if (extra) {
                        s_settings.Get().slot = s_settings.Get().row * 2;
                        slot = s_settings.Get().slot;
                    } else {
                        s_settings.Get().row = s_settings.Get().slot / 2;
                        slot = s_settings.Get().slot;
                    }
                    s_settings.Get().extra = extra;
                    moved = true;
                }
                if (slot != s_settings.Get().slot) {
                    s_settings.Get().slot = slot;
                    moved = true;
                }
                if (moved) {
                    AudioManager::Instance()->Play(0xE002, 0, NULL);
                }
            }
        }
        UpdateGrid(false);
        break;
    case STEP_4:
        if (!m_busy) {
            if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 4)) {
                AudioManager::Instance()->Play(0xE003, 0, NULL);
                StartSelectedStage();
                ChangeState(STATE_START_STAGE, true);
                Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                    ->SetUserPad(GetLastDecidePad());
            } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4)) {
                m_step = STEP_3;
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])->fn_8003DA58("SelectClose", 1);
                m_tours.GetTour(s_tourNames[TOUR_ICONS_BG])->fn_8003DA58("SelectClose", 1);
                m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003DA58("SelectClose", 1);
                TintIconsAndLines(false, false);
                AudioManager::Instance()->Play(0xE004, 0, NULL);
                m_panel.mode = PANEL_NONE;
            }
        }
        UpdateGrid(true);
        break;
    case STEP_2:
        m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003CBEC()->GetNode("cursor")->SetEnabled(0);
        m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])->fn_8003DA58("HiLiteClose", 1);
        m_tours.GetTour(s_tourNames[TOUR_ICONS_BG])->fn_8003DA58("HiLiteClose", 1);
        m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003DA58("HiLiteClose", 1);
        TintIconsAndLines(true, true);
        m_panel.mode = PANEL_NONE;
        ApplyNextState();
        break;
    }
}

/* Shows the stage select (PANEL_PROGRESS_COUNT mode of the information panel; name inferred): for
 * every cell of the story grid (6 columns of 5 rows), hides the expert icon ("%04d" of the "Star"
 * tour) of GetRouteBoss's stage when its filtered lookup gives none, and updates the story stage
 * (UpdateStoryStage) and the expert stage (UpdateExpertStage) of the cell, the selected cell being
 * the one in s_settings; then the ten extra stages (UpdateExtraStage). Skips the rest of a cell
 * whose expert icon is missing (parameter name inferred). */
void Phase::phaseImpl::UpdateGrid(bool panelOpen) {
    m_panel.mode = PANEL_PROGRESS_COUNT;
    for (int column = 0; column < 6; column++) {
        for (int row = 0; row < 5; row++) {
            Stage::Id stage = GetRouteBoss(column, row, false);
            if (stage != Stage::None) {
                char name[0x20];
                sprintf(name, "%04d", StageInfoTable::Instance()->GetRecord(stage)->stageNumber);
                RCPtr<CNode> node =
                    m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003CBEC()->GetNode(name);
                if (node == lbl_805EE11C) {
                    continue;
                }
                if (GetRouteBoss(column, row, true) == Stage::None) {
                    node->SetHidden(1);
                } else {
                    node->SetHidden(0);
                }
            }

            stage = GetRouteStage(column, row, false);
            if (stage != Stage::None) {
                const StageInfo *record = StageInfoTable::Instance()->GetRecord(stage);
                if (record != NULL) {
                    bool atCursor =
                        column == s_settings.Get().column && row == s_settings.Get().row;
                    bool selected = atCursor;
                    if (s_settings.Get().expert || s_settings.Get().extra) {
                        selected = false;
                    }
                    UpdateStoryStage(stage, record->stageNumber, selected, panelOpen);
                }
            }

            stage = GetRouteBoss(column, row, true);
            if (stage != Stage::None) {
                const StageInfo *record = StageInfoTable::Instance()->GetRecord(stage);
                if (record != NULL) {
                    bool atCursor =
                        column == s_settings.Get().column && row == s_settings.Get().row;
                    bool selected = atCursor;
                    if (!s_settings.Get().expert) {
                        selected = false;
                    }
                    UpdateExpertStage(stage, record->stageNumber, selected, panelOpen);
                }
            }
        }
    }
    for (int slot = 0; slot < 10; slot++) {
        Stage::Id stage = GetFinalStage(slot, false);
        if (stage != Stage::None) {
            const StageInfo *record = StageInfoTable::Instance()->GetRecord(stage);
            if (record != NULL) {
                UpdateExtraStage(stage, record->stageNumber, slot,
                                 s_settings.Get().extra && slot == s_settings.Get().slot,
                                 panelOpen);
            }
        }
    }
}

/* Rank icon node indices into s_rankNodes (names from the CSD node strings). */
enum RankNode { RANK_NODE_DARK = 0, RANK_NODE_NORMAL = 1, RANK_NODE_HERO = 2, RANK_NODE_COUNT = 3 };

/* The rank icons of the three parts in the information panel. */
static const char *s_rankNodes[RANK_NODE_COUNT] = {"rank_dark", "rank_normal", "rank_hero"};

/* Like UpdateExpertStage for extra stage slot (icon "1" to "10" of the "IconsBG" tour); stageNumber
 * is unused (method and parameter names inferred). */
void Phase::phaseImpl::UpdateExtraStage(Stage::Id stage, int stageNumber, int slot, bool selected,
                                        bool panelOpen) {
    char iconName[0x20];
    sprintf(iconName, "%d", slot + 1);
    RCPtr<CNode> icon =
        m_tours.GetTour(s_tourNames[TOUR_ICONS_BG])->fn_8003CBEC()->GetNode(iconName);
    if (icon == lbl_805EE11C) {
        return;
    }
    RCPtr<CNode> cursor = m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003CBEC()->GetNode("cursor");
    if (selected) {
        RCPtr<CNode> mission = m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                                   ->fn_8003CBEC()
                                   ->GetNode("mission_picture");
        mission->SetPattern(s_stagePatterns[stage]);
        cursor->SetHidden(0);
        icon->GetTranslation();
        Chao::CSD::Vector2 position = icon->GetTranslation();
        cursor->SetTranslation(position);
        cursor->SetScaleX(0.5f);
        cursor->SetScaleY(0.5f);

        RCPtr<CNode> text =
            m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])->fn_8003CBEC()->GetNode("text");
        text->SetPattern(1);
        m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
            ->fn_8003CBEC()
            ->GetNode("key_no")
            ->SetHidden(1);
        for (int i = 0; i < RANK_NODE_COUNT; i++) {
            m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                ->fn_8003CBEC()
                ->GetNode(s_rankNodes[i])
                ->SetHidden(1);
        }
        const UnkRecord_801E5684 &saved =
            UnkObject_800BB74C::Instance()->field_0x0.field_0x30.field_0x78[stage];
        m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
            ->fn_8003CBEC()
            ->GetNode(s_rankNodes[RANK_NODE_HERO])
            ->SetHidden(0);
        if (saved.field_0x4[Mission::Type::Normal].field_0x0) {
            switch (saved.field_0x4[Mission::Type::Normal].rank) {
            case RANK_A:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[RANK_NODE_HERO])
                    ->SetPattern(0);
                break;
            case RANK_B:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[RANK_NODE_HERO])
                    ->SetPattern(1);
                break;
            case RANK_C:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[RANK_NODE_HERO])
                    ->SetPattern(2);
                break;
            case RANK_D:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[RANK_NODE_HERO])
                    ->SetPattern(3);
                break;
            case RANK_E:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[RANK_NODE_HERO])
                    ->SetPattern(4);
                break;
            }
        } else {
            m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                ->fn_8003CBEC()
                ->GetNode(s_rankNodes[RANK_NODE_HERO])
                ->SetPattern(5);
        }
        if (panelOpen) {
            UpdateKeyIcons(stage);
            m_panel.mode = PANEL_SINGLE_RANK_STAGE;
            m_panel.stage = stage;
        }
    }
}

/* Updates the expert icon of stageNumber ("%04d" of the "Star" tour) for stage; when selected,
 * moves the half-size cursor onto it and fills in the panel with the second part's rank only; when
 * panelOpen is set (the stage's panel is open) also the keys, and the panel shows this stage in
 * PANEL_SINGLE_RANK_STAGE mode. Returns early when the icon is missing (method and parameter names
 * inferred). stage is not checked (it indexes the save records). */
void Phase::phaseImpl::UpdateExpertStage(Stage::Id stage, int stageNumber, bool selected,
                                         bool panelOpen) {
    char iconName[0x20];
    sprintf(iconName, "%04d", stageNumber);
    RCPtr<CNode> icon = m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003CBEC()->GetNode(iconName);
    if (icon == lbl_805EE11C) {
        return;
    }
    RCPtr<CNode> cursor = m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003CBEC()->GetNode("cursor");
    if (selected) {
        RCPtr<CNode> mission = m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                                   ->fn_8003CBEC()
                                   ->GetNode("mission_picture");
        mission->SetPattern(s_stagePatterns[stage]);
        cursor->SetHidden(0);
        icon->GetTranslation();
        Chao::CSD::Vector2 position = icon->GetTranslation();
        cursor->SetTranslation(position);
        cursor->SetScaleX(0.5f);
        cursor->SetScaleY(0.5f);

        RCPtr<CNode> text =
            m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])->fn_8003CBEC()->GetNode("text");
        text->SetPattern(1);
        m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
            ->fn_8003CBEC()
            ->GetNode("key_no")
            ->SetHidden(1);
        for (int i = 0; i < RANK_NODE_COUNT; i++) {
            m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                ->fn_8003CBEC()
                ->GetNode(s_rankNodes[i])
                ->SetHidden(1);
        }
        const UnkRecord_801E5684 &saved =
            UnkObject_800BB74C::Instance()->field_0x0.field_0x30.field_0x78[stage];
        m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
            ->fn_8003CBEC()
            ->GetNode(s_rankNodes[RANK_NODE_HERO])
            ->SetHidden(0);
        if (saved.field_0x4[Mission::Type::Normal].field_0x0) {
            switch (saved.field_0x4[Mission::Type::Normal].rank) {
            case RANK_A:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[RANK_NODE_HERO])
                    ->SetPattern(0);
                break;
            case RANK_B:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[RANK_NODE_HERO])
                    ->SetPattern(1);
                break;
            case RANK_C:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[RANK_NODE_HERO])
                    ->SetPattern(2);
                break;
            case RANK_D:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[RANK_NODE_HERO])
                    ->SetPattern(3);
                break;
            case RANK_E:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[RANK_NODE_HERO])
                    ->SetPattern(4);
                break;
            }
        } else {
            m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                ->fn_8003CBEC()
                ->GetNode(s_rankNodes[RANK_NODE_HERO])
                ->SetPattern(5);
        }
        if (panelOpen) {
            UpdateKeyIcons(stage);
            m_panel.mode = PANEL_SINGLE_RANK_STAGE;
            m_panel.stage = stage;
        }
    }
}

/* Updates the stage icon of stageNumber ("star%04d" and "pic%04d" of the "Star" tour) for stage:
 * shows the picture when the story check's word for the stage has bit 0 set, and the star only
 * while save data is present and every mission of the stage has rank A; when selected, moves the
 * cursor onto the star and fills in the panel (picture, key count, ranks; when panelOpen is set,
 * the stage's panel being open, also the keys and PANEL_STORY_STAGE mode), and makes the picture
 * full size, otherwise half size (method and parameter names inferred). Returns early when either
 * node is missing. stage is not checked (it indexes the save records). */
void Phase::phaseImpl::UpdateStoryStage(Stage::Id stage, int stageNumber, bool selected,
                                        bool panelOpen) {
    char starName[0x20];
    char pictureName[0x20];
    sprintf(starName, "star%04d", stageNumber);
    sprintf(pictureName, "pic%04d", stageNumber);

    RCPtr<CNode> star = m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003CBEC()->GetNode(starName);
    if (star == lbl_805EE11C) {
        return;
    }
    RCPtr<CNode> pictureNode =
        m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003CBEC()->GetNode(pictureName);
    if (pictureNode == lbl_805EE11C) {
        return;
    }

    if (m_storyCheck->fn_801AC1A4(stage) & 1) {
        pictureNode->SetHidden(0);
    } else {
        pictureNode->SetHidden(1);
    }

    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    const StageInfo *record = StageInfoTable::Instance()->GetRecord(stage);
    if (save != NULL &&
        (record->missions[Mission::Type::Dark].missionId == -1 ||
         save->field_0x0.field_0x30.field_0x78[stage].field_0x4[Mission::Type::Dark].rank ==
             RANK_A) &&
        (record->missions[Mission::Type::Normal].missionId == -1 ||
         save->field_0x0.field_0x30.field_0x78[stage].field_0x4[Mission::Type::Normal].rank ==
             RANK_A) &&
        (record->missions[Mission::Type::Hero].missionId == -1 ||
         save->field_0x0.field_0x30.field_0x78[stage].field_0x4[Mission::Type::Hero].rank ==
             RANK_A)) {
        star->SetHidden(0);
    } else {
        star->SetHidden(1);
    }

    RCPtr<CNode> cursor = m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003CBEC()->GetNode("cursor");
    if (selected) {
        RCPtr<CNode> mission = m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                                   ->fn_8003CBEC()
                                   ->GetNode("mission_picture");
        mission->SetPattern(s_stagePatterns[stage]);
        cursor->SetHidden(0);
        star->GetTranslation();
        Chao::CSD::Vector2 position = star->GetTranslation();
        cursor->SetTranslation(position);
        cursor->SetScaleX(1.0f);
        cursor->SetScaleY(1.0f);

        const UnkRecord_801E5684 &saved =
            UnkObject_800BB74C::Instance()->field_0x0.field_0x30.field_0x78[stage];
        m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
            ->fn_8003CBEC()
            ->GetNode("key_no")
            ->SetPattern(saved.fn_801E5700());
        m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
            ->fn_8003CBEC()
            ->GetNode("key_no")
            ->SetHidden(0);
        RCPtr<CNode> text =
            m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])->fn_8003CBEC()->GetNode("text");
        text->SetPattern(0);
        for (int i = 0; i < 3; i++) {
            m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                ->fn_8003CBEC()
                ->GetNode(s_rankNodes[i])
                ->SetHidden(0);
            if (!saved.field_0x4[i].field_0x0) {
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[i])
                    ->SetPattern(5);
                continue;
            }
            switch (saved.field_0x4[i].rank) {
            case RANK_A:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[i])
                    ->SetPattern(0);
                break;
            case RANK_B:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[i])
                    ->SetPattern(1);
                break;
            case RANK_C:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[i])
                    ->SetPattern(2);
                break;
            case RANK_D:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[i])
                    ->SetPattern(3);
                break;
            case RANK_E:
                m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                    ->fn_8003CBEC()
                    ->GetNode(s_rankNodes[i])
                    ->SetPattern(4);
                break;
            }
        }
        if (panelOpen) {
            UpdateKeyIcons(stage);
            m_panel.mode = PANEL_STORY_STAGE;
            m_panel.stage = stage;
        }
        pictureNode->SetScaleX(1.0f);
        pictureNode->SetScaleY(1.0f);
    } else {
        pictureNode->SetScaleX(0.5f);
        pictureNode->SetScaleY(0.5f);
    }
}

/* The key icons of the information panel. */
static const char *s_keyNodes[5] = {"key1", "key2", "key3", "key4", "key5"};

/* Shows one key icon for each key word of the stage's save record that is set (the record's
 * fn_801E5700), for the stages before Stage::BossBK1; the icons of the other stages are all off
 * (name inferred). stage is not checked (it indexes the save records). */
void Phase::phaseImpl::UpdateKeyIcons(Stage::Id stage) {
    const UnkRecord_801E5684 &record =
        UnkObject_800BB74C::Instance()->field_0x0.field_0x30.field_0x78[stage];
    if (stage < Stage::BossBK1) {
        for (int i = 0; i < 5; i++) {
            m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                ->fn_8003CBEC()
                ->GetNode(s_keyNodes[i])
                ->SetEnabled(i < record.fn_801E5700());
        }
    } else {
        for (int i = 0; i < 5; i++) {
            m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
                ->fn_8003CBEC()
                ->GetNode(s_keyNodes[i])
                ->SetEnabled(0);
        }
    }
}

/* The tints of TintIconsAndLines: the story stage icons, the expert stage icons and the route
 * lines. */
static u32 s_storyIconTint = 0xFFFFFFFF;
static u32 s_expertIconTint = 0xFFFFFFFF;
static u32 s_lineTint = 0x007CB0FF;

/* Tints the stage icons of the "IconsBG" tour (named after the stage number for the story stages of
 * GetRouteStage's table, "1" to "10" for GetFinalStage's) white, or clears their tint when
 * clearIcons is set; then the same for the "Null_lines" node of the "SelectMode" tour with
 * clearLines (method and parameter names inferred). */
void Phase::phaseImpl::TintIconsAndLines(bool clearIcons, bool clearLines) {
    char name[0x20];
    int i;
    int j;
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 5; j++) {
            Stage::Id stage = GetRouteStage(i, j, false);
            if (stage == Stage::None) {
                continue;
            }
            const StageInfo *record = StageInfoTable::Instance()->GetRecord(stage);
            if (record == NULL) {
                continue;
            }
            sprintf(name, "%04d", record->stageNumber);
            if (clearIcons) {
                m_tours.GetTour(s_tourNames[TOUR_ICONS_BG])
                    ->fn_8003CBEC()
                    ->GetNode(name)
                    ->ClearTint();
            } else {
                m_tours.GetTour(s_tourNames[TOUR_ICONS_BG])
                    ->fn_8003CBEC()
                    ->GetNode(name)
                    ->SetTint(s_storyIconTint);
            }
        }
    }
    for (i = 0; i < 10; i++) {
        Stage::Id stage = GetFinalStage(i, false);
        if (stage == Stage::None) {
            continue;
        }
        const StageInfo *record = StageInfoTable::Instance()->GetRecord(stage);
        if (record == NULL) {
            continue;
        }
        sprintf(name, "%d", i + 1);
        if (clearIcons) {
            m_tours.GetTour(s_tourNames[TOUR_ICONS_BG])->fn_8003CBEC()->GetNode(name)->ClearTint();
        } else {
            m_tours.GetTour(s_tourNames[TOUR_ICONS_BG])
                ->fn_8003CBEC()
                ->GetNode(name)
                ->SetTint(s_expertIconTint);
        }
    }
    if (clearLines) {
        m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
            ->fn_8003CBEC()
            ->GetNode("Null_lines")
            ->ClearTint();
    } else {
        m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])
            ->fn_8003CBEC()
            ->GetNode("Null_lines")
            ->SetTint(s_lineTint);
    }
}

/* A text and its position in the information panel (names inferred). */
struct InfoItem {
    /* 0x0 */ int text;
    /* 0x4 */ float x;
    /* 0x8 */ float y;
};

/* The panel's 4 by 4 grid of texts; DrawInfoPanel fills in the positions (name inferred). */
struct InfoLayout {
    /* 0x00 */ InfoItem items[4][4];
};
CHECK_SIZEOF(InfoLayout, 0xC0);

static const InfoLayout s_infoLayout = {{
    {{0x170C, 0.0f, 0.0f}, {0x16A9, 0.0f, 0.0f}, {0x16AA, 0.0f, 0.0f}, {0x16A8, 0.0f, 0.0f}},
    {{0x16B4, 0.0f, 0.0f}, {0x16B0, 0.0f, 0.0f}, {0x16B0, 0.0f, 0.0f}, {0x16B0, 0.0f, 0.0f}},
    {{0x16B1, 0.0f, 0.0f}, {0x16B0, 0.0f, 0.0f}, {0x16B0, 0.0f, 0.0f}, {0x16B0, 0.0f, 0.0f}},
    {{0x16B2, 0.0f, 0.0f}, {0x16B0, 0.0f, 0.0f}, {0x16B0, 0.0f, 0.0f}, {0x16B0, 0.0f, 0.0f}},
}};

/* Draws the information panel of the selected stage (m_panel.stage) from the save data (name
 * inferred): in PANEL_STORY_STAGE mode its three parts with rank, score and time, in
 * PANEL_SINGLE_RANK_STAGE mode the second part only, in PANEL_PROGRESS_COUNT mode the save data's
 * field_0x169C out of 71. */
void Phase::phaseImpl::DrawInfoPanel() {
    static float s_textScale = 0.03f;
    static float s_digitScaleX = 0.45f;
    static float s_digitScaleY = 0.8f;
    static float s_digitOffsetY = 2.0f;
    static float s_left = 160.0f;
    static float s_top = 310.0f;
    static float s_columnWidth = 110.0f;
    static float s_rowHeight = 25.0f;
    static float s_countX = 440.0f;
    static float s_countY = 80.0f;

    /* The scale of the panel's text positions (always 1). */
    float scale = 1.0f;
    InfoLayout layout = s_infoLayout;
    layout.items[0][0].x = s_left - s_columnWidth;
    layout.items[0][0].y = s_top;
    layout.items[0][1].x = s_left + s_columnWidth;
    layout.items[0][1].y = s_top;
    layout.items[0][2].x = s_left + 2.0f * s_columnWidth;
    layout.items[0][2].y = s_top;
    layout.items[0][3].x = s_left + 3.0f * s_columnWidth;
    layout.items[0][3].y = s_top;
    layout.items[1][0].x = s_left;
    layout.items[1][0].y = s_top + s_rowHeight;
    layout.items[1][1].x = s_left + s_columnWidth;
    layout.items[1][1].y = s_top + s_rowHeight;
    layout.items[1][2].x = s_left + 2.0f * s_columnWidth;
    layout.items[1][2].y = s_top + s_rowHeight;
    layout.items[1][3].x = s_left + 3.0f * s_columnWidth;
    layout.items[1][3].y = s_top + s_rowHeight;
    layout.items[2][0].x = s_left;
    layout.items[2][0].y = s_top + 2.0f * s_rowHeight;
    layout.items[2][1].x = s_left + s_columnWidth;
    layout.items[2][1].y = s_top + 2.0f * s_rowHeight;
    layout.items[2][2].x = s_left + 2.0f * s_columnWidth;
    layout.items[2][2].y = s_top + 2.0f * s_rowHeight;
    layout.items[2][3].x = s_left + 3.0f * s_columnWidth;
    layout.items[2][3].y = s_top + 2.0f * s_rowHeight;
    layout.items[3][0].x = s_left;
    layout.items[3][0].y = s_top + 3.0f * s_rowHeight;
    layout.items[3][1].x = s_left + s_columnWidth;
    layout.items[3][1].y = s_top + 3.0f * s_rowHeight;
    layout.items[3][2].x = s_left + 2.0f * s_columnWidth;
    layout.items[3][2].y = s_top + 3.0f * s_rowHeight;
    layout.items[3][3].x = s_left + 3.0f * s_columnWidth;
    layout.items[3][3].y = s_top + 3.0f * s_rowHeight;

    Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->SetColor(
        1.0f, AdvMessageManager::COLOR_WHITE);
    Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->SetScale(
        s_textScale);
    Singleton<AdvDigitFontLoader, CreateStatic<AdvDigitFontLoader> >::Instance()->m_font->SetScale(
        s_digitScaleX, s_digitScaleY);

    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    const UnkRecord_801E5684 &record = save->field_0x0.field_0x30.field_0x78[m_panel.stage];
    switch (m_panel.mode) {
    case PANEL_STORY_STAGE:
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
            layout.items[0][0].text + m_panel.stage, 1, layout.items[0][0].x,
            layout.items[0][0].y * scale, false);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
            layout.items[1][0].text, 1, layout.items[1][0].x, layout.items[1][0].y * scale, false);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
            layout.items[2][0].text, 1, layout.items[2][0].x, layout.items[2][0].y * scale, false);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
            layout.items[3][0].text, 1, layout.items[3][0].x, layout.items[3][0].y * scale, false);
        for (int i = 0; i < 3; i++) {
            const InfoItem &titleItem = layout.items[0][i + 1];
            const InfoItem &rankItem = layout.items[1][i + 1];
            const InfoItem &scoreItem = layout.items[2][i + 1];
            const InfoItem &timeItem = layout.items[3][i + 1];
            Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
                titleItem.text, 1, titleItem.x, titleItem.y * scale, false);
            if (record.field_0x4[i].field_0x0) {
                Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
                    0x16AB + record.field_0x4[i].rank, 1, rankItem.x, rankItem.y * scale, false);
                char score[0x20];
                sprintf(score, "%8d", record.field_0x4[i].field_0x14);
                Singleton<AdvDigitFontLoader, CreateStatic<AdvDigitFontLoader> >::Instance()
                    ->m_font->fn_800BC7BC(score, 0, scoreItem.x,
                                          s_digitOffsetY + (scoreItem.y - 18.0f * s_digitScaleY));
                char time[0x20];
                if (record.field_0x4[i].field_0x8.m_minutes == 99 &&
                    record.field_0x4[i].field_0x8.m_seconds == 59 &&
                    record.field_0x4[i].field_0x8.m_centiseconds == 98) {
                    sprintf(time, "99:59:99");
                } else {
                    sprintf(time, "%02d:%02d:%02d", record.field_0x4[i].field_0x8.m_minutes,
                            record.field_0x4[i].field_0x8.m_seconds,
                            record.field_0x4[i].field_0x8.m_centiseconds);
                }
                Singleton<AdvDigitFontLoader, CreateStatic<AdvDigitFontLoader> >::Instance()
                    ->m_font->fn_800BC7BC(time, 0, timeItem.x,
                                          s_digitOffsetY + (timeItem.y - 18.0f * s_digitScaleY));
            } else {
                Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
                    0x16B0, 1, rankItem.x, rankItem.y * scale, false);
                Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
                    0x16B0, 1, scoreItem.x, scoreItem.y * scale, false);
                Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
                    0x16B0, 1, timeItem.x, timeItem.y * scale, false);
            }
        }
        break;
    case PANEL_SINGLE_RANK_STAGE: {
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
            layout.items[0][0].text + m_panel.stage, 1, layout.items[0][0].x,
            layout.items[0][0].y * scale, false);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
            layout.items[1][0].text, 1, layout.items[1][0].x, layout.items[1][0].y * scale, false);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
            layout.items[2][0].text, 1, layout.items[2][0].x, layout.items[2][0].y * scale, false);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
            layout.items[3][0].text, 1, layout.items[3][0].x, layout.items[3][0].y * scale, false);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
            0x16AB + record.field_0x4[Mission::Type::Normal].rank, 1, layout.items[1][1].x,
            layout.items[1][1].y * scale, false);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Draw(
            0x16B0, 1, layout.items[2][1].x, layout.items[2][1].y * scale, false);
        char time[0x20];
        if (record.field_0x4[Mission::Type::Normal].field_0x8.m_minutes == 99 &&
            record.field_0x4[Mission::Type::Normal].field_0x8.m_seconds == 59 &&
            record.field_0x4[Mission::Type::Normal].field_0x8.m_centiseconds == 98) {
            sprintf(time, "99:59:99");
        } else {
            sprintf(time, "%02d:%02d:%02d",
                    record.field_0x4[Mission::Type::Normal].field_0x8.m_minutes,
                    record.field_0x4[Mission::Type::Normal].field_0x8.m_seconds,
                    record.field_0x4[Mission::Type::Normal].field_0x8.m_centiseconds);
        }
        Singleton<AdvDigitFontLoader, CreateStatic<AdvDigitFontLoader> >::Instance()
            ->m_font->fn_800BC7BC(time, 0, layout.items[3][1].x,
                                  s_digitOffsetY + (layout.items[3][1].y - 18.0f * s_digitScaleY));
        break;
    }
    case PANEL_PROGRESS_COUNT: {
        char count[0x20];
        sprintf(count, "%02d/71", save->field_0x0.field_0x30.field_0x169C);
        Singleton<AdvDigitFontLoader, CreateStatic<AdvDigitFontLoader> >::Instance()
            ->m_font->SetScale(1.0f, 1.0f);
        Singleton<AdvDigitFontLoader, CreateStatic<AdvDigitFontLoader> >::Instance()
            ->m_font->fn_800BC7BC(count, 0, s_countX, s_countY);
        break;
    }
    }
    Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->SetScale(0.04f);
}

/* STATE_EXIT (name inferred): leaves the menu once no tour runs. */
void Phase::phaseImpl::UpdateExit() {
    if (!m_busy) {
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_TITLE);
    }
}

/* STATE_START_STAGE (name inferred): once the fade is done, stops the music and requests
 * MODE_NONE. */
void Phase::phaseImpl::UpdateStartStage() {
    if (GetFadeState() == FadeManager::STATE_COVERED) {
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_NONE);
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_NONE);
    }
}

/* Draws the scene tours once the textures are loaded; false while they are not. m_panel.idleFrames
 * counts frames while no tour runs, and after more than 10 of them DrawInfoPanel runs. */
bool Phase::phaseImpl::Draw() {
    if (!Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Contains(
            m_project)) {
        return false;
    }
    if (m_project->GetTexList() == lbl_805EE110) {
        return false;
    }
    m_tours.fn_8003C92C(m_project->GetTexList());
    if (m_busy) {
        m_panel.idleFrames = 0;
    }
    if (m_panel.idleFrames > 10) {
        DrawInfoPanel();
    } else {
        m_panel.idleFrames++;
    }
    return true;
}

/* Loads the project and creates the scene tours; false when the project is not loaded (name
 * inferred). */
bool Phase::phaseImpl::LoadProject() {
    Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->ReleaseAll();
    m_project =
        Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Load(s_projectName);
    if (m_project != NULL) {
        RCPtr<CSceneList> scenes = m_project->CreateScenes(0);
        m_tours.fn_8003CEF8(scenes, s_tourNames, TOUR_COUNT);
        return true;
    }
    return false;
}

/* Resets the tours and selections, hides the star cursor and, with UsesJapaneseButtons, sets
 * pattern 3 on the select and exit buttons (name inferred). */
void Phase::phaseImpl::StartScenes() {
    m_tours.fn_8003CE5C();
    ResetSelection();
    m_tours.GetTour(s_tourNames[TOUR_STAR])->fn_8003CBEC()->GetNode("cursor")->SetHidden(1);
    m_panel.mode = PANEL_NONE;
    m_panel.idleFrames = 0;
    if (UsesJapaneseButtons()) {
        RCPtr<CNode> node;
        node =
            m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])->fn_8003CBEC()->GetNode("select_button");
        node->SetPattern(3);
        node =
            m_tours.GetTour(s_tourNames[TOUR_SELECT_MODE])->fn_8003CBEC()->GetNode("exit_button");
        node->SetPattern(3);
    }
}

/* Starts the selected stage (name inferred): expert picks GetRouteBoss's table, extra
 * GetFinalStage's, otherwise GetRouteStage's. Unchecked contract: the selection names an occupied
 * cell in the chosen table (0..9 for GetFinalStage; 8 of 30 story cells and 23 of 30 boss cells are
 * empty even without filtering). */
void Phase::phaseImpl::StartSelectedStage() {
    /* The original reads the story stage's column and row through a reference that it takes here
     * and the other values directly (USA (GUPE8P) 0x802C4348 and 0x802C4360; the PS2 release
     * (SLUS-21261) does the same, 0x5A3E44 and 0x5A3E68). */
    const SelectValues &settings = s_settings.Get();
    UnkObject_801E59B8::Instance()->SetNextMode(UnkObject_801E59B8::MODE_STAGESEQUENCE);
    StageSequence::Manager::SetNextMode(StageSequence::Manager::MODE_ONCE);
    const StageInfo *record;
    if (s_settings.Get().expert) {
        record = StageInfoTable::Instance()->GetRecord(
            GetRouteBoss(settings.column, settings.row, false));
    } else if (s_settings.Get().extra) {
        record = StageInfoTable::Instance()->GetRecord(GetFinalStage(s_settings.Get().slot, false));
    } else {
        record = StageInfoTable::Instance()->GetRecord(
            GetRouteStage(settings.column, settings.row, false));
    }
    g_stageSequenceArgs.m_onceStageNumber = record->stageNumber;
    g_gameState.sequence.Reset();
    Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

bool Phase::Draw() {
    return m_impl->Draw();
}

} // namespace SelectMode
} // namespace AdvReal
