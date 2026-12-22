/* AdvReal::BattleMode::Phase (file name inferred from the namespace/class name): the two player
 * battle menu. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/AdvRealBattleMode.h"
#include "Game/CSD/csdmNode.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/StageSequenceManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkCharacterId.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkObject_801E59B8.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_802B585C.h"
#include "Game/UnkObject_802B7534.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/GiCsdHelpers.h"
#include "Game/fn_802062FC.h"
#include "Game/fn_802B7CC0.h"
#include "Game/fn_802C8308.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

using Chao::CSD::CNode;
using Chao::CSD::CScene;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace AdvReal {
namespace BattleMode {

/* The menu selections (placeholder name after its reset at USA (GUPE8P) 0x802C4154; member names
 * inferred): the values being edited and the values last shown. */
class UnkBattleSettings_802C4154 {
  public:
    struct Values {
        /* The character box (0 to 5, s_boxNames) under each player's cursor (name inferred). */
        /* 0x0 */ int cursor[2];
        /* 0 for three matches, 1 to 3 for one match on that stage (meaning inferred). */
        /* 0x8 */ int field_0x8;
    };

    UnkBattleSettings_802C4154() {
        fn_802C4154();
    }

    /* Clears the values, commits them and sets field_0x1C to -1. */
    void fn_802C4154() {
        memset(&m_current, 0, sizeof(m_current));
        fn_802C4198();
        field_0x1C = -1;
    }

    /* Commits the values (behaviour from the body). */
    void fn_802C4198() {
        m_committed = m_current;
        m_redraw = false;
    }

    Values &fn_802C1024();

    /* 0x00 */ Values m_current;
    /* 0x0C */ Values m_committed;
    /* 0x18 */ bool m_redraw; /* set when the phase changes state, cleared on commit */
    /* 0x1C */ int field_0x1C;
};
CHECK_SIZEOF(UnkBattleSettings_802C4154::Values, 0xC);
CHECK_SIZEOF(UnkBattleSettings_802C4154, 0x20);

class Phase::phaseImpl {
  public:
    phaseImpl();
    ~phaseImpl();
    bool UnkSlot1();
    bool UnkSlot2();
    void fn_802C3F3C(int state, bool restart);
    bool fn_802C3EBC();
    void fn_802C3754();
    bool fn_802C36E4();
    bool fn_802C2238();
    bool fn_802C1BA0();
    bool fn_802C1B24();
    bool fn_802C1A14(int *cursor, u32 pad);
    void fn_802C1028();
    void fn_802C0F94();
    void fn_802C0F0C();

    /* 0x00 */ int m_state;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int m_step;
    /* 0x0C */ UnkBattleSettings_802C4154 m_settings;
    /* 0x2C */ Chao::CSD::CProject *m_project;
    /* 0x30 */ u8 field_0x30[0x34 - 0x30];
    /* The phase UnkObject_802B7534 switches to when the menu is left (name inferred). */
    /* 0x34 */ int field_0x34;
    /* The last player whose box is marked as taken (meaning inferred from fn_802C1028). */
    /* 0x38 */ int field_0x38;
    /* 0x3C */ bool m_selectShown; /* the arena's "Select" motion has started (name inferred) */
    /* 0x3D */ u8 field_0x3D[0x40 - 0x3D];
    /* Seconds left before the character select goes on (name inferred). */
    /* 0x40 */ float m_wait;
    /* 0x44 */ int field_0x44;
    /* 0x48 */ int field_0x48;
};
CHECK_SIZEOF(Phase::phaseImpl, 0x4C);

static const char *s_projectName = "csdFiles/BattleMode";

/* The values fn_802C0F0C writes to field_0x10 of lbl_80584720 and fn_802C0F94 picks one of for
 * field_0x0C (meaning unknown). */
static const int s_values[3] = {800, 801, 802};

Phase::phaseImpl::phaseImpl() : m_state(0) {
    m_project = NULL;
    fn_80173834(0.0f, 1);
    field_0x48 = 0;
    field_0x44 = 0;
}

