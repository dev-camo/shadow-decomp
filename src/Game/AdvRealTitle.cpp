/* AdvReal::Title::Phase (file name inferred from the namespace/class name): the title screen with
 * its main menu, the one player menu and the hard mode menu. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/AdvRealTitle.h"
#include "Game/AdvCsdEffect.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/StageSequenceManager.h"
#include "Game/TCsdSystem.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/TPjsSceneTour.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_801E59B8.h"
#include "Game/UnkObject_802B585C.h"
#include "Game/UnkObject_802B7534.h"
#include "Game/UnkObject_802E472C.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_802062FC.h"
#include "Game/fn_802B7CC0.h"
#include "Game/fn_802C8308.h"
#include "boost/shared_ptr.hpp"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

using Chao::CSD::CNode;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace AdvReal {
namespace Title {

/* The indices of UnkTitleSettings_802BE300::Values::subMenu (names inferred). */
enum { kOnePlayer, kHard };

/* The menu selections (placeholder name after its constructor at USA (GUPE8P) 0x802BE300; member
 * names inferred): the values being edited and the values last shown. They survive the phase, so
 * the menus open again on the last selection. */
class UnkTitleSettings_802BE300 {
  public:
    struct Values {
        /* 0x0 */ int field_0x0; /* never changed by this file */
        /* 0x4 */ int menu;      /* the selected item of the main menu (s_menuItems) */
        /* The selected items of the submenus: [kOnePlayer] of the one player menu
         * (s_onePlayerItems) and [kHard] of the hard mode menu (s_hardItems). An array: the
         * original copies these two words together (fn_802BD7DC, USA 0x802BD7F0). */
        /* 0x8 */ int subMenu[2];
    };

    UnkTitleSettings_802BE300() {
        fn_802BE330();
    }

    /* Clears the values, commits them and sets m_returnState to -1. */
    void fn_802BE330() {
        memset(&m_current, 0, sizeof(m_current));
        fn_802BD7DC();
        m_returnState = -1;
    }

    /* Commits the values (behaviour from the body). */
    void fn_802BD7DC() {
        m_committed = m_current;
        m_redraw = false;
    }

    /* 0x00 */ Values m_current;
    /* 0x10 */ Values m_committed;
    /* 0x20 */ bool m_redraw; /* set when the phase changes state, cleared on commit */
    /* The phaseImpl state to return to when the title phase is entered again (-1: none). */
    /* 0x24 */ int m_returnState;
};
CHECK_SIZEOF(UnkTitleSettings_802BE300::Values, 0x10);
CHECK_SIZEOF(UnkTitleSettings_802BE300, 0x28);

static UnkTitleSettings_802BE300 s_settings;

class Phase::phaseImpl {
  public:
    phaseImpl();
    ~phaseImpl();
    bool UnkSlot1();
    bool UnkSlot2();
    void fn_802BE0F4(int state, bool restart);
    void fn_802BE0CC();
    void fn_802BE08C();
    void fn_802BE028();
    void fn_802BDE90();
    void fn_802BDE40();
    void fn_802BDB18();
    void fn_802BD808();
    void fn_802BD510();
    void fn_802BD4E8();
    void fn_802BD464();
    void fn_802BD2C4(bool resume);
    bool fn_802BD0B4();
    void fn_802BCF14();
    void fn_802BCD00();
    bool fn_802BCC8C();

