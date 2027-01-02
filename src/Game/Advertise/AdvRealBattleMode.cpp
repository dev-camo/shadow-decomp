/* AdvReal::BattleMode::Phase (file name inferred from the namespace/class name): the two player
 * battle menu. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Advertise/AdvRealBattleMode.h"
#include "Game/CSD/csdmNode.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/System/Singleton.h"
#include "Game/Stage/StageManager.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/Common/CharacterId.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/Advertise/MenuSettings.h"
#include "Game/Common/SystemModeManager.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Advertise/AdvCsdProjectCache.h"
#include "Game/Advertise/AdvModeManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"

#include "Game/Advertise/MenuInput.h"
#include "Game/Advertise/fn_802C8308.h"
#include <dolphin/types.h>
#include "layout_check.h"

using Chao::CSD::CNode;
using Chao::CSD::CScene;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;
using SonicteamUSA::System::Fade::FadeManager;

namespace AdvReal {
namespace BattleMode {

/* The menu selections (struct and member names inferred). */
struct BattleValues {
    /* The character box (0 to 5, s_boxNames) under each player's cursor. */
    /* 0x0 */ int cursor[2];
    /* 0 for three matches, 1 to 3 for one match on that stage (meaning inferred; 32-bit int in
     * the PS2 release (SLUS-21261) at 0x5A90FC). */
    /* 0x8 */ int matchOption;
};
CHECK_SIZEOF(BattleValues, 0xC);
CHECK_SIZEOF(MenuSettings<BattleValues>, 0x20);

class Phase::phaseImpl {
  public:
    /* Menu state (names inferred from the per-state update functions; one byte in the PS2 release
     * (SLUS-21261) at 0x5AC4C4 and 0x5AC57C). */
    enum State {
        STATE_LOAD = 0,
        STATE_CHARACTER_SELECT = 1,
        STATE_MATCH_SELECT = 2,
        STATE_CLOSE = 3,
        STATE_FAILED = 4
    };

    /* Sub-step within the current state (names inferred; one byte at offset 2 in the PS2 release
     * (SLUS-21261) at 0x5AC4CC and 0x5AC4D4). */
    enum Step { STEP_0 = 0, STEP_1 = 1, STEP_2 = 2, STEP_3 = 3, STEP_4 = 4, STEP_5 = 5 };

    phaseImpl();
    ~phaseImpl();
    bool Update();
    bool Draw();
    void ChangeState(State state, bool restart);
    bool LoadProject();
    void StartScenes();
    bool UpdateLoad();
    bool UpdateCharacterSelect();
    bool UpdateMatchSelect();
    bool UpdateClose();
    bool MoveCursor(int *cursor, u32 pad);
    void UpdateDisplay();
    void StartSingleMatch();
    void StartThreeMatches();

    /* 0x00 */ State m_state;
    /* Unused State slot matching AdvReal::Title::Phase::phaseImpl::m_nextState (one byte at 0x01
     * in the PS2 release (SLUS-21261), placing m_step at 0x02 at 0x5AC4CC and m_settings at
     * 0x04). */
    /* 0x04 */ State field_0x4;
    /* 0x08 */ Step m_step;
    /* 0x0C */ MenuSettings<BattleValues> m_settings;
    /* 0x2C */ Chao::CSD::CProject *m_project;
    /* 0x30 */ u8 field_0x30[0x34 - 0x30];
    /* The advertise mode that AdvModeManager switches to when the menu is left (name inferred;
     * 32-bit int in the PS2 release (SLUS-21261) at 0x5A9E14). */
    /* 0x34 */ int m_nextMode;
    /* The last player whose box is marked as taken (name inferred from UpdateDisplay). */
    /* 0x38 */ int m_activePlayer;
    /* 0x3C */ bool m_selectShown; /* the arena's "Select" motion has started (name inferred) */
    /* Seconds left before the character select goes on (name inferred). */
    /* 0x40 */ float m_wait;
    /* 0x44 */ int field_0x44;
    /* 0x48 */ int field_0x48;
};
CHECK_SIZEOF_GC(Phase::phaseImpl, 0x4C);
CHECK_SIZEOF_PS2(Phase::phaseImpl, 0x44);

static const char *s_projectName = "csdFiles/BattleMode";

