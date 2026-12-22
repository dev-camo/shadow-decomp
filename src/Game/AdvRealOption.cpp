/* AdvReal::Option::Phase (file name inferred from the namespace/class name): the options menu of
 * the title screen. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/AdvRealOption.h"
#include "Game/AdvCsdEffect.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/Render.h"
#include "Game/SaveCycle.h"
#include "Game/Singleton.h"
#include "Game/TCsdSystem.h"
#include "Game/TGameDefaultParam.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/TPjsSceneTour.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_802B585C.h"
#include "Game/UnkObject_802B7534.h"
#include "Game/UnkObject_802BE4C0.h"
#include "Game/UnkObject_802BF214.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_802B7CC0.h"
#include "Game/fn_802C8308.h"
#include "Game/fn_80305AD8.h"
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
namespace Option {

/* The rows of the menu, in the order of s_rows (names inferred from the row nodes). */
enum { kRowSound, kRowVibe, kRowSystem, kRowSubtitle, kRowLoad, kRowAudio, kRowCount };

static const char *s_projectName = "csdFiles/Options";
/* The scenes of the project: the background, the menu and the choice text. */
static const char *const s_sceneNames[3] = {"backgound", "menu", "fontnull"};

/* The text ids that each row offers (the Sound row's list is built at run time from the BGM that
 * the save data has unlocked, see UnkOptionSettings_802B9EBC::fn_802B9084). */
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

/* The row at each place of the 3 x 2 grid of the menu (-1 would mark an empty place). */
static const int s_grid[3][2] = {
    {kRowSound, kRowVibe}, {kRowSystem, kRowSubtitle}, {kRowLoad, kRowAudio}};

/* The menu's settings (placeholder name after its constructor at USA (GUPE8P) 0x802B9EBC; member
 * names inferred): the values being edited and the values last committed. */
class UnkOptionSettings_802B9EBC {
  public:
    struct Values {
        /* 0x00 */ int gridRow; /* the selected place of s_grid */
        /* 0x04 */ int gridCol;
        /* 0x08 */ int first[kRowCount]; /* each row's first visible choice */
        /* 0x20 */ int value[kRowCount]; /* each row's selected choice */
    };

    UnkOptionSettings_802B9EBC() {
        fn_802B9EEC();
    }

    /* Clears the values, commits them and sets field_0x74 to -1. */
    void fn_802B9EEC() {
        memset(&m_current, 0, sizeof(m_current));
        fn_802B8F14();
        field_0x74 = -1;
    }

    /* Commits the values (behaviour from the body). */
    void fn_802B8F14() {
        m_committed = m_current;
        m_redraw = false;
    }
    /* Returns to the committed values. */
    void fn_802B95D4() {
        m_current = m_committed;
        m_redraw = false;
    }
    /* Reads the values from lbl_8057D6A0 and builds the Sound row's list. */
    void fn_802B9084(bool languageOffset);
    /* Does nothing. */
    void fn_802B9D1C();

    /* 0x00 */ Values m_current;
    /* 0x38 */ Values m_committed;
    /* 0x70 */ bool m_redraw;  /* set when the phase changes state, cleared on commit */
    /* 0x74 */ int field_0x74; /* only ever set to -1 */
};
CHECK_SIZEOF(UnkOptionSettings_802B9EBC::Values, 0x38);
CHECK_SIZEOF(UnkOptionSettings_802B9EBC, 0x78);

static UnkOptionSettings_802B9EBC s_settings;

class Phase::phaseImpl {
  public:
    phaseImpl();
    ~phaseImpl();
    bool UnkSlot1();
    bool UnkSlot2();
    void fn_802B9BB4(int state, bool restart);
    void fn_802B9B10();
    void fn_802B9638();
    void fn_802B9230();
    void fn_802B8F78();
    void fn_802B8E14();
    void fn_802B8C94();
    void fn_802B87A8(int row, bool editing);
    bool fn_802B8478();
    bool fn_802B840C();
    void fn_802B81CC();
    void fn_802B7F30();