    /* 0x00 */ int m_state;
    /* 0x04 */ int m_nextState; /* the state fn_802BE0CC enters (name inferred) */
    /* 0x08 */ int m_step;
    /* 0x0C */ Chao::CSD::CProject *m_project;
    /* 0x10 */ UnkSceneTourList_8003CEF8 m_tours;
    /* 0x1C */ bool m_busy;       /* the last result of m_tours.fn_8003CDF4 (name inferred) */
    /* 0x1D */ bool m_restart;    /* fn_802BE0CC's restart argument (name inferred) */
    /* 0x1E */ bool m_hardMode;   /* the one player menu offers "1P_Hard" (name inferred) */
    /* 0x1F */ bool m_hardResume; /* the hard mode menu offers "Hard_Resume" (name inferred) */
    /* Set by fn_802BD2C4; the destructor then stops the music (name inferred). */
    /* 0x20 */ bool m_stageStarted;
    /* 0x24 */ boost::shared_ptr<AdvCsdEffect> m_effect;
    /* 0x2C */ bool m_loaded; /* set once fn_802BE028 has loaded the project (name inferred) */
                              /* Only deleted here, by the destructor (never set by this file). */
    /* 0x30 */ UnkObject_802E472C *field_0x30;
    /* Seconds the title waits while field_0x80 of lbl_8057D6A0 is set (meaning unknown). */
    /* 0x34 */ float field_0x34;
};
CHECK_SIZEOF(Phase::phaseImpl, 0x38);

static const char *s_projectName = "csdFiles/honban";

/* The scenes of the project. */
static const char *const s_sceneNames[2] = {"Title", "Menu"};

/* The node animations of the items of the main, one player and hard mode menus. */
static const char *s_menuItems[3] = {"Menu_1P", "Menu_2P", "Menu_Options"};
static const char *s_onePlayerItems[3] = {"1P_Story", "1P_Selct", "1P_Hard"};
static const char *s_hardItems[2] = {"Hard_new", "Hard_Resume"};

Phase::phaseImpl::phaseImpl() : m_state(0), m_loaded(false), field_0x30(NULL), field_0x34(4.2f) {
    Singleton<UnkManager_80044254, CreateStatic<UnkManager_80044254> >::Instance()->SetAlpha(1.0f);
}

/* Matching workaround: #pragma auto_inline on/reset around phaseImpl::~phaseImpl() keeps
 * boost::checked_delete<phaseImpl> out of line under -inline noauto (USA (GUPE8P) 0x802BCC10,
 * which calls this destructor) as in Game/AdvRealOption.cpp. Revisit with that file. */
#pragma auto_inline on
Phase::phaseImpl::~phaseImpl() {
    if (field_0x30 != NULL) {
        delete field_0x30;
        field_0x30 = NULL;
    }
    if (m_stageStarted) {
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(0);
    }
}
#pragma auto_inline reset

/* Runs the step of the state, then updates the scenes and the effect; returns true. State 0
 * returns before the update. Unchecked contract: m_effect must exist. When the project fails to
 * load, fn_802BE028 enters state 10 without creating m_effect (fn_802BD0B4 returns false first),
 * and the m_effect call at the end of that same step goes through an empty pointer. No state
 * handles 10 afterwards; this is the shipped control flow. */
bool Phase::phaseImpl::UnkSlot1() {
    switch (m_state) {
    case 0:
        fn_802BE08C();
        return true;
    case 1:
        fn_802BE028();
        break;
    case 2:
        fn_802BDE90();
        break;
    case 3:
        fn_802BDB18();
        break;
    case 4:
        fn_802BD808();
        break;
    case 5:
        fn_802BD510();
        break;
    case 6:
        fn_802BD4E8();
        break;
    case 7:
        fn_802BDE40();
        break;
    case 8:
        fn_802BD464();
        break;
    case 9:
        fn_802BE0F4(2, true);
        break;
    }
    m_busy = m_tours.fn_8003CDF4();
    m_effect->fn_80355F54();
    return true;
}

/* Enters state at step 0 when restart is true, otherwise at step 1, and asks for a redraw. */
void Phase::phaseImpl::fn_802BE0F4(int state, bool restart) {
    m_state = state;
    if (restart) {
        m_step = 0;
    } else {
        m_step = 1;
    }
    s_settings.m_redraw = true;
}

/* Enters m_nextState (see fn_802BE0F4). */
void Phase::phaseImpl::fn_802BE0CC() {
    fn_802BE0F4(m_nextState, m_restart);
}

/* Waits for fn_802E5810 before loading (state 1). */
void Phase::phaseImpl::fn_802BE08C() {
    if (fn_802E5810(
            Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance())) {
        m_state = 1;
    }
}