/* The numbers of the three stages for two players. StartThreeMatches writes them to
 * g_stageSequenceArgs.m_battleThreeStageNumbers, and StartSingleMatch picks one of them for
 * m_battleOnceStageNumber (passed to StageManager in StageSequencePlay2POnce and
 * StageSequencePlay2PThree; name inferred). */
static const int s_stageNumbers[3] = {800, 801, 802};

Phase::phaseImpl::phaseImpl() : m_state(STATE_LOAD) {
    m_project = NULL;
    FadeIn(TRUE, 0.0f);
    field_0x48 = 0;
    field_0x44 = 0;
}

Phase::phaseImpl::~phaseImpl() {
    Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
        AdvBgmSelector::BGM_NONE);
    if (Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Contains(
            m_project)) {
        m_project->RemoveAllScenes();
        m_project->Update();
    }
}

/* Runs the step of the state, then updates the project; returns the step's result. */
bool Phase::phaseImpl::Update() {
    bool result = false;
    switch (m_state) {
    case STATE_LOAD:
        result = UpdateLoad();
        break;
    case STATE_CHARACTER_SELECT:
        result = UpdateCharacterSelect();
        break;
    case STATE_MATCH_SELECT:
        result = UpdateMatchSelect();
        break;
    case STATE_CLOSE:
        result = UpdateClose();
        break;
    }
    if (Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Contains(
            m_project)) {
        m_project->Update();
    }
    return result;
}

/* Draws the project; returns true. */
bool Phase::phaseImpl::Draw() {
    if (Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Contains(
            m_project)) {
        m_project->Draw();
    }
    return true;
}

/* Enters a state; the step starts at 0 when restarting, otherwise at 1 (name inferred). */
void Phase::phaseImpl::ChangeState(State state, bool restart) {
    m_state = state;
    if (restart) {
        m_step = STEP_0;
    } else {
        m_step = STEP_1;
    }
    m_settings.RequestRedraw();
}

/* Loads the project; false when it is not loaded (name inferred). The scene list it fetches is
 * released unused. */
bool Phase::phaseImpl::LoadProject() {
    m_project =
        Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Load(s_projectName);
    if (m_project) {
        RCPtr<CSceneList> scenes = m_project->CreateScenes(0);
        return true;
    }
    return false;
}

/* Opens the menu: takes the cursors from the two characters in g_gameState.sequence, plays the
 * opening motions and leaves the selection scenes at the end of their closing motions (name
 * inferred). Unchecked contract: the project is loaded (UpdateLoad calls this only after
 * LoadProject succeeds), and both characters are in CHARACTER_SHADOW to
 * CHARACTER_2P_CANNON_GREEN (the 2P stage starters store the first two), so that the cursors index
 * s_boxNames in UpdateDisplay. */
void Phase::phaseImpl::StartScenes() {
    m_settings.m_returnState = -1;
    m_settings.Get().cursor[0] = g_gameState.sequence.characters[0] - CHARACTER_SHADOW;
    m_settings.Get().cursor[1] = g_gameState.sequence.characters[1] - CHARACTER_SHADOW;
    m_settings.Get().matchOption = 0;

    RCPtr<CScene> scene = m_project->GetScene("Kazari");
    scene->SetMotion("CharaOpen");
    scene->SetFrame(scene->GetMotionStart("CharaOpen"));
    scene->SetSpeed(1.0f);
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->Resume();

    scene = m_project->GetScene("Buttons");
    if (UsesJapaneseButtons()) {
        RCPtr<CNode> node;
        node = scene->GetNode("select_button");
        node->SetPattern(3);
        node = scene->GetNode("back_button");
        node->SetPattern(3);
    }
    scene->SetMotion("ButtonsOpen");
    //! @bug The start frame is read from "ButtonOpen", not the "ButtonsOpen" motion just set.
    scene->SetFrame(scene->GetMotionStart("ButtonOpen"));
    scene->SetSpeed(1.0f);
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->Resume();

    scene = m_project->GetScene("Arena");
    scene->SetMotion("ArenaOpen");
    scene->SetFrame(scene->GetMotionStart("ArenaOpen"));
    scene->SetSpeed(-1.0f);
    scene->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);

    scene = m_project->GetScene("1PCharaSelect");
    scene->SetMotion("1PClose");
    scene->SetFrame(scene->GetMotionEnd("1PClose"));
    scene->SetSpeed(1.0f);
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->Resume();

    scene = m_project->GetScene("2PCharaSelect");
    scene->SetMotion("2PClose");
    scene->SetFrame(scene->GetMotionEnd("2PClose"));
    scene->SetSpeed(1.0f);
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->Resume();

    scene = m_project->GetScene("Cursor1P");
    scene->SetMotion("Close");
    scene->SetFrame(scene->GetMotionEnd("Close"));
    scene->SetSpeed(1.0f);
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->Resume();

    scene = m_project->GetScene("Cursor2P");
    scene->SetMotion("Close");
    scene->SetFrame(scene->GetMotionEnd("Close"));
    scene->SetSpeed(1.0f);
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->Resume();
}

