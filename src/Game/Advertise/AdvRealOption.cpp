/* AdvReal::Option::Phase (file name inferred from the namespace/class name): the options menu of
 * the title screen. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Advertise/AdvRealOption.h"
#include "Game/Advertise/AdvCsdEffect.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/System/Render.h"
#include "Game/SaveCycle/SaveCycle.h"
#include "Game/System/Singleton.h"
#include "Game/System/TCsdSystem.h"
#include "Game/Common/TGameDefaultParam.h"
#include "Game/Event/TPjsSceneTour.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Advertise/MenuSettings.h"
#include "Game/Common/SaveData.h"
#include "Game/Advertise/CsdProjectCache.h"
#include "Game/Advertise/AdvModeManager.h"
#include "Game/Advertise/LoadingCsdProject.h"
#include "Game/Advertise/AdvMessageManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Peripheral/VibrationRequest.h"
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
using SonicteamUSA::System::Fade::FadeManager;

namespace AdvReal {
namespace Option {

/* The rows of the menu, in the order of s_rows (names inferred from the row nodes). An enum also as
 * the type of s_grid and of the rows passed on: the PS2 release (SLUS-21261) keeps them in one
 * signed byte. */
enum RowId {
    kRowNone = -1,
    kRowSound,
    kRowVibe,
    kRowSystem,
    kRowSubtitle,
    kRowLoad,
    kRowAudio,
    kRowCount
};

static const char *s_projectName = "csdFiles/Options";
/* Scene indices into s_sceneNames (names from the CSD scene strings; the project spells the first
 * "backgound"). */
enum Scene { SCENE_BACKGROUND = 0, SCENE_MENU = 1, SCENE_FONT_NULL = 2, SCENE_COUNT = 3 };

/* The scenes of the project: the background, the menu and the choice text. */
static const char *const s_sceneNames[SCENE_COUNT] = {"backgound", "menu", "fontnull"};

/* The text ids that each row offers (the Sound row's list is built at run time from the BGM that
 * the save data has unlocked, see OptionValues::LoadFromGameState). */
static const int s_audioChoices[2] = {0x151F, 0x1520};
static const int s_subtitleChoices[6] = {0x151F, 0x1520, 0x1521, 0x1523, 0x1522, 0x1524};
/* No code reads this list in any release; it is the subtitle list without its first entry. */
static const int s_unusedChoices[5] = {0x1520, 0x1521, 0x1523, 0x1522, 0x1524};
static const int s_vibeChoices[2] = {0x1526, 0x1527};
static const int s_systemChoices[3] = {0x1529, 0x152A, 0x152B};
static const int s_loadChoices[1] = {0x1528};

/* One row of the menu (member names inferred from their use). */
struct Row {
    /* 0x00 */ const char *node;   /* the motion of the "menu" scene that selects the row */
    /* 0x04 */ int title;          /* text id of the row's title */
    /* 0x08 */ const char *box;    /* the node of the "menu" scene the title is drawn at */
    /* 0x0C */ const int *choices; /* text ids of the choices */
    /* 0x10 */ int count;          /* number of choices */
};
CHECK_SIZEOF(Row, 0x14);

static Row s_rows[kRowCount] = {
    {"Sound", 0x138B, "Null_box", NULL, 0},
    {"Vibe", 0x1647, "Null_box", s_vibeChoices, 2},
    {"System", 0x138C, "Null_box", s_systemChoices, 3},
    {"Subtitle", 0x138A, "Null_box", s_subtitleChoices, 6},
    {"Load", 0x138E, "Null_box", s_loadChoices, 1},
    {"Audio", 0x1389, "Null_box", s_audioChoices, 2},
};

/* The nodes of the "fontnull" scene that show the seven visible choices of a row. */
static const char *s_textNodes[7] = {"text1", "text2", "text3", "text4", "text5", "text6", "text7"};

/* The row at each place of the 3 x 2 grid of the menu (none is empty). */
static const RowId s_grid[3][2] = {
    {kRowSound, kRowVibe}, {kRowSystem, kRowSubtitle}, {kRowLoad, kRowAudio}};