    /* 0 loads, 1 browses, 2 edits a row, 3 applies and restarts, 4 loads the save data, 5
     * closes, 6 failed (see UnkSlot1). */
    /* 0x00 */ int m_state;
    /* 0x04 */ u8 field_0x4[0x8 - 0x4];
    /* 0x08 */ int m_step;
    /* 0x0C */ Chao::CSD::CProject *m_project;
    /* 0x10 */ UnkSceneTourList_8003CEF8 m_tours;
    /* 0x1C */ bool m_busy; /* the last result of m_tours.fn_8003CDF4 */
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
    : m_state(0), m_ready(false), m_noSubtitle(false), m_languageOffset(false), m_noAudio(false),
      m_bgmPlaying(false), m_applied(false) {
    fn_80173834(0.0f, 1);
    m_noAudio = true;
    s_settings.fn_802B9084(m_languageOffset);
    s_settings.fn_802B8F14();
}

void UnkOptionSettings_802B9EBC::fn_802B9D1C() {}

/* Matching workaround: #pragma auto_inline on/reset around phaseImpl::~phaseImpl() keeps
 * boost::checked_delete<phaseImpl> out of line under -inline noauto (USA (GUPE8P) 0x802B7EB4,
 * which calls this destructor) as in Game/AdvRealSynopsis.cpp. Without it the file has no
 * checked_delete<phaseImpl> and scoped_ptr<phaseImpl>::~scoped_ptr (USA 0x802B7E68) differs. The
 * destructor itself stays out of line because its member destructors are inline calls. Revisit if
 * a cleaner inline trigger is found. */
#pragma auto_inline on
Phase::phaseImpl::~phaseImpl() {
    s_settings.fn_802B9D1C();
    if (s_rows[kRowSound].choices != NULL) {
        delete[] s_rows[kRowSound].choices;
        s_rows[kRowSound].choices = NULL;
    }
}
#pragma auto_inline reset

/* Runs the step of the state, then updates the scenes and the effect; always returns true.
 * Unchecked contract: m_effect must exist. When the project fails to load, fn_802B9B10 enters
 * state 6 without creating m_effect (fn_802B8478 returns false first), and the m_effect call at
 * the end of that same step goes through an empty pointer. No state handles 6 afterwards; this
 * is the shipped control flow. */
bool Phase::phaseImpl::UnkSlot1() {
    m_ready = false;
    switch (m_state) {
    case 0:
        fn_802B9B10();
        break;
    case 1:
        fn_802B9638();
        break;
    case 2:
        fn_802B9230();
        break;
    case 3:
        fn_802B8E14();
        break;
    case 4:
        fn_802B8F78();
        break;
    case 5:
        fn_802B8C94();
        break;
    }
    m_busy = m_tours.fn_8003CDF4();
    m_effect->fn_80355F54();
    return true;
}

/* Enters state at step 0 when restart is true, otherwise at step 1, and asks for a redraw. */
void Phase::phaseImpl::fn_802B9BB4(int state, bool restart) {
    m_state = state;
    if (restart) {
        m_step = 0;
    } else {
        m_step = 1;
    }
    s_settings.m_redraw = true;
}

/* Loads the project and opens the menu (state 1), or fails (state 6). */
void Phase::phaseImpl::fn_802B9B10() {
    if (fn_802B8478()) {
        fn_802B7F30();
        m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("BGOpen", 1);
        m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("MenuOpen", 1);
        fn_802B9BB4(1, true);
    } else {
        fn_802B9BB4(6, true);
    }
}

/* Browses the grid with sets 3 to 6, edits the row with set 1 and closes with set 2; when the
 * selection or the state has changed, moves the menu to the selected row and commits. */
void Phase::phaseImpl::fn_802B9638() {
    if (m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DBB0() &&
        fn_802E5810(
            Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance())) {
        m_ready = true;
        bool ok;
        if (fn_802B7D5C(3, 4)) {
            if (s_settings.m_current.gridRow > 0) {
                int r = s_settings.m_current.gridRow - 1;
                int c = s_settings.m_current.gridCol;
                if (m_noAudio && r * 2 + c == kRowAudio) {
                    ok = false;
                } else if (m_noSubtitle && r * 2 + c == kRowSubtitle) {
                    ok = false;
                } else if (s_grid[r][c] == -1) {
                    ok = false;
                } else {
                    ok = true;
                }
                if (ok) {
                    s_settings.m_current.gridRow--;
                    fn_801D560C(Singleton<UnkSoundManager_80053164,
                                          CreateStatic<UnkSoundManager_80053164> >::Instance(),
                                0xE002, 0, NULL);
                }
            }
        } else if (fn_802B7D5C(4, 4)) {
            if (s_settings.m_current.gridRow < 2) {
                int r = s_settings.m_current.gridRow + 1;
                int c = s_settings.m_current.gridCol;
                if (m_noAudio && r * 2 + c == kRowAudio) {
                    ok = false;
                } else if (m_noSubtitle && r * 2 + c == kRowSubtitle) {
                    ok = false;
                } else if (s_grid[r][c] == -1) {
                    ok = false;
                } else {
                    ok = true;
                }
                if (ok) {
                    s_settings.m_current.gridRow++;
                    fn_801D560C(Singleton<UnkSoundManager_80053164,
                                          CreateStatic<UnkSoundManager_80053164> >::Instance(),
                                0xE002, 0, NULL);
                }
            }
        } else if (fn_802B7D5C(5, 4)) {
            if (s_settings.m_current.gridCol > 0) {
                int r = s_settings.m_current.gridRow;
                int c = s_settings.m_current.gridCol - 1;
                if (m_noAudio && r * 2 + c == kRowAudio) {
                    ok = false;
                } else if (m_noSubtitle && r * 2 + c == kRowSubtitle) {
                    ok = false;
                } else if (s_grid[r][c] == -1) {
                    ok = false;
                } else {
                    ok = true;
                }
                if (ok) {
                    s_settings.m_current.gridCol--;
                    fn_801D560C(Singleton<UnkSoundManager_80053164,
                                          CreateStatic<UnkSoundManager_80053164> >::Instance(),
                                0xE002, 0, NULL);
                }
            }
        } else if (fn_802B7D5C(6, 4)) {
            if (s_settings.m_current.gridCol < 1) {
                int r = s_settings.m_current.gridRow;
                int c = s_settings.m_current.gridCol + 1;
                if (m_noAudio && r * 2 + c == kRowAudio) {
                    ok = false;
                } else if (m_noSubtitle && r * 2 + c == kRowSubtitle) {
                    ok = false;
                } else if (s_grid[r][c] == -1) {
                    ok = false;
                } else {
                    ok = true;
                }
                if (ok) {
                    s_settings.m_current.gridCol++;
                    fn_801D560C(Singleton<UnkSoundManager_80053164,
                                          CreateStatic<UnkSoundManager_80053164> >::Instance(),
                                0xE002, 0, NULL);
                }
            }
        } else if (fn_802B7D5C(1, 4)) {
            fn_802B9BB4(2, true);
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE003, 0, NULL);
        } else if (fn_802B7D5C(2, 4)) {
            fn_802B9BB4(5, true);
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE004, 0, NULL);
        }