/* STATE_LOAD: loads the project and opens the menu (STATE_CHARACTER_SELECT,
 * AdvBgmSelector::BGM_BATTLE), otherwise enters STATE_FAILED, which Update does not handle (the
 * menu then stays idle; name inferred). */
bool Phase::phaseImpl::UpdateLoad() {
    if (LoadProject()) {
        StartScenes();
        ChangeState(STATE_CHARACTER_SELECT, true);
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_BATTLE);
    } else {
        ChangeState(STATE_FAILED, true);
    }
    return true;
}

/* The tints of the player captions ("tx_1p", "tx_2p") and characters ("shadow_1p",
 * "shadow_2p") in each step: grey (0x646464FF) for the player not choosing, white otherwise. */
static u32 s_waitTx2pTint = 0x646464FF;
static u32 s_waitShadow2pTint = 0x646464FF;
static u32 s_p2Tx1pTint = 0x646464FF;
static u32 s_p2Tx2pTint = 0xFFFFFFFF;
static u32 s_p2Shadow1pTint = 0x646464FF;
static u32 s_p2Shadow2pTint = 0xFFFFFFFF;
static u32 s_p1Tx1pTint = 0xFFFFFFFF;
static u32 s_p1Tx2pTint = 0x646464FF;
static u32 s_p1Shadow1pTint = 0xFFFFFFFF;
static u32 s_p1Shadow2pTint = 0x646464FF;
static u32 s_doneTx1pTint = 0xFFFFFFFF;
static u32 s_doneTx2pTint = 0xFFFFFFFF;
static u32 s_doneShadow1pTint = 0xFFFFFFFF;
static u32 s_doneShadow2pTint = 0xFFFFFFFF;

/* STATE_CHARACTER_SELECT: the character select (name inferred). Step 0 opens the scenes, steps 1
 * and 3 let player 1 (pad 4) and player 2 (pad 5) move their cursor and confirm, steps 2 and 4
 * wait for the character's voice (inferred; m_wait seconds, longer when the language is not
 * Japanese) and step 5 closes the scenes and enters the match count menu (STATE_MATCH_SELECT).
 * Cancel leaves the menu from player 1's choice (STATE_CLOSE) or returns from player 2's to
 * player 1's. */