/* The values of the options menu (struct and member names inferred). */
struct OptionValues {
    /* Reads the values from g_gameState and builds the Sound row's list. Inline (inferred): its
     * copy stands behind its first caller UpdateLoadSave, and the PS2 release expands it there
     * (0x59C690). */
    void LoadFromGameState(bool languageOffset);
    /* The row at the selected place of s_grid.
     *
     * Matching workaround: this inline function is inferred, its name included; no release has a
     * copy of it. UpdateEdit keeps the row in the register of an inline function's result (USA
     * (GUPE8P) 0x802B9274). The row gets another register in every form that reads the table in
     * UpdateEdit itself: into an int, an unsigned int or a RowId, through a reference or a pointer
     * to the values, or with the two places in variables first. The result is an int, as the PS2
     * release (SLUS-21261) has it in UpdateEdit (0x59CA30). The other places that use the row
     * have it as the one-byte enum there (0x59BED0, 0x59C024 and 0x59D144) and read the table
     * themselves. Revisit when the original's access to s_grid is known. */
    int GetSelectedRow() const {
        return s_grid[gridRow][gridCol];
    }
    /* Frees the Sound row's list. Matching workaround: an inferred inline member (name inferred).
     * The destructor calls the settings' getter (USA (GUPE8P) 0x802B9CB8) but does not use its
     * result: the getter is the object expression of an inline call. Revisit when a release with a
     * copy turns up. */
    void FreeSoundChoices() {
        if (s_rows[kRowSound].choices) {
            delete[] s_rows[kRowSound].choices;
            s_rows[kRowSound].choices = NULL;
        }
    }

    /* 0x00 */ int gridRow; /* the selected place of s_grid */
    /* 0x04 */ int gridCol;
    /* 0x08 */ int first[kRowCount]; /* each row's first visible choice */
    /* 0x20 */ int value[kRowCount]; /* each row's selected choice */
};
CHECK_SIZEOF(OptionValues, 0x38);

inline void OptionValues::LoadFromGameState(bool languageOffset) {
    value[kRowAudio] = g_gameState.languageSettings.voiceLanguage;
    value[kRowVibe] = !g_gameState.optionFlags.IsRumbleEnabled();
    value[kRowSound] = 0;
    if (languageOffset) {
        value[kRowSubtitle] = g_gameState.languageSettings.language - 1;
    } else {
        value[kRowSubtitle] = g_gameState.languageSettings.language;
    }
    value[kRowLoad] = 0;
    switch (g_gameState.soundMode.mode) {
    case SOUND_MODE_STEREO:
        value[kRowSystem] = 0;
        break;
    case SOUND_MODE_MONO:
        value[kRowSystem] = 1;
        break;
    case SOUND_MODE_SURROUND:
        value[kRowSystem] = 2;
        break;
    }
    first[kRowAudio] = 0;
    first[kRowVibe] = 0;
    first[kRowSound] = 0;
    first[kRowSubtitle] = 0;
    first[kRowLoad] = 0;
    first[kRowSystem] = 0;

    SaveData *save = SaveData::Instance();
    int bgm;
    s_rows[kRowSound].count = 0;
    for (bgm = 0; bgm < SaveData::Instance()->GetAudioCount(); bgm++) {
        if (save->m_current.game.audioFlags.Test(bgm)) {
            s_rows[kRowSound].count++;
        }
    }
    FreeSoundChoices();
    if (s_rows[kRowSound].count != 0) {
        int *choices = new int[s_rows[kRowSound].count];
        int index;
        for (bgm = 0, index = 0; bgm < SaveData::Instance()->GetAudioCount(); bgm++) {
            if (save->m_current.game.audioFlags.Test(bgm)) {
                choices[index] = bgm + 0x17D4;
                index++;
            }
        }
        s_rows[kRowSound].choices = choices;
    }
}

static MenuSettings<OptionValues> s_settings;
CHECK_SIZEOF(MenuSettings<OptionValues>, 0x78);

class Phase::phaseImpl {
  public:
    /* Menu state (names inferred from the per-state update functions). */
    enum State {
        STATE_LOAD,
        STATE_BROWSE,
        STATE_EDIT,
        STATE_APPLY,
        STATE_LOAD_SAVE,
        STATE_CLOSE,
        STATE_FAILED
    };

    /* Sub-step within the current state (names inferred; one byte at offset 2 in the PS2 release
     * (SLUS-21261) at 0x59D6BC and 0x59D6C4). */
    enum Step { STEP_0 = 0, STEP_1 = 1, STEP_2 = 2, STEP_3 = 3 };