        bool changed;
        if (s_settings.m_redraw) {
            changed = true;
        } else {
            changed = memcmp(&s_settings.m_current, &s_settings.m_committed,
                             sizeof(s_settings.m_current)) != 0;
        }
        if (changed) {
            int row = s_grid[s_settings.m_current.gridRow][s_settings.m_current.gridCol];
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003D9B0();
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58(s_rows[row].node, 1);
            s_settings.fn_802B8F14();
        }
    }
}

/* Edits the selected row: sets 3 and 4 step its choice (repeating while held, two steps apart);
 * set 1 confirms (the Sound row plays the chosen BGM, the Load row loads the save data, other rows
 * apply a change), set 2 cancels. */
void Phase::phaseImpl::fn_802B9230() {
    int row = s_grid[s_settings.m_current.gridRow][s_settings.m_current.gridCol];
    if (!m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DBB0()) {
        return;
    }
    m_ready = true;
    if (m_repeatDelay != 0) {
        m_repeatDelay--;
        return;
    }

    if (fn_802B7D00(3, 4)) {
        if (s_settings.m_current.value[row] > 0) {
            s_settings.m_current.value[row]--;
            m_repeatDelay = 2;
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE002, 0, NULL);
            if (s_settings.m_current.value[row] < s_settings.m_current.first[row]) {
                s_settings.m_current.first[row] = s_settings.m_current.value[row];
            }
        }
    } else if (fn_802B7D00(4, 4)) {
        if (s_settings.m_current.value[row] < s_rows[row].count - 1) {
            s_settings.m_current.value[row]++;
            m_repeatDelay = 2;
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE002, 0, NULL);
            if (s_settings.m_current.value[row] > s_settings.m_current.first[row] + 6) {
                s_settings.m_current.first[row] = s_settings.m_current.value[row] - 6;
            }
        }
    } else if (fn_802B7D5C(1, 4)) {
        switch (row) {
        case kRowLoad:
            fn_802B9BB4(4, true);
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE003, 0, NULL);
            break;
        case kRowSound: {
            int bgm;
            int index = 0;
            UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
            for (bgm = 0; bgm < fn_801E5038(UnkObject_800BB74C::Instance()); bgm++) {
                if (save->field_0x0.field_0x30.field_0x16E4.fn_801E5774(bgm)) {
                    if (index == s_settings.m_current.value[row]) {
                        Singleton<UnkBgmSelector_802C8460,
                                  CreateStatic<UnkBgmSelector_802C8460> >::Instance()
                            ->fn_802C839C(0);
                        fn_801D524C(Singleton<UnkSoundManager_80053164,
                                              CreateStatic<UnkSoundManager_80053164> >::Instance(),
                                    fn_801E4FE0(UnkObject_800BB74C::Instance(), bgm));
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
            if (fn_802B840C()) {
                fn_802B81CC();
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE003, 0, NULL);
                fn_802B9BB4(1, true);
            }
            break;
        case kRowSubtitle:
            if (fn_802B840C()) {
                fn_802B9BB4(3, true);
                fn_80173878(1.0f, 0, 1);
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE003, 0, NULL);
            }
            break;
        }
    } else if (fn_802B7D5C(2, 4)) {
        if (m_bgmPlaying) {
            Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
                ->fn_802C839C(3);
            m_bgmPlaying = false;
        }
        s_settings.fn_802B95D4();
        fn_802B9BB4(1, true);
        fn_801D560C(Singleton<UnkSoundManager_80053164,
                              CreateStatic<UnkSoundManager_80053164> >::Instance(),
                    0xE004, 0, NULL);
    }
}