/* Loads the project and opens the menu it returns to, or fails (state 10). */
void Phase::phaseImpl::fn_802BE028() {
    if (fn_802BD0B4()) {
        fn_802BCF14();
        fn_80173834(0.0f, 1);
        m_loaded = true;
    } else {
        fn_802BE0F4(10, true);
    }
}

/* Runs the title (state 2): opens it (step 0). While the scenes play (m_busy), set 0 closes the
 * title to the main menu (state 3), after field_0x34 seconds when field_0x80 of lbl_8057D6A0 is
 * set; once they have ended, goes to state 6 (step 1). Step 2 enters m_nextState once the scenes
 * have ended. */
void Phase::phaseImpl::fn_802BDE90() {
    switch (m_step) {
    case 0:
        m_tours.fn_8003CE5C();
        m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("TitleOpen", 1);
        m_tours.fn_8003C8D8(s_sceneNames[0], true);
        m_tours.fn_8003C8D8(s_sceneNames[1], false);
        m_step = 1;
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(1);
        break;
    case 1:
        if (m_busy) {
            if (lbl_8057D6A0.field_0x80) {
                field_0x34 -= lbl_8057D6A0.field_0xC.field_0x14;
                if (field_0x34 > 0.0f) {
                    break;
                }
                lbl_8057D6A0.field_0x80 = 0;
            }
            if (fn_802B7D5C(0, 4)) {
                m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("TitleClose", 1);
                m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003D870();
                m_nextState = 3;
                m_restart = true;
                m_step = 2;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE003, 0, NULL);
            }
        } else {
            m_nextState = 6;
            m_restart = true;
            m_step = 2;
        }
        break;
    case 2:
        if (!m_busy) {
            fn_802BE0CC();
        }
        break;
    }
}

/* Fades out, then stops the music and goes to phase 0 (state 7). */
void Phase::phaseImpl::fn_802BDE40() {
    fn_80173878(1.0f, 0, 1);
    if (fn_80044E10() == 1) {
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(0);
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            0);
    }
}

/* Runs the main menu (state 3): opens it (step 0). Once fn_802E5810 allows it, browses the items
 * with sets 3 and 4, chooses with set 1 and goes back to the title (state 2) with set 2; choosing
 * "Menu_2P" when fn_802BCC8C is false shows the message 0x4A instead (step 1). Step 2 goes to the
 * one player menu (state 4), to phase 7 or to phase 2; step 3 waits for the message to be answered
 * with 2. */
void Phase::phaseImpl::fn_802BDB18() {
    /* Matching workaround: the selections are read through a local reference here and in
     * fn_802BD808 and fn_802BD510. The original keeps the address of s_settings.m_current in a
     * saved register from the prologue (USA 0x802BDB30); naming s_settings at each use reloads it.
     * Revisit if the original source form (e.g. a settings accessor) is identified. */
    UnkTitleSettings_802BE300::Values &current = s_settings.m_current;
    switch (m_step) {
    case 0:
        m_tours.fn_8003CE5C();
        m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("MenuOpen", 1);
        m_tours.fn_8003C8D8(s_sceneNames[0], false);
        m_tours.fn_8003C8D8(s_sceneNames[1], true);
        m_step = 1;
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(3);
        break;
    case 1:
        if (fn_802E5810(
                Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance())) {
            if (fn_802B7D5C(1, 4)) {
                if (current.menu == 1 && !fn_802BCC8C()) {
                    m_step = 3;
                    fn_801D560C(Singleton<UnkSoundManager_80053164,
                                          CreateStatic<UnkSoundManager_80053164> >::Instance(),
                                0xE004, 0, NULL);
                } else {
                    m_step = 2;
                    fn_801D560C(Singleton<UnkSoundManager_80053164,
                                          CreateStatic<UnkSoundManager_80053164> >::Instance(),
                                0xE003, 0, NULL);
                }
            } else if (fn_802B7D5C(2, 4)) {
                fn_802BE0F4(2, true);
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE004, 0, NULL);
            } else if (fn_802B7D5C(3, 4)) {
                if (current.menu > 0) {
                    current.menu--;
                    fn_801D560C(Singleton<UnkSoundManager_80053164,
                                          CreateStatic<UnkSoundManager_80053164> >::Instance(),
                                0xE002, 0, NULL);
                }
            } else if (fn_802B7D5C(4, 4)) {
                if (current.menu < 2) {
                    current.menu++;
                    fn_801D560C(Singleton<UnkSoundManager_80053164,
                                          CreateStatic<UnkSoundManager_80053164> >::Instance(),
                                0xE002, 0, NULL);
                }
            }
        }
        /* The original computes the change test into a boolean first and then tests it (same in
         * fn_802BD808 and fn_802BD510); the `||` form in place is 4 words shorter. */
        bool changed;
        if (s_settings.m_redraw) {
            changed = true;
        } else {
            changed = memcmp(&s_settings.m_current, &s_settings.m_committed,
                             sizeof(s_settings.m_current)) != 0;
        }
        if (changed) {
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58(s_menuItems[current.menu], 1);
            m_tours.fn_8003C8D8(s_sceneNames[0], false);
            m_tours.fn_8003C8D8(s_sceneNames[1], true);
            s_settings.fn_802BD7DC();
        }
        break;
    case 2:
        switch (current.menu) {
        case 0:
            fn_802BE0F4(4, true);
            break;
        case 1:
            s_settings.m_returnState = m_state;
            Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()
                ->fn_802B7528(7);
            break;
        case 2:
            s_settings.m_returnState = m_state;
            Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()
                ->fn_802B7528(2);
            break;
        }
        break;
    case 3:
        if (fn_802E58B4(
                Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                0x4A, 0, 0) == 2) {
            m_step = 1;
        }
        break;
    }
}