    phaseImpl();
    ~phaseImpl();
    bool Update();
    bool Draw();
    void ChangeState(State state, bool restart);
    void UpdateLoad();
    void UpdateBrowse();
    void UpdateEdit();
    void UpdateLoadSave();
    void UpdateApply();
    void UpdateClose();
    void DrawChoices(RowId row, bool editing);
    /* Whether the cursor can go to a place of s_grid. The name is inferred; the North American
     * Xbox release has a copy of the function (0x28DAD0), called four times as here. */
    bool IsSelectable(int gridCol, int gridRow) const {
        if (m_noAudio && gridRow * 2 + gridCol == kRowAudio) {
            return false;
        }
        if (m_noSubtitle && gridRow * 2 + gridCol == kRowSubtitle) {
            return false;
        }
        if (s_grid[gridRow][gridCol] == kRowNone) {
            return false;
        }
        return true;
    }
    bool LoadProject();
    bool AreSettingsChanged();
    void ApplySettings();
    void StartScenes();

    /* 0x00 */ State m_state;
    /* Unused State slot matching AdvReal::Title::Phase::phaseImpl::m_nextState (one byte at 0x01
     * in the PS2 release (SLUS-21261), placing m_step at 0x02 at 0x59D6BC and sizeof at 0x30). */
    /* 0x04 */ State field_0x4;
    /* 0x08 */ Step m_step;
    /* 0x0C */ Chao::CSD::CProject *m_project;
    /* 0x10 */ TPjsSceneTourList m_tours;
    /* 0x1C */ bool m_busy; /* the last result of m_tours.Update */
    /* 0x1D */ u8 field_0x1D;
    /* 0x1E */ bool m_ready; /* the menu scene is ready this step */
    /* 0x20 */ SaveCycle::CycleTask *m_saveTask;
    /* 0x24 */ bool m_noSubtitle;
    /* 0x25 */ bool m_languageOffset; /* the Subtitle row counts from language 1 */
    /* 0x26 */ bool m_noAudio;
    /* 0x28 */ boost::shared_ptr<AdvCsdEffect> m_effect;
    /* 0x30 */ bool m_bgmPlaying; /* the Sound row is playing a BGM */
    /* 0x31 */ bool m_applied;
    /* 0x34 */ int m_repeatDelay;
};
CHECK_SIZEOF(Phase::phaseImpl, 0x38);

Phase::phaseImpl::phaseImpl()
    : m_state(STATE_LOAD), m_ready(false), m_noSubtitle(false), m_languageOffset(false),
      m_noAudio(false), m_bgmPlaying(false), m_applied(false) {
    FadeIn(TRUE, 0.0f);
    m_noAudio = true;
    s_settings.Get().LoadFromGameState(m_languageOffset);
    s_settings.Commit();
}

Phase::phaseImpl::~phaseImpl() {
    s_settings.Get().FreeSoundChoices();
}

/* Runs the step of the state, then updates the scenes and the effect; always returns true.
 * Unchecked contract: m_effect must exist. When the project fails to load, UpdateLoad enters
 * STATE_FAILED without creating m_effect (LoadProject returns false first), and the m_effect call
 * at the end of that same step goes through an empty pointer. No state handles STATE_FAILED
 * afterwards; this is the shipped control flow. */
bool Phase::phaseImpl::Update() {
    m_ready = false;
    switch (m_state) {
    case STATE_LOAD:
        UpdateLoad();
        break;
    case STATE_BROWSE:
        UpdateBrowse();
        break;
    case STATE_EDIT:
        UpdateEdit();
        break;
    case STATE_APPLY:
        UpdateApply();
        break;
    case STATE_LOAD_SAVE:
        UpdateLoadSave();
        break;
    case STATE_CLOSE:
        UpdateClose();
        break;
    }
    m_busy = m_tours.Update();
    m_effect->Update();
    return true;
}

/* Enters state at step 0 when restart is true, otherwise at step 1, and asks for a redraw. */
void Phase::phaseImpl::ChangeState(State state, bool restart) {
    m_state = state;
    if (restart) {
        m_step = STEP_0;
    } else {
        m_step = STEP_1;
    }
    s_settings.RequestRedraw();
}