bool Phase::phaseImpl::UpdateCharacterSelect() {
    RCPtr<CScene> scene;
    RCPtr<CNode> node;
    switch (m_step) {
    case STEP_0:
        scene = m_project->GetScene("Kazari");
        node = scene->GetNode("tx_2p");
        node->SetTint(s_waitTx2pTint);
        scene = m_project->GetScene("1PCharaSelect");
        scene->SetMotion("1POpen");
        scene->SetFrame(scene->GetMotionStart("1POpen"));
        scene->Resume();
        scene = m_project->GetScene("Cursor1P");
        scene->SetMotion("Open");
        scene->SetFrame(scene->GetMotionStart("Open"));
        scene->Resume();
        scene = m_project->GetScene("2PCharaSelect");
        scene->SetMotion("2POpen");
        scene->SetFrame(scene->GetMotionStart("2POpen"));
        scene->Resume();
        node = scene->GetNode("shadow_2p");
        node->SetTint(s_waitShadow2pTint);
        m_activePlayer = 0;
        m_selectShown = false;
        m_step = STEP_1;
        break;
    case STEP_1:
        if (!m_project->GetScene("Kazari")->IsPaused()) {
            break;
        }
        if (!m_selectShown) {
            scene = m_project->GetScene("Cursor1P");
            if (scene->IsPaused()) {
                scene->SetMotion("Select");
                scene->SetFrame(scene->GetMotionStart("Select"));
                scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
                scene->Resume();
                m_selectShown = true;
            }
        }
        if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 4) ||
            IsMenuButtonPressed(MENU_BUTTON_START, 4)) {
            AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
            g_gameState.sequence.characters[0] =
                static_cast<CharacterId>(m_settings.Get().cursor[0] + CHARACTER_SHADOW);
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
            GamePeripheralSingleton::Instance()->SetUserPad(0, GetLastDecidePad());
#endif
            scene = m_project->GetScene("Cursor1P");
            scene->SetMotion("On");
            scene->SetFrame(scene->GetMotionStart("On"));
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene->Resume();
            AudioManager::Instance()->PlaySerif(0x18, -1, -1);
            if (g_gameState.languageSettings.language == LANGUAGE_JAPANESE) {
                m_wait = 2.39f;
            } else {
                m_wait = 3.56f;
            }
            m_step = STEP_2;
        } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4)) {
            AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, NULL);
            m_nextMode = AdvModeManager::MODE_TITLE;
            ChangeState(STATE_CLOSE, true);
        } else if (MoveCursor(&m_settings.Get().cursor[0], 4)) {
            AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
        }
        break;
    case STEP_2:
        m_wait -= g_gameState.frameTime.play.time;
        if (m_wait > 0.0f) {
            break;
        }
        scene = m_project->GetScene("Cursor2P");
        scene->SetMotion("Open");
        scene->SetFrame(scene->GetMotionStart("Open"));
        scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        scene->Resume();
        scene = m_project->GetScene("Kazari");
        node = scene->GetNode("tx_1p");
        node->SetTint(s_p2Tx1pTint);
        node = scene->GetNode("tx_2p");
        node->SetTint(s_p2Tx2pTint);
        scene = m_project->GetScene("1PCharaSelect");
        node = scene->GetNode("shadow_1p");
        node->SetTint(s_p2Shadow1pTint);
        scene = m_project->GetScene("2PCharaSelect");
        node = scene->GetNode("shadow_2p");
        node->SetTint(s_p2Shadow2pTint);
        m_activePlayer = 1;
        m_step = STEP_3;
        m_selectShown = false;
        break;
    case STEP_3:
        if (!m_selectShown) {
            scene = m_project->GetScene("Cursor2P");
            if (scene->IsPaused()) {
                scene->SetMotion("Select");
                scene->SetFrame(scene->GetMotionStart("Select"));
                scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
                scene->Resume();
                m_selectShown = true;
            }
        }
        if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 5) ||
            IsMenuButtonPressed(MENU_BUTTON_START, 5)) {
            AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
            g_gameState.sequence.characters[1] =
                static_cast<CharacterId>(m_settings.Get().cursor[1] + CHARACTER_SHADOW);
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
            GamePeripheralSingleton::Instance()->SetUserPad(1, GetLastDecidePad());
#endif
            scene = m_project->GetScene("Cursor2P");
            scene->SetMotion("On");
            scene->SetFrame(scene->GetMotionStart("On"));
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene->Resume();
            AudioManager::Instance()->PlaySerif(0x1A, -1, -1);
            if (g_gameState.languageSettings.language == LANGUAGE_JAPANESE) {
                m_wait = 2.1f;
            } else {
                m_wait = 2.43f;
            }
            m_step = STEP_4;
        } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4) ||
                   IsMenuButtonPressed(MENU_BUTTON_CANCEL, 5)) {
            AudioManager::Instance()->StopAllSerif();
            AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, NULL);
            scene = m_project->GetScene("Cursor2P");
            scene->SetMotion("Close");
            scene->SetFrame(scene->GetMotionStart("Close"));
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene->Resume();
            scene = m_project->GetScene("Kazari");
            node = scene->GetNode("tx_1p");
            node->SetTint(s_p1Tx1pTint);
            node = scene->GetNode("tx_2p");
            node->SetTint(s_p1Tx2pTint);
            scene = m_project->GetScene("1PCharaSelect");
            node = scene->GetNode("shadow_1p");
            node->SetTint(s_p1Shadow1pTint);
            scene = m_project->GetScene("2PCharaSelect");
            node = scene->GetNode("shadow_2p");
            node->SetTint(s_p1Shadow2pTint);
            m_step = STEP_1;
        } else if (MoveCursor(&m_settings.Get().cursor[1], 5)) {
            AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
        }
        break;
    case STEP_4:
        m_wait -= g_gameState.frameTime.play.time;
        if (m_wait > 0.0f) {
            break;
        }
        scene = m_project->GetScene("Kazari");
        node = scene->GetNode("tx_1p");
        node->SetTint(s_doneTx1pTint);
        node = scene->GetNode("tx_2p");
        node->SetTint(s_doneTx2pTint);
        scene = m_project->GetScene("1PCharaSelect");
        node = scene->GetNode("shadow_1p");
        node->SetTint(s_doneShadow1pTint);
        scene = m_project->GetScene("2PCharaSelect");
        node = scene->GetNode("shadow_2p");
        node->SetTint(s_doneShadow2pTint);
        m_activePlayer = 0;
        m_selectShown = false;
        m_step = STEP_5;
        break;
    case STEP_5:
        scene = m_project->GetScene("Kazari");
        scene->SetMotion("ArenaOpen");
        scene->SetFrame(scene->GetMotionStart("ArenaOpen"));
        scene->SetSpeed(1.0f);
        scene->Resume();
        scene = m_project->GetScene("1PCharaSelect");
        scene->SetMotion("1PClose");
        scene->SetFrame(scene->GetMotionStart("1PClose"));
        scene->Resume();
        scene = m_project->GetScene("Cursor1P");
        scene->SetMotion("Close");
        scene->SetFrame(scene->GetMotionStart("Close"));
        scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        scene->Resume();
        scene = m_project->GetScene("2PCharaSelect");
        scene->SetMotion("2PClose");
        scene->SetFrame(scene->GetMotionStart("2PClose"));
        scene->Resume();
        scene = m_project->GetScene("Cursor2P");
        scene->SetMotion("Close");
        scene->SetFrame(scene->GetMotionStart("Close"));
        scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        scene->Resume();
        ChangeState(STATE_MATCH_SELECT, true);
        break;
    }
    UpdateDisplay();
    return true;
}