/* Matching workaround: #pragma auto_inline on/reset around phaseImpl::~phaseImpl() keeps
 * boost::checked_delete<phaseImpl> out of line under -inline noauto (USA (GUPE8P) 0x802C0E90,
 * which calls this destructor) as in Game/AdvRealOption.cpp. Revisit with that file. */
#pragma auto_inline on
Phase::phaseImpl::~phaseImpl() {
    Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
        ->fn_802C839C(0);
    if (Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5434(
            m_project)) {
        m_project->RemoveAllScenes();
        m_project->fn_8036DAD4();
    }
}
#pragma auto_inline reset

/* Runs the step of the state, then updates the project; returns the step's result. */
bool Phase::phaseImpl::UnkSlot1() {
    bool result = false;
    switch (m_state) {
    case 0:
        result = fn_802C36E4();
        break;
    case 1:
        result = fn_802C2238();
        break;
    case 2:
        result = fn_802C1BA0();
        break;
    case 3:
        result = fn_802C1B24();
        break;
    }
    if (Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5434(
            m_project)) {
        m_project->fn_8036DAD4();
    }
    return result;
}

/* Draws the project; returns true. */
bool Phase::phaseImpl::UnkSlot2() {
    if (Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5434(
            m_project)) {
        m_project->Draw();
    }
    return true;
}

/* Enters a state; the step starts at 0 when restarting, otherwise at 1. */
void Phase::phaseImpl::fn_802C3F3C(int state, bool restart) {
    m_state = state;
    if (restart) {
        m_step = 0;
    } else {
        m_step = 1;
    }
    m_settings.m_redraw = true;
}

/* Loads the project; false when it is not loaded. The scene list it fetches is released unused. */
bool Phase::phaseImpl::fn_802C3EBC() {
    m_project =
        Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5504(
            s_projectName);
    if (m_project != NULL) {
        RCPtr<CSceneList> scenes = m_project->fn_8036D598(0);
        return true;
    }
    return false;
}

/* Opens the menu: takes the cursors from the two characters in lbl_8057D6A0's field_0xCC, plays the
 * opening motions and leaves the selection scenes at the end of their closing motions.
 * Unchecked contract: the project is loaded (fn_802C36E4 calls this only after fn_802C3EBC
 * succeeds), and both characters are in CHARACTER_SHADOW to CHARACTER_2P_CANNON_GREEN (the 2P stage
 * starters store the first two), so that the cursors index s_boxNames in fn_802C1028. */
void Phase::phaseImpl::fn_802C3754() {
    m_settings.field_0x1C = -1;
    m_settings.m_current.cursor[0] = lbl_8057D6A0.field_0xCC.characters[0] - CHARACTER_SHADOW;
    m_settings.m_current.cursor[1] = lbl_8057D6A0.field_0xCC.characters[1] - CHARACTER_SHADOW;
    m_settings.m_current.field_0x8 = 0;

    RCPtr<CScene> scene = m_project->GetScene("Kazari");
    scene.Get()->SetMotion("CharaOpen");
    scene.Get()->SetFrame(scene.Get()->GetMotionStart("CharaOpen"));
    scene.Get()->SetSpeed(1.0f);
    scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene.Get()->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene.Get()->Resume();

    scene = m_project->GetScene("Buttons");
    if (fn_802B7CC0()) {
        RCPtr<CNode> node;
        node = scene.Get()->fn_803666B4("select_button");
        node.Get()->SetPattern(3);
        node = scene.Get()->fn_803666B4("back_button");
        node.Get()->SetPattern(3);
    }
    scene.Get()->SetMotion("ButtonsOpen");
    //! @bug The start frame is read from "ButtonOpen", not the "ButtonsOpen" motion just set.
    scene.Get()->SetFrame(scene.Get()->GetMotionStart("ButtonOpen"));
    scene.Get()->SetSpeed(1.0f);
    scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene.Get()->Resume();

    scene = m_project->GetScene("Arena");
    scene.Get()->SetMotion("ArenaOpen");
    scene.Get()->SetFrame(scene.Get()->GetMotionStart("ArenaOpen"));
    scene.Get()->SetSpeed(-1.0f);
    scene.Get()->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);

    scene = m_project->GetScene("1PCharaSelect");
    scene.Get()->SetMotion("1PClose");
    scene.Get()->SetFrame(scene.Get()->GetMotionEnd("1PClose"));
    scene.Get()->SetSpeed(1.0f);
    scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene.Get()->Resume();

    scene = m_project->GetScene("2PCharaSelect");
    scene.Get()->SetMotion("2PClose");
    scene.Get()->SetFrame(scene.Get()->GetMotionEnd("2PClose"));
    scene.Get()->SetSpeed(1.0f);
    scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene.Get()->Resume();

    scene = m_project->GetScene("Cursor1P");
    scene.Get()->SetMotion("Close");
    scene.Get()->SetFrame(scene.Get()->GetMotionEnd("Close"));
    scene.Get()->SetSpeed(1.0f);
    scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene.Get()->Resume();

    scene = m_project->GetScene("Cursor2P");
    scene.Get()->SetMotion("Close");
    scene.Get()->SetFrame(scene.Get()->GetMotionEnd("Close"));
    scene.Get()->SetSpeed(1.0f);
    scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene.Get()->Resume();
}