/* Loads the project and opens the menu (STATE_BROWSE), or fails (STATE_FAILED). */
void Phase::phaseImpl::UpdateLoad() {
    if (LoadProject()) {
        StartScenes();
        m_tours.GetTour(s_sceneNames[SCENE_BACKGROUND])
            ->AddMotion("BGOpen", TPjsSceneTour::REPEAT_ONCE);
        m_tours.GetTour(s_sceneNames[SCENE_MENU])
            ->AddMotion("MenuOpen", TPjsSceneTour::REPEAT_ONCE);
        ChangeState(STATE_BROWSE, true);
    } else {
        ChangeState(STATE_FAILED, true);
    }
}

/* Browses the grid with directional buttons, edits the row with decide and closes with cancel;
 * when the selection or the state has changed, moves the menu to the selected row and commits. */
void Phase::phaseImpl::UpdateBrowse() {
    if (m_tours.GetTour(s_sceneNames[SCENE_MENU])->IsFinished() &&
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->IsHidden()) {
        m_ready = true;
        if (IsMenuButtonPressed(MENU_BUTTON_UP, 4)) {
            /* Matching workaround: a local reference in this branch only. Here the original
             * computes the address of the settings by itself (USA (GUPE8P) 0x802B969C), in the next
             * branch with the first load (0x802B9778). The North American Xbox release differs
             * here, too: only in this branch it keeps the row in a register across the call of
             * IsSelectable (0x28DEA9). Revisit when the original's form of this branch is known. */
            const OptionValues &current = s_settings.Get();
            if (current.gridRow > 0) {
                if (IsSelectable(current.gridCol, current.gridRow - 1)) {
                    s_settings.Get().gridRow--;
                    AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
                }
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_DOWN, 4)) {
            if (s_settings.Get().gridRow < 2) {
                if (IsSelectable(s_settings.Get().gridCol, s_settings.Get().gridRow + 1)) {
                    s_settings.Get().gridRow++;
                    AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
                }
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_LEFT, 4)) {
            if (s_settings.Get().gridCol > 0) {
                if (IsSelectable(s_settings.Get().gridCol - 1, s_settings.Get().gridRow)) {
                    s_settings.Get().gridCol--;
                    AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
                }
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_RIGHT, 4)) {
            if (s_settings.Get().gridCol < 1) {
                if (IsSelectable(s_settings.Get().gridCol + 1, s_settings.Get().gridRow)) {
                    s_settings.Get().gridCol++;
                    AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
                }
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 4)) {
            ChangeState(STATE_EDIT, true);
            AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
        } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4)) {
            ChangeState(STATE_CLOSE, true);
            AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, NULL);
        }

        if (s_settings.IsChanged()) {
            RowId row = s_grid[s_settings.Get().gridRow][s_settings.Get().gridCol];
            m_tours.GetTour(s_sceneNames[SCENE_MENU])->Stop();
            m_tours.GetTour(s_sceneNames[SCENE_MENU])
                ->AddMotion(s_rows[row].node, TPjsSceneTour::REPEAT_ONCE);
            s_settings.Commit();
        }
    }
}

/* Edits the selected row: up and down step its choice (repeating while held, two steps apart);
 * decide confirms (the Sound row plays the chosen BGM, the Load row loads the save data, other
 * rows apply a change), cancel returns to STATE_BROWSE. */