void UnkOptionSettings_802B9EBC::fn_802B9084(bool languageOffset) {
    m_current.value[kRowAudio] = lbl_8057D6A0.field_0x58.field_0x4;
    m_current.value[kRowVibe] = lbl_8057D6A0.field_0x7C.enabled == 0;
    m_current.value[kRowSound] = 0;
    if (languageOffset) {
        m_current.value[kRowSubtitle] = lbl_8057D6A0.field_0x58.language - 1;
    } else {
        m_current.value[kRowSubtitle] = lbl_8057D6A0.field_0x58.language;
    }
    m_current.value[kRowLoad] = 0;
    switch (lbl_8057D6A0.field_0x78.mode) {
    case 0:
        m_current.value[kRowSystem] = 0;
        break;
    case 1:
        m_current.value[kRowSystem] = 1;
        break;
    case 2:
        m_current.value[kRowSystem] = 2;
        break;
    }
    m_current.first[kRowAudio] = 0;
    m_current.first[kRowVibe] = 0;
    m_current.first[kRowSound] = 0;
    m_current.first[kRowSubtitle] = 0;
    m_current.first[kRowLoad] = 0;
    m_current.first[kRowSystem] = 0;

    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    int bgm;
    s_rows[kRowSound].count = 0;
    for (bgm = 0; bgm < fn_801E5038(UnkObject_800BB74C::Instance()); bgm++) {
        if (save->field_0x0.field_0x30.field_0x16E4.fn_801E5774(bgm)) {
            s_rows[kRowSound].count++;
        }
    }
    if (s_rows[kRowSound].choices != NULL) {
        delete[] s_rows[kRowSound].choices;
        s_rows[kRowSound].choices = NULL;
    }
    if (s_rows[kRowSound].count != 0) {
        int *choices = new int[s_rows[kRowSound].count];
        int index;
        for (bgm = 0, index = 0; bgm < fn_801E5038(UnkObject_800BB74C::Instance()); bgm++) {
            if (save->field_0x0.field_0x30.field_0x16E4.fn_801E5774(bgm)) {
                choices[index] = bgm + 0x17D4;
                index++;
            }
        }
        s_rows[kRowSound].choices = choices;
    }
}