/* State 0: loads the project and opens the menu (state 1, battle music 5), otherwise enters
 * state 4, which UnkSlot1 does not handle (the menu then stays idle). */
bool Phase::phaseImpl::fn_802C36E4() {
    if (fn_802C3EBC()) {
        fn_802C3754();
        fn_802C3F3C(1, true);
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(5);
    } else {
        fn_802C3F3C(4, true);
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

/* State 1: the character select. Step 0 opens the scenes, steps 1 and 3 let player 1 (pad 4)
 * and player 2 (pad 5) move their cursor and confirm, steps 2 and 4 wait for the character's
 * voice (inferred; m_wait seconds, longer when the language is not Japanese) and step 5
 * closes the scenes and enters the match count menu (state 2). Set 2
 * leaves the menu from player 1's choice (state 3) or returns from player 2's to player 1's. */
bool Phase::phaseImpl::fn_802C2238() {
    RCPtr<CScene> scene;
    RCPtr<CNode> node;
    switch (m_step) {
    case 0:
        scene = m_project->GetScene("Kazari");
        node = scene.Get()->fn_803666B4("tx_2p");
        node.Get()->SetTint(s_waitTx2pTint);
        scene = m_project->GetScene("1PCharaSelect");
        scene.Get()->SetMotion("1POpen");
        scene.Get()->SetFrame(scene.Get()->GetMotionStart("1POpen"));
        scene.Get()->Resume();
        scene = m_project->GetScene("Cursor1P");
        scene.Get()->SetMotion("Open");
        scene.Get()->SetFrame(scene.Get()->GetMotionStart("Open"));
        scene.Get()->Resume();
        scene = m_project->GetScene("2PCharaSelect");
        scene.Get()->SetMotion("2POpen");
        scene.Get()->SetFrame(scene.Get()->GetMotionStart("2POpen"));
        scene.Get()->Resume();
        node = scene.Get()->fn_803666B4("shadow_2p");
        node.Get()->SetTint(s_waitShadow2pTint);
        field_0x38 = 0;
        m_selectShown = false;
        m_step = 1;
        break;
    case 1:
        if (!m_project->GetScene("Kazari").Get()->m_paused) {
            break;
        }
        if (!m_selectShown) {
            scene = m_project->GetScene("Cursor1P");
            if (IsScenePaused(scene.operator->())) {
                scene.Get()->SetMotion("Select");
                scene.Get()->SetFrame(scene.Get()->GetMotionStart("Select"));
                scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
                scene.Get()->Resume();
                m_selectShown = true;
            }
        }
        if (fn_802B7D5C(1, 4) || fn_802B7D5C(0, 4)) {
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE003, 0, NULL);
            lbl_8057D6A0.field_0xCC.characters[0] =
                static_cast<UnkCharacterId>(m_settings.m_current.cursor[0] + CHARACTER_SHADOW);
#if defined(VERSION_GUPE8P)
            Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                ->field_0x11C[0] = fn_802B7CE0();
#endif
            scene = m_project->GetScene("Cursor1P");
            scene.Get()->SetMotion("On");
            scene.Get()->SetFrame(scene.Get()->GetMotionStart("On"));
            scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene.Get()->Resume();
            fn_801D51A0(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0x18, -1, -1);
            if (lbl_8057D6A0.field_0x58.language == LANGUAGE_JAPANESE) {
                m_wait = 2.39f;
            } else {
                m_wait = 3.56f;
            }
            m_step = 2;
        } else if (fn_802B7D5C(2, 4)) {
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE004, 0, NULL);
            field_0x34 = 1;
            fn_802C3F3C(3, true);
        } else if (fn_802C1A14(&m_settings.m_current.cursor[0], 4)) {
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE002, 0, NULL);
        }
        break;
    case 2:
        m_wait -= lbl_8057D6A0.field_0xC.field_0xC;
        if (m_wait > 0.0f) {
            break;
        }
        scene = m_project->GetScene("Cursor2P");
        scene.Get()->SetMotion("Open");
        scene.Get()->SetFrame(scene.Get()->GetMotionStart("Open"));
        scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        scene.Get()->Resume();
        scene = m_project->GetScene("Kazari");
        node = scene.Get()->fn_803666B4("tx_1p");
        node.Get()->SetTint(s_p2Tx1pTint);
        node = scene.Get()->fn_803666B4("tx_2p");
        node.Get()->SetTint(s_p2Tx2pTint);
        scene = m_project->GetScene("1PCharaSelect");
        node = scene.Get()->fn_803666B4("shadow_1p");
        node.Get()->SetTint(s_p2Shadow1pTint);
        scene = m_project->GetScene("2PCharaSelect");
        node = scene.Get()->fn_803666B4("shadow_2p");
        node.Get()->SetTint(s_p2Shadow2pTint);
        field_0x38 = 1;
        m_step = 3;
        m_selectShown = false;
        break;
    case 3:
        if (!m_selectShown) {
            scene = m_project->GetScene("Cursor2P");
            if (IsScenePaused(scene.operator->())) {
                scene.Get()->SetMotion("Select");
                scene.Get()->SetFrame(scene.Get()->GetMotionStart("Select"));
                scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
                scene.Get()->Resume();
                m_selectShown = true;
            }
        }
        if (fn_802B7D5C(1, 5) || fn_802B7D5C(0, 5)) {
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE003, 0, NULL);
            lbl_8057D6A0.field_0xCC.characters[1] =
                static_cast<UnkCharacterId>(m_settings.m_current.cursor[1] + CHARACTER_SHADOW);
#if defined(VERSION_GUPE8P)
            Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                ->field_0x11C[1] = fn_802B7CE0();
#endif
            scene = m_project->GetScene("Cursor2P");
            scene.Get()->SetMotion("On");
            scene.Get()->SetFrame(scene.Get()->GetMotionStart("On"));
            scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene.Get()->Resume();
            fn_801D51A0(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0x1A, -1, -1);
            if (lbl_8057D6A0.field_0x58.language == LANGUAGE_JAPANESE) {
                m_wait = 2.1f;
            } else {
                m_wait = 2.43f;
            }
            m_step = 4;
        } else if (fn_802B7D5C(2, 4) || fn_802B7D5C(2, 5)) {
            fn_801D515C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance());
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE004, 0, NULL);
            scene = m_project->GetScene("Cursor2P");
            scene.Get()->SetMotion("Close");
            scene.Get()->SetFrame(scene.Get()->GetMotionStart("Close"));
            scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene.Get()->Resume();
            scene = m_project->GetScene("Kazari");
            node = scene.Get()->fn_803666B4("tx_1p");
            node.Get()->SetTint(s_p1Tx1pTint);
            node = scene.Get()->fn_803666B4("tx_2p");
            node.Get()->SetTint(s_p1Tx2pTint);
            scene = m_project->GetScene("1PCharaSelect");
            node = scene.Get()->fn_803666B4("shadow_1p");
            node.Get()->SetTint(s_p1Shadow1pTint);
            scene = m_project->GetScene("2PCharaSelect");
            node = scene.Get()->fn_803666B4("shadow_2p");
            node.Get()->SetTint(s_p1Shadow2pTint);
            m_step = 1;
        } else if (fn_802C1A14(&m_settings.m_current.cursor[1], 5)) {
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE002, 0, NULL);
        }
        break;
    case 4:
        m_wait -= lbl_8057D6A0.field_0xC.field_0xC;
        if (m_wait > 0.0f) {
            break;
        }
        scene = m_project->GetScene("Kazari");
        node = scene.Get()->fn_803666B4("tx_1p");
        node.Get()->SetTint(s_doneTx1pTint);
        node = scene.Get()->fn_803666B4("tx_2p");
        node.Get()->SetTint(s_doneTx2pTint);
        scene = m_project->GetScene("1PCharaSelect");
        node = scene.Get()->fn_803666B4("shadow_1p");
        node.Get()->SetTint(s_doneShadow1pTint);
        scene = m_project->GetScene("2PCharaSelect");
        node = scene.Get()->fn_803666B4("shadow_2p");
        node.Get()->SetTint(s_doneShadow2pTint);
        field_0x38 = 0;
        m_selectShown = false;
        m_step = 5;
        break;
    case 5:
        scene = m_project->GetScene("Kazari");
        scene.Get()->SetMotion("ArenaOpen");
        scene.Get()->SetFrame(scene.Get()->GetMotionStart("ArenaOpen"));
        scene.Get()->SetSpeed(1.0f);
        scene.Get()->Resume();
        scene = m_project->GetScene("1PCharaSelect");
        scene.Get()->SetMotion("1PClose");
        scene.Get()->SetFrame(scene.Get()->GetMotionStart("1PClose"));
        scene.Get()->Resume();
        scene = m_project->GetScene("Cursor1P");
        scene.Get()->SetMotion("Close");
        scene.Get()->SetFrame(scene.Get()->GetMotionStart("Close"));
        scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        scene.Get()->Resume();
        scene = m_project->GetScene("2PCharaSelect");
        scene.Get()->SetMotion("2PClose");
        scene.Get()->SetFrame(scene.Get()->GetMotionStart("2PClose"));
        scene.Get()->Resume();
        scene = m_project->GetScene("Cursor2P");
        scene.Get()->SetMotion("Close");
        scene.Get()->SetFrame(scene.Get()->GetMotionStart("Close"));
        scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        scene.Get()->Resume();
        fn_802C3F3C(2, true);
        break;
    }
    fn_802C1028();
    return true;
}