void Phase::phaseImpl::UpdateEdit() {
    int row = s_settings.Get().GetSelectedRow();
    if (!m_tours.GetTour(s_sceneNames[SCENE_MENU])->IsFinished()) {
        return;
    }
    m_ready = true;
    if (m_repeatDelay != 0) {
        m_repeatDelay--;
        return;
    }

    if (IsMenuButtonRepeated(MENU_BUTTON_UP, 4)) {
        if (s_settings.Get().value[row] > 0) {
            s_settings.Get().value[row]--;
            m_repeatDelay = 2;
            AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
            if (s_settings.Get().value[row] < s_settings.Get().first[row]) {
                s_settings.Get().first[row] = s_settings.Get().value[row];
            }
        }
    } else if (IsMenuButtonRepeated(MENU_BUTTON_DOWN, 4)) {
        if (s_settings.Get().value[row] < s_rows[row].count - 1) {
            s_settings.Get().value[row]++;
            m_repeatDelay = 2;
            AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
            if (s_settings.Get().value[row] > s_settings.Get().first[row] + 6) {
                s_settings.Get().first[row] = s_settings.Get().value[row] - 6;
            }
        }
    } else if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 4)) {
        switch (row) {
        case kRowLoad:
            ChangeState(STATE_LOAD_SAVE, true);
            AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
            break;
        case kRowSound: {
            int bgm;
            int index = 0;
            SaveData *save = SaveData::Instance();
            for (bgm = 0; bgm < SaveData::Instance()->GetAudioCount(); bgm++) {
                if (save->m_current.game.audioFlags.Test(bgm)) {
                    if (index == s_settings.Get().value[row]) {
                        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()
                            ->SelectBgm(AdvBgmSelector::BGM_NONE);
                        AudioManager::Instance()->PlayBGM(SaveData::Instance()->GetAudioName(bgm));
                        m_bgmPlaying = true;
                    }
                    index++;
                }
            }
            break;
        }
        case kRowVibe:
        case kRowSystem:
        case kRowAudio:
            if (AreSettingsChanged()) {
                ApplySettings();
                AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
                ChangeState(STATE_BROWSE, true);
            }
            break;
        case kRowSubtitle:
            if (AreSettingsChanged()) {
                ChangeState(STATE_APPLY, true);
                FadeOut(FALSE, TRUE, 1.0f);
                AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
            }
            break;
        }
    } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4)) {
        if (m_bgmPlaying) {
            Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
                AdvBgmSelector::BGM_MENU);
            m_bgmPlaying = false;
        }
        s_settings.Cancel();
        ChangeState(STATE_BROWSE, true);
        AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, NULL);
    }
}

/* Loads the save data (STATE_LOAD_SAVE): when the loaded subtitle language differs, applies it
 * across a fade (STATE_APPLY); otherwise commits and returns to browsing. */
void Phase::phaseImpl::UpdateLoadSave() {
    switch (m_step) {
    case STEP_0:
        m_saveTask = new SaveCycle::CycleTask(
            RenderLevelManager::Instance()->GetLevel(RenderLevel_OnFade), SaveCycle::MODE_LOAD);
        m_step = STEP_1;
        break;
    case STEP_1:
        if (m_saveTask->IsCycleFinished()) {
            m_saveTask->Finish();
            Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
                AdvBgmSelector::BGM_MENU);
            OptionValues &current = s_settings.Get();
            current.LoadFromGameState(m_languageOffset);
            if (current.value[kRowSubtitle] != s_settings.m_committed.value[kRowSubtitle]) {
                ChangeState(STATE_APPLY, true);
                FadeOut(FALSE, TRUE, 1.0f);
            } else {
                s_settings.Commit();
                ChangeState(STATE_BROWSE, true);
            }
        }
        break;
    }
}

/* Applies a changed text language while the screen is black (STATE_APPLY), commits the settings,
 * then fades back in and returns to browsing. */
void Phase::phaseImpl::UpdateApply() {
    m_ready = true;
    switch (m_step) {
    case STEP_0:
        if (GetFadeState() == FadeManager::STATE_COVERED &&
            Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->IsHidden()) {
            m_step = STEP_1;
        }
        break;
    case STEP_1:
        ApplySettings();
        s_settings.Commit();
        m_step = STEP_3;
        FadeIn(TRUE, 0.0f);
        break;
    case STEP_2:
        if (m_saveTask->IsCycleFinished()) {
            m_saveTask->Finish();
            FadeIn(TRUE, 0.0f);
            m_step = STEP_3;
        }
        break;
    case STEP_3:
        if (GetFadeState() == FadeManager::STATE_CLEAR) {
            ChangeState(STATE_BROWSE, true);
        }
        break;
    }
}

/* Closes the menu (STATE_CLOSE): plays the closing motions, runs a mode-2 save cycle when
 * OptionFlags::canSave is set, fades in and requests MODE_TITLE. */