/* Runs the one player menu (state 4): opens it (step 0); browses the items with sets 3 and 4
 * ("1P_Hard" only when m_hardMode is set), chooses with set 1 and closes to the main menu with
 * set 2 (step 1); step 4 goes to phase 3 or 6, or to the hard mode menu (state 5); step 2 enters
 * m_nextState once the scenes are idle. */
void Phase::phaseImpl::fn_802BD808() {
    /* Matching workaround: see fn_802BDB18. */
    UnkTitleSettings_802BE300::Values &current = s_settings.m_current;
    int hardItems = m_hardMode ? 1 : 0; /* the number of items after "1P_Selct" */
    switch (m_step) {
    case 0:
        m_tours.fn_8003CE5C();
        m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("1POpen", 1);
        m_tours.fn_8003C8D8(s_sceneNames[0], false);
        m_tours.fn_8003C8D8(s_sceneNames[1], true);
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(3);
        m_step = 1;
        break;
    case 1:
        if (fn_802B7D5C(1, 4)) {
            m_step = 4;
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE003, 0, NULL);
        } else if (fn_802B7D5C(2, 4)) {
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("1PClose", 1);
            m_nextState = 3;
            m_restart = false;
            m_step = 2;
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE004, 0, NULL);
        } else if (fn_802B7D5C(3, 4)) {
            if (current.subMenu[kOnePlayer] > 0) {
                current.subMenu[kOnePlayer]--;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE002, 0, NULL);
            }
        } else if (fn_802B7D5C(4, 4)) {
            if (current.subMenu[kOnePlayer] < hardItems + 1) {
                current.subMenu[kOnePlayer]++;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE002, 0, NULL);
            }
        }
        bool changed;
        if (s_settings.m_redraw) {
            changed = true;
        } else {
            changed = memcmp(&s_settings.m_current, &s_settings.m_committed,
                             sizeof(s_settings.m_current)) != 0;
        }
        if (changed) {
            m_tours.fn_8003CEAC(s_sceneNames[1])
                ->fn_8003DA58(s_onePlayerItems[current.subMenu[kOnePlayer]], 1);
            m_tours.fn_8003C8D8(s_sceneNames[0], false);
            m_tours.fn_8003C8D8(s_sceneNames[1], true);
            s_settings.fn_802BD7DC();
        }
        break;
    case 4:
        switch (current.subMenu[kOnePlayer]) {
        case 0:
            Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()
                ->fn_802B7528(3);
            s_settings.m_returnState = m_state;
            break;
        case 1:
            Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()
                ->fn_802B7528(6);
            s_settings.m_returnState = m_state;
            break;
        case 2:
            m_nextState = 5;
            m_restart = true;
            break;
        }
        m_step = 2;
        break;
    case 2:
        if (!m_busy) {
            fn_802BE0CC();
        }
        break;
    }
}