/* Loads the save data (state 4): when the loaded subtitle language differs, restarts (state 3);
 * otherwise commits and returns to browsing. */
void Phase::phaseImpl::fn_802B8F78() {
    switch (m_step) {
    case 0:
        m_saveTask =
            new SaveCycle::CycleTask(UnkLayerManager_80046178::Instance()->GetLevel(15), 1);
        m_step = 1;
        break;
    case 1:
        if (fn_802B8DF0(m_saveTask)) {
            m_saveTask->m_flags |= 1;
            Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
                ->fn_802C839C(3);
            s_settings.fn_802B9084(m_languageOffset);
            if (s_settings.m_current.value[kRowSubtitle] !=
                s_settings.m_committed.value[kRowSubtitle]) {
                fn_802B9BB4(3, true);
                fn_80173878(1.0f, 0, 1);
            } else {
                s_settings.fn_802B8F14();
                fn_802B9BB4(1, true);
            }
        }
        break;
    }
}

/* Restarts the title (state 3): once the fade has ended, applies and commits the settings, then
 * fades back and returns to browsing. */
void Phase::phaseImpl::fn_802B8E14() {
    m_ready = true;
    switch (m_step) {
    case 0:
        if (fn_80044E10() == 1 &&
            fn_802E5810(
                Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance())) {
            m_step = 1;
        }
        break;
    case 1:
        fn_802B81CC();
        s_settings.fn_802B8F14();
        m_step = 3;
        fn_80173834(0.0f, 1);
        break;
    case 2:
        if (fn_802B8DF0(m_saveTask)) {
            m_saveTask->m_flags |= 1;
            fn_80173834(0.0f, 1);
            m_step = 3;
        }
        break;
    case 3:
        if (fn_80044E10() == 0) {
            fn_802B9BB4(1, true);
        }
        break;
    }
}

} // namespace Option
} // namespace AdvReal

/* Declared extern "C" in SaveCycle.h; defined here between the Option methods that call it. */
bool fn_802B8DF0(const SaveCycle::CycleTask *task) {
    return task->m_cycle->fn_802E3E34();
}