void Phase::phaseImpl::UpdateClose() {
    switch (m_step) {
    case STEP_0:
        m_tours.GetTour(s_sceneNames[SCENE_BACKGROUND])
            ->AddMotion("BGClose", TPjsSceneTour::REPEAT_ONCE);
        m_tours.GetTour(s_sceneNames[SCENE_MENU])
            ->AddMotion("MenuClose", TPjsSceneTour::REPEAT_ONCE);
        m_step = STEP_1;
        break;
    case STEP_1:
        if (!m_busy) {
            if (g_gameState.optionFlags.canSave) {
                m_saveTask = new SaveCycle::CycleTask(
                    RenderLevelManager::Instance()->GetLevel(RenderLevel_OnFade),
                    SaveCycle::MODE_SAVE);
                m_step = STEP_2;
            } else {
                m_step = STEP_3;
                FadeIn(TRUE, 0.0f);
            }
        }
        break;
    case STEP_2:
        if (m_saveTask->IsCycleFinished()) {
            m_saveTask->Finish();
            FadeIn(TRUE, 0.0f);
            m_step = STEP_3;
        }
        break;
    case STEP_3:
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_TITLE);
        break;
    }
}

/* Draws the title of the selected row at its box and the row's choices. Returns false while the
 * project is not registered or has no texture list. Requires the first Update step to have
 * written m_project, which is passed to Contains before anything checks it. */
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
    case STATE_BROWSE: {
        RowId row = s_grid[s_settings.Get().gridRow][s_settings.Get().gridCol];
        RCPtr<CNode> box =
            m_tours.GetTour(s_sceneNames[SCENE_MENU])->GetScene()->GetNode(s_rows[row].box);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->SetColor(
            AdvMessageManager::COLOR_WHITE, 1.0f);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->DrawAtNode(
            s_rows[row].title, 1, box, false);
        DrawChoices(row, false);
        break;
    }
    case STATE_EDIT:
    case STATE_APPLY: {
        RowId row = s_grid[s_settings.Get().gridRow][s_settings.Get().gridCol];
        RCPtr<CNode> box =
            m_tours.GetTour(s_sceneNames[SCENE_MENU])->GetScene()->GetNode(s_rows[row].box);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->SetColor(
            AdvMessageManager::COLOR_WHITE, 1.0f);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->DrawAtNode(
            s_rows[row].title, 1, box, false);
        DrawChoices(row, true);
        break;
    }
    }
    return true;
}

/* Draws the visible choices of row at the "fontnull" text nodes, the selected one in colour 2,
 * at full alpha while editing and half alpha otherwise. Only draws while the menu is ready. */
void Phase::phaseImpl::DrawChoices(RowId row, bool editing) {
    if (m_ready) {
        const Row &entry = s_rows[row];
        float alpha;
        if (editing) {
            alpha = 1.0f;
        } else {
            alpha = 0.5f;
        }
        for (int i = 0; i < entry.count; i++) {
            if (i < s_settings.Get().first[row]) {
                continue;
            }
            if (i > s_settings.Get().first[row] + 6) {
                break;
            }
            RCPtr<CNode> node = m_tours.GetTour(s_sceneNames[SCENE_FONT_NULL])
                                    ->GetScene()
                                    ->GetNode(s_textNodes[i - s_settings.Get().first[row]]);
            if (i == s_settings.Get().value[row]) {
                Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()
                    ->SetColor(AdvMessageManager::COLOR_YELLOW, alpha);
            } else {
                Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()
                    ->SetColor(AdvMessageManager::COLOR_WHITE, alpha);
            }
            Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->DrawAtNode(
                entry.choices[i], 1, node, false);
            Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->SetColor(
                AdvMessageManager::COLOR_WHITE, 1.0f);
        }
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->SetColor(
            AdvMessageManager::COLOR_WHITE, 1.0f);
    }
}

/* Loads the project, creates the tours of its three scenes and the effect of its scene list;
 * returns whether the project loaded (the tour creation's result is not checked). */
bool Phase::phaseImpl::LoadProject() {
    m_project =
        Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Load(s_projectName);
    if (m_project) {
        RCPtr<CSceneList> scenes = m_project->CreateScenes(0);
        m_tours.AddScenes(scenes, s_sceneNames, SCENE_COUNT);
        m_tours.SetVisible(s_sceneNames[SCENE_BACKGROUND], true);
        m_tours.SetVisible(s_sceneNames[SCENE_MENU], true);
        m_effect = boost::shared_ptr<AdvCsdEffect>(new AdvCsdEffect(scenes));
        return true;
    }
    return false;
}