/* The tints of the match count captions (white). */
static u32 s_oneMatchTint = 0xFFFFFFFF;
static u32 s_threeMatchTint = 0xFFFFFFFF;

/* STATE_MATCH_SELECT: the match count menu (name inferred). Opens the arena scene, waits for its
 * "Select" motion, then highlights the selected caption (matchOption: 0 for three matches, 1 to 3
 * for one match on that stage; meaning inferred from StartThreeMatches and StartSingleMatch).
 * Decide starts the battle (STATE_CLOSE), cancel goes back to the character select
 * (STATE_CHARACTER_SELECT), up and down move the selection. */
bool Phase::phaseImpl::UpdateMatchSelect() {
    RCPtr<CScene> scene;
    RCPtr<CNode> node; /* unused */
    switch (m_step) {
    case STEP_0:
        scene = m_project->GetScene("Arena");
        scene->SetMotion("ArenaOpen");
        scene->SetFrame(scene->GetMotionStart("ArenaOpen"));
        scene->SetSpeed(1.0f);
        scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        scene->Resume();
        m_selectShown = false;
        m_step = STEP_1;
        break;
    case STEP_1:
        if (!m_selectShown) {
            scene = m_project->GetScene("Arena");
            if (!scene->IsPaused()) {
                break;
            }
            scene->SetMotion("Select");
            scene->SetFrame(scene->GetMotionStart("Select"));
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
            scene->Resume();
            m_selectShown = true;
        } else {
            scene = m_project->GetScene("Arena");
            if (m_settings.Get().matchOption == 0) {
                scene->GetNode("tx_3match")->ClearTint();
                scene->GetNode("tx_1match")->SetTint(s_oneMatchTint);
            } else {
                scene->GetNode("tx_3match")->SetTint(s_threeMatchTint);
                scene->GetNode("tx_1match")->ClearTint();
            }
        }
        if (IsMenuButtonPressed(MENU_BUTTON_DECIDE, 4) ||
            IsMenuButtonPressed(MENU_BUTTON_DECIDE, 5)) {
            AudioManager::Instance()->Play(SE_SY03_OK, 0, NULL);
            if (m_settings.Get().matchOption == 0) {
                StartThreeMatches();
            } else {
                StartSingleMatch();
            }
            m_settings.m_returnState = m_state;
            m_nextMode = AdvModeManager::MODE_NONE;
            ChangeState(STATE_CLOSE, true);
        } else if (IsMenuButtonPressed(MENU_BUTTON_CANCEL, 4) ||
                   IsMenuButtonPressed(MENU_BUTTON_CANCEL, 5)) {
            AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, NULL);
            scene = m_project->GetScene("Arena");
            scene->SetMotion("ArenaOpen");
            scene->SetFrame(scene->GetMotionEnd("ArenaOpen"));
            scene->SetSpeed(-1.0f);
            scene->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene->Resume();
            scene = m_project->GetScene("Kazari");
            scene->SetSpeed(-1.0f);
            scene->Resume();
            ChangeState(STATE_CHARACTER_SELECT, true);
        } else if (IsMenuButtonPressed(MENU_BUTTON_UP, 4) ||
                   IsMenuButtonPressed(MENU_BUTTON_UP, 5)) {
            if (m_settings.Get().matchOption != 0) {
                m_settings.Get().matchOption--;
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
            }
        } else if (IsMenuButtonPressed(MENU_BUTTON_DOWN, 4) ||
                   IsMenuButtonPressed(MENU_BUTTON_DOWN, 5)) {
            if (m_settings.Get().matchOption < 3) {
                m_settings.Get().matchOption++;
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, NULL);
            }
        }
        break;
    }
    UpdateDisplay();
    return true;
}