namespace AdvReal {
namespace Option {

/* Closes the menu (state 5): plays the closing motions, saves when field_0x1 of the rumble option
 * is set, fades out and tells the phase holder to go to phase 1. */
void Phase::phaseImpl::fn_802B8C94() {
    switch (m_step) {
    case 0:
        m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("BGClose", 1);
        m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("MenuClose", 1);
        m_step = 1;
        break;
    case 1:
        if (!m_busy) {
            if (lbl_8057D6A0.field_0x7C.field_0x1) {
                m_saveTask =
                    new SaveCycle::CycleTask(UnkLayerManager_80046178::Instance()->GetLevel(15), 2);
                m_step = 2;
            } else {
                m_step = 3;
                fn_80173834(0.0f, 1);
            }
        }
        break;
    case 2:
        if (fn_802B8DF0(m_saveTask)) {
            m_saveTask->m_flags |= 1;
            fn_80173834(0.0f, 1);
            m_step = 3;
        }
        break;
    case 3:
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            1);
        break;
    }
}

/* Draws the title of the selected row at its box and the row's choices. Returns false while the
 * project is not registered or has no texture list. Requires the first UnkSlot1 step to have
 * written m_project, which is passed to fn_802B5434 before anything checks it. */
bool Phase::phaseImpl::UnkSlot2() {
    if (!Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5434(
            m_project)) {
        return false;
    }
    if (m_project->GetTexList() == lbl_805EE110) {
        return false;
    }
    m_effect->fn_80355EB0(m_project->GetTexList());
    m_tours.fn_8003C92C(m_project->GetTexList());

    switch (m_state) {
    case 1: {
        int row = s_grid[s_settings.m_current.gridRow][s_settings.m_current.gridCol];
        RCPtr<CNode> box =
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003CBEC()->fn_803666B4(s_rows[row].box);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEC5C(
            1.0f, 0);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BED7C(
            s_rows[row].title, 1, box, false);
        fn_802B87A8(row, false);
        break;
    }
    case 2:
    case 3: {
        int row = s_grid[s_settings.m_current.gridRow][s_settings.m_current.gridCol];
        RCPtr<CNode> box =
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003CBEC()->fn_803666B4(s_rows[row].box);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEC5C(
            1.0f, 0);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BED7C(
            s_rows[row].title, 1, box, false);
        fn_802B87A8(row, true);
        break;
    }
    }
    return true;
}

/* Draws the visible choices of row at the "fontnull" text nodes, the selected one in colour 2,
 * at full alpha while editing and half alpha otherwise. Only draws while the menu is ready. */
void Phase::phaseImpl::fn_802B87A8(int row, bool editing) {
    if (m_ready) {
        const Row &entry = s_rows[row];
        float alpha;
        if (editing) {
            alpha = 1.0f;
        } else {
            alpha = 0.5f;
        }
        for (int i = 0; i < entry.count; i++) {
            if (i < s_settings.m_current.first[row]) {
                continue;
            }
            if (i > s_settings.m_current.first[row] + 6) {
                break;
            }
            RCPtr<CNode> node = m_tours.fn_8003CEAC(s_sceneNames[2])
                                    ->fn_8003CBEC()
                                    ->fn_803666B4(s_textNodes[i - s_settings.m_current.first[row]]);
            if (i == s_settings.m_current.value[row]) {
                Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                    ->fn_802BEC5C(alpha, 2);
            } else {
                Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                    ->fn_802BEC5C(alpha, 0);
            }
            Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                ->fn_802BED7C(entry.choices[i], 1, node, false);
            Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                ->fn_802BEC5C(1.0f, 0);
        }
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEC5C(
            1.0f, 0);
    }
}

/* Loads the project, creates the tours of its three scenes and the effect of its scene list;
 * returns whether the project loaded (the tour creation's result is not checked). */
bool Phase::phaseImpl::fn_802B8478() {
    m_project =
        Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5504(
            s_projectName);
    if (m_project != NULL) {
        RCPtr<CSceneList> scenes = m_project->fn_8036D598(0);
        m_tours.fn_8003CEF8(scenes, s_sceneNames, 3);
        m_tours.fn_8003C8D8(s_sceneNames[0], true);
        m_tours.fn_8003C8D8(s_sceneNames[1], true);
        m_effect = boost::shared_ptr<AdvCsdEffect>(new AdvCsdEffect(scenes));
        return true;
    }
    return false;
}

/* Whether the Audio, Vibe, Subtitle or System value differs from the committed one. */
bool Phase::phaseImpl::fn_802B840C() {
    if (s_settings.m_current.value[kRowAudio] != s_settings.m_committed.value[kRowAudio]) {
        return true;
    }
    if (s_settings.m_current.value[kRowVibe] != s_settings.m_committed.value[kRowVibe]) {
        return true;
    }
    if (s_settings.m_current.value[kRowSubtitle] != s_settings.m_committed.value[kRowSubtitle]) {
        return true;
    }
    if (s_settings.m_current.value[kRowSystem] != s_settings.m_committed.value[kRowSystem]) {
        return true;
    }
    return false;
}

/* Applies the changed values: the voice language, the rumble option, the text language (which
 * reloads the project's texture list and the message data) and the sound mode, then copies the
 * options to the save data and commits. */
void Phase::phaseImpl::fn_802B81CC() {
    /* Matching workaround: the settings are read through a local reference. The original keeps
     * the address of s_settings in one saved register across all the calls; naming s_settings at
     * each use reloads it after every call instead. Revisit if the original source form of this
     * function (e.g. a settings accessor) is identified. */
    UnkOptionSettings_802B9EBC &settings = s_settings;

    if (settings.m_current.value[kRowAudio] != settings.m_committed.value[kRowAudio]) {
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(0);
        lbl_8057D6A0.field_0x58.fn_801DF6A0(settings.m_current.value[kRowAudio], false);
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(3);
    }
    if (settings.m_current.value[kRowVibe] != settings.m_committed.value[kRowVibe]) {
        fn_80305AF0(&lbl_8057D6A0.field_0x7C, settings.m_current.value[kRowVibe] == 0);
        fn_8034DF48(4, -2);
    }
    if (settings.m_current.value[kRowSubtitle] != settings.m_committed.value[kRowSubtitle]) {
        if (m_languageOffset) {
            int language = settings.m_current.value[kRowSubtitle] + 1;
            lbl_805EE180 = language;
            lbl_8057D6A0.field_0x58.language = static_cast<UnkLanguage>(language);
        } else {
            lbl_805EE180 = settings.m_current.value[kRowSubtitle];
            lbl_8057D6A0.field_0x58.language =
                static_cast<UnkLanguage>(settings.m_current.value[kRowSubtitle]);
        }
        Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5760(
            m_project, s_projectName);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEF78();
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEFB4();
    }
    if (settings.m_current.value[kRowSystem] != settings.m_committed.value[kRowSystem]) {
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(0);
        switch (settings.m_current.value[kRowSystem]) {
        case 0:
            fn_80305B88(&lbl_8057D6A0.field_0x78, 0);
            break;
        case 1:
            fn_80305B88(&lbl_8057D6A0.field_0x78, 1);
            break;
        case 2:
            fn_80305B88(&lbl_8057D6A0.field_0x78, 2);
            break;
        }
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(3);
    }

    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    if (save != NULL) {
        save->field_0x0.field_0x18.language = lbl_8057D6A0.field_0x58.language;
        save->field_0x0.field_0x18.field_0x4 = lbl_8057D6A0.field_0x58.field_0x4;
        save->field_0x0.field_0x18.field_0x8 = lbl_8057D6A0.field_0x78.mode;
        save->field_0x0.field_0x18.field_0xC = lbl_8057D6A0.field_0x7C.enabled;
    }
    settings.m_committed = settings.m_current;
    m_applied = true;
#if !defined(VERSION_GUPE8P)
    Singleton<UnkObject_802BE4C0, CreateStatic<UnkObject_802BE4C0> >::Instance()->fn_802BE810();
    Singleton<UnkObject_802BE4C0, CreateStatic<UnkObject_802BE4C0> >::Instance()->fn_802BE410();
#endif
}

/* Starts the scenes, hides the icons of the disabled rows and, when fn_802B7CC0 is true (never),
 * sets pattern 3 on the select and exit buttons. */
void Phase::phaseImpl::fn_802B7F30() {
    m_tours.fn_8003CE5C();
    if (m_noAudio) {
        RCPtr<CNode> node =
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003CBEC()->fn_803666B4("icn_audio");
        node->SetHidden(1);
    }
    if (m_noSubtitle) {
        RCPtr<CNode> node =
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003CBEC()->fn_803666B4("icn_subtitle");
        node->SetHidden(1);
    }
    if (fn_802B7CC0()) {
        RCPtr<CNode> node;
        node = m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003CBEC()->fn_803666B4("select_btn");
        node->SetPattern(3);
        node = m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003CBEC()->fn_803666B4("exit_btn");
        node->SetPattern(3);
    }
    m_repeatDelay = 0;
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

bool Phase::UnkSlot2() {
    return m_impl->UnkSlot2();
}

} // namespace Option
} // namespace AdvReal