/* Whether the Audio, Vibe, Subtitle or System value differs from the committed one. */
bool Phase::phaseImpl::AreSettingsChanged() {
    OptionValues &current = s_settings.Get();
    OptionValues &committed = s_settings.m_committed;

    if (current.value[kRowAudio] != committed.value[kRowAudio]) {
        return true;
    }
    if (current.value[kRowVibe] != committed.value[kRowVibe]) {
        return true;
    }
    if (current.value[kRowSubtitle] != committed.value[kRowSubtitle]) {
        return true;
    }
    if (current.value[kRowSystem] != committed.value[kRowSystem]) {
        return true;
    }
    return false;
}

/* Applies the changed values: the voice language, the rumble option, the text language (which
 * reloads the project's texture list and the message data) and the sound mode, then copies the
 * options to the save data and commits. */
void Phase::phaseImpl::ApplySettings() {
    OptionValues &current = s_settings.Get();
    OptionValues &committed = s_settings.m_committed;

    if (current.value[kRowAudio] != committed.value[kRowAudio]) {
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_NONE);
        g_gameState.languageSettings.SetVoiceLanguage(
            static_cast<Language>(current.value[kRowAudio]), false);
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_MENU);
    }
    if (current.value[kRowVibe] != committed.value[kRowVibe]) {
        g_gameState.optionFlags.SetRumbleEnabled(current.value[kRowVibe] == 0);
        Vibration::Start(4, Vibration::PAD_ALL);
    }
    if (current.value[kRowSubtitle] != committed.value[kRowSubtitle]) {
        if (m_languageOffset) {
            Language language = static_cast<Language>(current.value[kRowSubtitle] + 1);
            g_textLanguage = language;
            g_gameState.languageSettings.language = language;
        } else {
            g_textLanguage = static_cast<Language>(current.value[kRowSubtitle]);
            g_gameState.languageSettings.language =
                static_cast<Language>(current.value[kRowSubtitle]);
        }
        Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->ReloadTexList(
            m_project, s_projectName);
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Unload();
        Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Load();
    }
    if (current.value[kRowSystem] != committed.value[kRowSystem]) {
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_NONE);
        switch (current.value[kRowSystem]) {
        case 0:
            g_gameState.soundMode.SetMode(SOUND_MODE_STEREO);
            break;
        case 1:
            g_gameState.soundMode.SetMode(SOUND_MODE_MONO);
            break;
        case 2:
            g_gameState.soundMode.SetMode(SOUND_MODE_SURROUND);
            break;
        }
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_MENU);
    }

    SaveData *save = SaveData::Instance();
    if (save) {
        save->m_current.system.language = g_gameState.languageSettings.language;
        save->m_current.system.voiceLanguage = g_gameState.languageSettings.voiceLanguage;
        save->m_current.system.soundMode = g_gameState.soundMode.mode;
        save->m_current.system.isRumbleEnabled = g_gameState.optionFlags.IsRumbleEnabled();
    }
    committed = current;
    m_applied = true;
#if !defined(VERSION_GUPE8P)
    Singleton<LoadingCsdProject, CreateStatic<LoadingCsdProject> >::Instance()->Unload();
    Singleton<LoadingCsdProject, CreateStatic<LoadingCsdProject> >::Instance()->Load();
#endif
}

/* Starts the scenes, hides the icons of the disabled rows and, when UsesJapaneseButtons is true
 * (never), sets pattern 3 on the select and exit buttons. */
void Phase::phaseImpl::StartScenes() {
    m_tours.Stop();
    if (m_noAudio) {
        RCPtr<CNode> node =
            m_tours.GetTour(s_sceneNames[SCENE_MENU])->GetScene()->GetNode("icn_audio");
        node->SetHidden(1);
    }
    if (m_noSubtitle) {
        RCPtr<CNode> node =
            m_tours.GetTour(s_sceneNames[SCENE_MENU])->GetScene()->GetNode("icn_subtitle");
        node->SetHidden(1);
    }
    if (UsesJapaneseButtons()) {
        RCPtr<CNode> node;
        node = m_tours.GetTour(s_sceneNames[SCENE_MENU])->GetScene()->GetNode("select_btn");
        node->SetPattern(3);
        node = m_tours.GetTour(s_sceneNames[SCENE_MENU])->GetScene()->GetNode("exit_btn");
        node->SetPattern(3);
    }
    m_repeatDelay = 0;
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

bool Phase::Draw() {
    return m_impl->Draw();
}

} // namespace Option
} // namespace AdvReal