/* Runs the hard mode menu (state 5): opens it (step 0); browses "Hard_new" and "Hard_Resume"
 * (only when m_hardResume is set) with sets 3 and 4, starts the hard mode stage sequence with
 * set 1 and closes to the one player menu with set 2 (step 1); step 2 enters m_nextState once the
 * scenes are idle. */
void Phase::phaseImpl::fn_802BD510() {
    /* Matching workaround: see fn_802BDB18. */
    UnkTitleSettings_802BE300::Values &current = s_settings.m_current;
    switch (m_step) {
    case 0:
        m_tours.fn_8003CE5C();
        m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("HardOpen", 1);
        m_tours.fn_8003C8D8(s_sceneNames[0], false);
        m_tours.fn_8003C8D8(s_sceneNames[1], true);
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(3);
        m_step = 1;
        break;
    case 1:
        if (fn_802B7D5C(1, 4)) {
            s_settings.m_returnState = m_state;
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE003, 0, NULL);
            fn_802BD2C4(current.subMenu[kHard] != 0);
            m_nextState = 7;
            m_restart = false;
            m_step = 2;
            Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                ->SetCopiedState(fn_802B7CE0());
        } else if (fn_802B7D5C(2, 4)) {
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("HardClose", 1);
            m_nextState = 4;
            m_restart = false;
            m_step = 2;
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE004, 0, NULL);
        } else if (fn_802B7D5C(3, 4)) {
            if (current.subMenu[kHard] > 0) {
                current.subMenu[kHard]--;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE002, 0, NULL);
            }
        } else if (fn_802B7D5C(4, 4) && m_hardResume) {
            if (current.subMenu[kHard] < 1) {
                current.subMenu[kHard]++;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE002, 0, NULL);
            }
        }
        bool changed;
        if (s_settings.m_redraw) {
            changed = true;
        } else {
            changed = memcmp(&s_settings.m_current, &s_settings.m_committed,
                             sizeof(s_settings.m_current)) != 0;
        }
        if (changed) {
            m_tours.fn_8003CEAC(s_sceneNames[1])
                ->fn_8003DA58(s_hardItems[current.subMenu[kHard]], 1);
            m_tours.fn_8003C8D8(s_sceneNames[0], false);
            m_tours.fn_8003C8D8(s_sceneNames[1], true);
            s_settings.fn_802BD7DC();
        }
        break;
    case 2:
        if (!m_busy) {
            fn_802BE0CC();
        }
        break;
    }
}

/* Goes to phase 10 (state 6). */
void Phase::phaseImpl::fn_802BD4E8() {
    Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(10);
}

/* State 8: at steps 0 and 1, goes to step 2 when fn_802BCC8C allows it, otherwise shows the
 * message 0x4A; at step 2, goes to phase 7. */
void Phase::phaseImpl::fn_802BD464() {
    switch (m_step) {
    case 0:
    case 1:
        /* The original compares the result with 1 (USA 0x802BD49C). */
        if (fn_802BCC8C() == true) {
            m_step = 2;
        } else {
            fn_802E585C(
                Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                0x4A, 0, 0);
        }
        break;
    case 2:
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            7);
        break;
    }
}

/* Draws the effect and the scenes once the project is loaded and has a texture list; returns
 * false until then. */
bool Phase::phaseImpl::UnkSlot2() {
    if (m_loaded) {
        if (!Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()
                 ->fn_802B5434(m_project)) {
            return false;
        }
        if (m_project->GetTexList() == lbl_805EE110) {
            return false;
        }
        m_effect->fn_80355EB0(m_project->GetTexList());
        m_tours.fn_8003C92C(m_project->GetTexList());
    }
    return true;
}

/* Starts the hard mode stage sequence (mode 6): field_0x20 of lbl_80584720 gets 1 to resume and
 * 0 to start a new game. */