/* STATE_CLOSE: fades out, then switches to the advertise mode m_nextMode (name inferred). */
bool Phase::phaseImpl::UpdateClose() {
    switch (m_step) {
    case STEP_0:
        FadeOut(TRUE, TRUE, 1.0f);
        m_step = STEP_1;
        break;
    case STEP_1:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
                m_nextMode);
        }
        break;
    }
    return true;
}

/* Moves the cursor of a three row, two column grid with the pad's direction (up, down, left and
 * right via IsMenuButtonPressed) and clamps it to the grid; returns whether it moved (name
 * inferred). */
bool Phase::phaseImpl::MoveCursor(int *cursor, u32 pad) {
    int column = *cursor % 2;
    int row = *cursor / 2;
    bool moved = false;
    if (IsMenuButtonPressed(MENU_BUTTON_UP, pad)) {
        row--;
        if (row < 0) {
            row = 0;
        } else {
            moved = true;
        }
    } else if (IsMenuButtonPressed(MENU_BUTTON_DOWN, pad)) {
        row++;
        if (row > 2) {
            row = 2;
        } else {
            moved = true;
        }
    } else if (IsMenuButtonPressed(MENU_BUTTON_LEFT, pad)) {
        column--;
        if (column < 0) {
            column = 0;
        } else {
            moved = true;
        }
    } else if (IsMenuButtonPressed(MENU_BUTTON_RIGHT, pad)) {
        column++;
        if (column > 1) {
            column = 1;
        } else {
            moved = true;
        }
    }
    *cursor = row * 2 + column;
    return moved;
}

/* The character nodes of the two selection scenes, and the cursor nodes. */
static const char *s_charaNodes[2] = {"shadow_1p", "shadow_2p"};
static const char *s_cursorNodes[2] = {"1p", "2p"};

/* The character box nodes of the "Kazari" scene. */
static const char *s_boxNames[6] = {"box1", "box2", "box3", "box4", "box5", "box6"};

/* The corner colours of the match count captions. */
static u32 s_threeMatchOnColor = 0xFFFFFFFF;
static u32 s_oneMatchOffColor = 0x660000FF;
static u32 s_threeMatchOffColor = 0x660000FF;
static u32 s_oneMatchOnColor = 0xFFFFFFFF;

/* Updates the menu: shows all character boxes, marks the boxes taken by the players up to
 * m_activePlayer, moves each such player's cursor onto its box (relative to "Null_box" and
 * "box_chara"; see the note in the loop for the other player), shows each player's character and
 * colours the match count captions and stage pictures (name inferred). */