/* The tints of the match count captions (white). */
static u32 s_oneMatchTint = 0xFFFFFFFF;
static u32 s_threeMatchTint = 0xFFFFFFFF;

/* State 2: the match count menu. Opens the arena scene, waits for its "Select" motion, then
 * highlights the selected caption (field_0x8 of the values: 0 for three matches, 1 to 3 for one
 * match on that stage; meaning inferred from fn_802C0F0C and fn_802C0F94). Set 1 starts the
 * battle (state 3), set 2 goes back to the character select (state 1), sets 3 and 4 move the
 * selection. */
bool Phase::phaseImpl::fn_802C1BA0() {
    RCPtr<CScene> scene;
    RCPtr<CNode> node; /* unused */
    switch (m_step) {
    case 0:
        scene = m_project->GetScene("Arena");
        scene.Get()->SetMotion("ArenaOpen");
        scene.Get()->SetFrame(scene.Get()->GetMotionStart("ArenaOpen"));
        scene.Get()->SetSpeed(1.0f);
        scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        scene.Get()->Resume();
        m_selectShown = false;
        m_step = 1;
        break;
    case 1:
        if (!m_selectShown) {
            scene = m_project->GetScene("Arena");
            if (!IsScenePaused(scene.operator->())) {
                break;
            }
            scene.Get()->SetMotion("Select");
            scene.Get()->SetFrame(scene.Get()->GetMotionStart("Select"));
            scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
            scene.Get()->Resume();
            m_selectShown = true;
        } else {
            scene = m_project->GetScene("Arena");
            if (m_settings.m_current.field_0x8 == 0) {
                scene.Get()->fn_803666B4("tx_3match").Get()->ClearTint();
                scene.Get()->fn_803666B4("tx_1match").Get()->SetTint(s_oneMatchTint);
            } else {
                scene.Get()->fn_803666B4("tx_3match").Get()->SetTint(s_threeMatchTint);
                scene.Get()->fn_803666B4("tx_1match").Get()->ClearTint();
            }
        }
        if (fn_802B7D5C(1, 4) || fn_802B7D5C(1, 5)) {
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE003, 0, NULL);
            if (m_settings.m_current.field_0x8 == 0) {
                fn_802C0F0C();
            } else {
                fn_802C0F94();
            }
            m_settings.field_0x1C = m_state;
            field_0x34 = 0;
            fn_802C3F3C(3, true);
        } else if (fn_802B7D5C(2, 4) || fn_802B7D5C(2, 5)) {
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE004, 0, NULL);
            scene = m_project->GetScene("Arena");
            scene.Get()->SetMotion("ArenaOpen");
            scene.Get()->SetFrame(scene.Get()->GetMotionEnd("ArenaOpen"));
            scene.Get()->SetSpeed(-1.0f);
            scene.Get()->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene.Get()->Resume();
            scene = m_project->GetScene("Kazari");
            scene.Get()->SetSpeed(-1.0f);
            scene.Get()->Resume();
            fn_802C3F3C(1, true);
        } else if (fn_802B7D5C(3, 4) || fn_802B7D5C(3, 5)) {
            if (m_settings.m_current.field_0x8 != 0) {
                m_settings.m_current.field_0x8--;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE002, 0, NULL);
            }
        } else if (fn_802B7D5C(4, 4) || fn_802B7D5C(4, 5)) {
            if (m_settings.m_current.field_0x8 < 3) {
                m_settings.m_current.field_0x8++;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE002, 0, NULL);
            }
        }
        break;
    }
    fn_802C1028();
    return true;
}