void Phase::phaseImpl::fn_802BD2C4(bool resume) {
    Singleton<UnkObject_801E59B8, CreateStatic<UnkObject_801E59B8> >::Instance()->fn_801E5858(5);
    StageSequence::Manager::SetNextMode(6);
    if (resume) {
        lbl_80584720.field_0x20 = 1;
    } else {
        lbl_80584720.field_0x20 = 0;
    }
    fn_802062FC(&lbl_8057D6A0.field_0xCC);
    Fill<u8>(lbl_8057D6A0.field_0x148.field_0x0, 1, 3);
    m_stageStarted = true;
}

/* Loads the project, registers its two scenes and creates the effect; false when the project is
 * not loaded. */
bool Phase::phaseImpl::fn_802BD0B4() {
    m_project =
        Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5504(
            s_projectName);
    if (m_project != NULL) {
        RCPtr<CSceneList> scenes = m_project->fn_8036D598(0);
        m_tours.fn_8003CEF8(scenes, s_sceneNames, 2);
        m_effect = boost::shared_ptr<AdvCsdEffect>(new AdvCsdEffect(scenes));
        return true;
    }
    return false;
}

/* Opens the menu the title returns to (m_returnState, otherwise the title) and greys out the
 * select and back buttons when fn_802B7CC0 says so. */
void Phase::phaseImpl::fn_802BCF14() {
    m_tours.fn_8003CE5C();
    if (s_settings.m_returnState > 0) {
        fn_802BE0F4(s_settings.m_returnState, true);
    } else {
        fn_802BE0F4(2, true);
    }
    s_settings.m_returnState = -1;
    fn_802BCD00();
    if (fn_802B7CC0()) {
        RCPtr<CNode> node;
        node = m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003CBEC()->fn_803666B4("select_button");
        node->SetPattern(3);
        node = m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003CBEC()->fn_803666B4("back_button");
        node->SetPattern(3);
    }
}

/* Clears m_stageStarted. Shows "hardmode" in the one player menu when the save data's
 * field_0x1699 is set, otherwise hides it and moves a selection past "1P_Selct" back to the first
 * item. Shows "resume" in the hard mode menu and selects "Hard_Resume" when field_0x6C is non-zero,
 * otherwise hides it and selects "Hard_new" (the meanings of both fields are inferred: hard mode
 * unlocked, hard mode game saved). */
void Phase::phaseImpl::fn_802BCD00() {
    m_stageStarted = false;
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    RCPtr<CNode> hardMode =
        m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003CBEC()->fn_803666B4("hardmode");
    if (save->field_0x0.field_0x30.field_0x1699) {
        m_hardMode = true;
        hardMode->SetHidden(0);
    } else {
        m_hardMode = false;
        hardMode->SetHidden(1);
        if (s_settings.m_current.subMenu[kOnePlayer] > 1) {
            s_settings.m_current.subMenu[kOnePlayer] = 0;
        }
    }
    RCPtr<CNode> resume =
        m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003CBEC()->fn_803666B4("resume");
    if (save->field_0x0.field_0x30.progress.field_0x6C == 0) {
        resume->SetHidden(1);
        s_settings.m_current.subMenu[kHard] = 0;
        m_hardResume = false;
        if (s_settings.m_current.subMenu[kHard] > 0) {
            s_settings.m_current.subMenu[kHard] = 0;
        }
    } else {
        resume->SetHidden(0);
        s_settings.m_current.subMenu[kHard] = 1;
        m_hardResume = true;
    }
}

/* Returns whether both entries of field_0x20 of UnkObject_80051734 are set and their field_0x28
 * is not 1. */
bool Phase::phaseImpl::fn_802BCC8C() {
    unsigned int count = 0;
    for (unsigned int i = 0; i < 2; i++) {
        Fn8040DB6CEntry *entry =
            Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                ->field_0x20[i];
        if (entry != NULL && entry->field_0x28 != 1) {
            count++;
        }
    }
    return count >= 2;
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

bool Phase::UnkSlot2() {
    return m_impl->UnkSlot2();
}

} // namespace Title
} // namespace AdvReal