void Phase::phaseImpl::UpdateDisplay() {
    RCPtr<CScene> kazari;
    RCPtr<CScene> cursorScene;
    RCPtr<CScene> charaScene;
    RCPtr<CNode> node;
    Chao::CSD::Vector2 origin;
    Chao::CSD::Vector2 position;

    kazari = m_project->GetScene("Kazari");
    node = kazari->GetNode("Null_box");
    origin = node->GetTranslation();
    node = kazari->GetNode("box_chara");
    position = node->GetTranslation();
    origin.x += position.x;
    origin.y += position.y;

    for (int i = 0; i < 6; i++) {
        kazari->GetNode(s_boxNames[i])->SetHidden(0);
    }

    int box;
    for (int player = 0; player < 2; player++) {
        if (player == 0) {
            cursorScene = m_project->GetScene("Cursor1P");
            charaScene = m_project->GetScene("1PCharaSelect");
        } else {
            cursorScene = m_project->GetScene("Cursor2P");
            charaScene = m_project->GetScene("2PCharaSelect");
        }
        box = m_settings.Get().cursor[player];
        if (player <= m_activePlayer) {
            node = kazari->GetNode(s_boxNames[box]);
            node->SetHidden(1);
        }
        //! @bug m_activePlayer is only ever set to 0 or 1, so player 0 always looks up its box.
        //! When it is 0, player 1 skips the lookup and reads the node left by player 0's
        //! iteration, its character node (s_charaNodes[0], "shadow_1p"), not its own box.
        position = node->GetTranslation();
        position.x += origin.x;
        position.y += origin.y;
        node = cursorScene->GetNode(s_cursorNodes[player]);
        node->SetTranslation(position);
        node = charaScene->GetNode(s_charaNodes[player]);
        node->SetPattern(box);
    }

    RCPtr<CScene> arena = m_project->GetScene("Arena");
    if (m_settings.Get().matchOption == 0) {
        for (int corner = 0; corner < 4; corner++) {
            arena->GetNode("tx_3match")->SetColor(corner, s_threeMatchOnColor);
            arena->GetNode("tx_1match")->SetColor(corner, s_oneMatchOffColor);
        }
        arena->GetNode("pic1")->SetPattern(1);
        arena->GetNode("pic2")->SetPattern(1);
        arena->GetNode("pic3")->SetPattern(1);
        arena->GetNode("pic1_on")->SetHidden(1);
        arena->GetNode("pic2_on")->SetHidden(1);
        arena->GetNode("pic3_on")->SetHidden(1);
    } else {
        for (int corner = 0; corner < 4; corner++) {
            arena->GetNode("tx_3match")->SetColor(corner, s_threeMatchOffColor);
            arena->GetNode("tx_1match")->SetColor(corner, s_oneMatchOnColor);
        }
        arena->GetNode("pic1")->SetPattern(0);
        arena->GetNode("pic2")->SetPattern(0);
        arena->GetNode("pic3")->SetPattern(0);
        arena->GetNode("pic1_on")->SetHidden(m_settings.Get().matchOption != 1);
        arena->GetNode("pic2_on")->SetHidden(m_settings.Get().matchOption != 2);
        arena->GetNode("pic3_on")->SetHidden(m_settings.Get().matchOption != 3);
    }
}

/* Starts the one-stage battle sequence (MODE_2P_ONCE) with the selected stage (name inferred). */
void Phase::phaseImpl::StartSingleMatch() {
    SystemModeManager::Instance()->SetNextMode(SystemModeManager::MODE_STAGESEQUENCE);
    StageSequence::Manager::SetNextMode(StageSequence::MODE_2P_ONCE);
    g_stageSequenceArgs.SetBattleOnceStageNumber(s_stageNumbers[m_settings.Get().matchOption - 1]);
    g_gameState.sequence.Reset();
    Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
}

/* Starts the battle sequence (MODE_2P_THREE) with all three stages (name inferred). */
void Phase::phaseImpl::StartThreeMatches() {
    SystemModeManager::Instance()->SetNextMode(SystemModeManager::MODE_STAGESEQUENCE);
    StageSequence::Manager::SetNextMode(StageSequence::MODE_2P_THREE);
    for (int i = 0; i < 3; i++) {
        g_stageSequenceArgs.m_battleThreeStageNumbers[i] = s_stageNumbers[i];
    }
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

} // namespace BattleMode
} // namespace AdvReal