/* State 3: fades out, then switches the phase holder to field_0x34. */
bool Phase::phaseImpl::fn_802C1B24() {
    switch (m_step) {
    case 0:
        fn_80173878(1.0f, 1, 1);
        m_step = 1;
        break;
    case 1:
        if (fn_80044E10() == 1) {
            Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()
                ->fn_802B7528(field_0x34);
        }
        break;
    }
    return true;
}

/* Moves the cursor of a three row, two column grid with the pad's direction (sets 3 to 6 of
 * fn_802B7D5C) and clamps it to the grid; returns whether it moved. */
bool Phase::phaseImpl::fn_802C1A14(int *cursor, u32 pad) {
    int column = *cursor % 2;
    int row = *cursor / 2;
    bool moved = false;
    if (fn_802B7D5C(3, pad)) {
        if (--row < 0) {
            row = 0;
        } else {
            moved = true;
        }
    } else if (fn_802B7D5C(4, pad)) {
        if (++row > 2) {
            row = 2;
        } else {
            moved = true;
        }
    } else if (fn_802B7D5C(5, pad)) {
        if (--column < 0) {
            column = 0;
        } else {
            moved = true;
        }
    } else if (fn_802B7D5C(6, pad)) {
        if (++column > 1) {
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
 * field_0x38, moves each such player's cursor onto its box (relative to "Null_box" and
 * "box_chara"; see the note in the loop for the other player), shows each player's character and
 * colours the match count captions and stage pictures. */
void Phase::phaseImpl::fn_802C1028() {
    RCPtr<CScene> kazari;
    RCPtr<CScene> cursorScene;
    RCPtr<CScene> charaScene;
    RCPtr<CNode> node;
    Chao::CSD::Vector2 origin;
    Chao::CSD::Vector2 position;

    kazari = m_project->GetScene("Kazari");
    node = kazari.Get()->fn_803666B4("Null_box");
    origin = node->GetTranslation();
    node = kazari.Get()->fn_803666B4("box_chara");
    position = node->GetTranslation();
    origin.x += position.x;
    origin.y += position.y;

    for (int i = 0; i < 6; i++) {
        kazari.Get()->fn_803666B4(s_boxNames[i]).Get()->SetHidden(0);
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
        box = m_settings.m_current.cursor[player];
        if (player <= field_0x38) {
            node = kazari.Get()->fn_803666B4(s_boxNames[box]);
            node.Get()->SetHidden(1);
        }
        //! @bug field_0x38 is only ever set to 0 or 1, so player 0 always looks up its box. When it
        //! is 0, player 1 skips the lookup and reads the node left by player 0's iteration, its
        //! character node (s_charaNodes[0], "shadow_1p"), not its own box.
        position = node->GetTranslation();
        position.x += origin.x;
        position.y += origin.y;
        node = cursorScene.Get()->fn_803666B4(s_cursorNodes[player]);
        node.Get()->SetTranslation(position);
        node = charaScene.Get()->fn_803666B4(s_charaNodes[player]);
        node.Get()->SetPattern(box);
    }

    RCPtr<CScene> arena = m_project->GetScene("Arena");
    if (m_settings.m_current.field_0x8 == 0) {
        for (int corner = 0; corner < 4; corner++) {
            arena.Get()->fn_803666B4("tx_3match").Get()->SetColor(corner, s_threeMatchOnColor);
            arena.Get()->fn_803666B4("tx_1match").Get()->SetColor(corner, s_oneMatchOffColor);
        }
        arena.Get()->fn_803666B4("pic1").Get()->SetPattern(1);
        arena.Get()->fn_803666B4("pic2").Get()->SetPattern(1);
        arena.Get()->fn_803666B4("pic3").Get()->SetPattern(1);
        arena.Get()->fn_803666B4("pic1_on").Get()->SetHidden(1);
        arena.Get()->fn_803666B4("pic2_on").Get()->SetHidden(1);
        arena.Get()->fn_803666B4("pic3_on").Get()->SetHidden(1);
    } else {
        for (int corner = 0; corner < 4; corner++) {
            arena.Get()->fn_803666B4("tx_3match").Get()->SetColor(corner, s_threeMatchOffColor);
            arena.Get()->fn_803666B4("tx_1match").Get()->SetColor(corner, s_oneMatchOnColor);
        }
        arena.Get()->fn_803666B4("pic1").Get()->SetPattern(0);
        arena.Get()->fn_803666B4("pic2").Get()->SetPattern(0);
        arena.Get()->fn_803666B4("pic3").Get()->SetPattern(0);
        arena.Get()->fn_803666B4("pic1_on").Get()->SetHidden(m_settings.m_current.field_0x8 != 1);
        arena.Get()->fn_803666B4("pic2_on").Get()->SetHidden(m_settings.m_current.field_0x8 != 2);
        arena.Get()->fn_803666B4("pic3_on").Get()->SetHidden(m_settings.m_current.field_0x8 != 3);
    }
}

/* Returns the values being edited (out of line in the original). */
UnkBattleSettings_802C4154::Values &UnkBattleSettings_802C4154::fn_802C1024() {
    return m_current;
}

/* Starts the one-stage battle sequence (mode 3) with the selected value. */
void Phase::phaseImpl::fn_802C0F94() {
    Singleton<UnkObject_801E59B8, CreateStatic<UnkObject_801E59B8> >::Instance()->fn_801E5858(5);
    StageSequence::Manager::SetNextMode(3);
    lbl_80584720.field_0x0C = s_values[m_settings.fn_802C1024().field_0x8 - 1];
    fn_802062FC(&lbl_8057D6A0.field_0xCC);
    fn_800CBBFC(lbl_8057D6A0.field_0x148.field_0x0, 1, 3);
}

/* Starts the battle sequence (mode 4) with all three values. */
void Phase::phaseImpl::fn_802C0F0C() {
    Singleton<UnkObject_801E59B8, CreateStatic<UnkObject_801E59B8> >::Instance()->fn_801E5858(5);
    StageSequence::Manager::SetNextMode(4);
    for (int i = 0; i < 3; i++) {
        lbl_80584720.field_0x10[i] = s_values[i];
    }
    fn_802062FC(&lbl_8057D6A0.field_0xCC);
    fn_800CBBFC(lbl_8057D6A0.field_0x148.field_0x0, 1, 3);
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

bool Phase::UnkSlot2() {
    return m_impl->UnkSlot2();
}

} // namespace BattleMode
} // namespace AdvReal
