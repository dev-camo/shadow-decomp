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
#include "Game/TPjsEventActionManager.h"
#include "Game/TPjsSceneTour.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_801E59B8.h"
#include "Game/UnkObject_802B585C.h"
#include "Game/UnkObject_802B7534.h"
#include "Game/UnkObject_802BF214.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_802062FC.h"
#include "Game/fn_802B7CC0.h"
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

namespace AdvReal {
namespace StoryLibrary {

/* Returns whether any of the 0x200 bits is set. */
bool fn_802BCABC(const UnkBits_801E5734 *bits) {
    for (int i = 0; i < 0x200; i++) {
        if (bits->fn_801E5774(i)) {
            return true;
        }
    }
    return false;
}

class Phase::phaseImpl {
  public:
    phaseImpl(int arg);
    ~phaseImpl();
    bool UnkSlot1();
    bool UnkSlot2();
    void fn_802BC890();
    void fn_802BC468();
    void fn_802BBD48();
    void fn_802BBCB8();
    void fn_802BBBB8();
    void fn_802BBB2C();
    void fn_802BA0B0();
    void fn_802BAA2C();
    void fn_802BB190();
    void fn_802BA1CC();
    void fn_802BA738();
    void fn_802BA838();
    void fn_802BABD4();
    bool fn_802BB7F8();
    u8 fn_802BB3E4();
    bool fn_802BB408();
    bool fn_802BB430();
    void fn_802BB45C();
    void fn_802BB4C4();
    void fn_802BB584();
    void fn_802BB5EC();

    /* 0x000 */ int m_state;
    /* 0x004 */ u8 field_0x4[0x8 - 0x4];
    /* 0x008 */ int m_step;
    /* 0x00C */ Chao::CSD::CProject *m_project;
    /* 0x010 */ UnkSceneTourList_8003CEF8 m_tours;
    /* 0x01C */ bool m_busy;   /* the last result of m_tours.fn_8003CDF4 */
    /* 0x01D */ u8 field_0x1D; /* the constructor's argument: open the library directly */
    /* 0x020 */ RCPtr<CNode> m_nodes[55];
    /* 0x0FC */ boost::shared_ptr<AdvCsdEffect> m_effect;
    /* 0x104 */ int m_item;       /* selected title menu item (name inferred) */
    /* 0x108 */ int m_entry;      /* selected entry, counted from 1 (name inferred) */
    /* 0x10C */ int m_page;       /* page of m_entry, counted from 1 (name inferred) */
    /* 0x110 */ int m_pageCount;  /* name inferred */
    /* 0x114 */ int m_entryCount; /* unlocked entries (name inferred) */
    /* 0x118 */ int m_moveDelay;  /* frames left before the next move (name inferred) */
};
CHECK_SIZEOF(Phase::phaseImpl, 0x11C);

static const char *s_projectName = "csdFiles/Story_Library";

/* The scenes of the project. */
static const char *const s_sceneNames[7] = {"Background", "StoryRoute", "SRIconsBG", "Window",
                                            "PageNumber", "WindowLib",  "Buttons"};

Phase::phaseImpl::phaseImpl(int arg)
    : m_state(0), field_0x1D(arg), m_item(0), m_entry(0), m_page(0) {
    fn_80173834(0.0f, 1);
}

/* Matching workaround: #pragma auto_inline on/reset around phaseImpl::~phaseImpl() keeps
 * boost::checked_delete<phaseImpl> out of line under -inline noauto (USA (GUPE8P) 0x802BA02C,
 * which calls this destructor) as in Game/AdvRealOption.cpp. Revisit with that file. */
#pragma auto_inline on
Phase::phaseImpl::~phaseImpl() {}
#pragma auto_inline reset

/* Runs the step of the state, then updates the scenes and the effect; always returns true.
 * Unchecked contract: m_effect must exist. When the project fails to load, fn_802BC890 enters
 * state 6 without creating m_effect (fn_802BB7F8 returns false first), and the m_effect call at
 * the end of that same step goes through an empty pointer. No state handles 6 afterwards; this
 * is the shipped control flow. */
bool Phase::phaseImpl::UnkSlot1() {
    switch (m_state) {
    case 0:
        fn_802BC890();
        break;
    case 1:
        fn_802BC468();
        break;
    case 2:
        fn_802BBD48();
        break;
    case 3:
        fn_802BBCB8();
        break;
    case 4:
        fn_802BBBB8();
        break;
    case 5:
        fn_802BBB2C();
        break;
    }
    m_busy = m_tours.fn_8003CDF4();
    m_effect->fn_80355F54();
    return true;
}

/* Loads the project and opens the library (state 2) when the constructor's flag is set, otherwise
 * the story route (state 1, with BGM 3); fails to state 6. */
void Phase::phaseImpl::fn_802BC890() {
    if (fn_802BB7F8()) {
        fn_802BB5EC();
        if (field_0x1D) {
            m_state = 2;
            m_step = 0;
        } else {
            m_state = 1;
            m_step = 0;
            Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
                ->fn_802C839C(3);
        }
    } else {
        m_state = 6;
        m_step = 0;
    }
}

/* Runs the title menu (state 1): opens the window and the story route (step 0), waits for the
 * window and plays "Select" (step 1), then browses the items with sets 3 and 4, skipping the
 * unavailable ones, starts the chosen item with set 1 and closes with set 2 (step 2); step 3 goes
 * to state 4. */
void Phase::phaseImpl::fn_802BC468() {
    switch (m_step) {
    case 0:
        m_tours.fn_8003CEAC(s_sceneNames[3])->fn_8003DA58("Open", 1);
        m_tours.fn_8003C8D8(s_sceneNames[3], true);
        m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("StoryOpen", 1);
        m_tours.fn_8003C8D8(s_sceneNames[0], true);
        m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("StoryOpen", 1);
        m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003DA58("StoryOpen", 1);
        m_tours.fn_8003CEAC(s_sceneNames[6])->fn_8003DA58("DefaultAnim", 1);
        m_tours.fn_8003C8D8(s_sceneNames[6], true);
        if (fn_802BB430()) {
            m_item = 1;
        }
        m_step = 1;
        break;
    case 1:
        if (m_tours.fn_8003CEAC(s_sceneNames[3])->fn_8003DBB0()) {
            m_tours.fn_8003CEAC(s_sceneNames[3])->fn_8003DA58("Select", 2);
            m_step = 2;
        }
        break;
    case 2:
        if (fn_802B7D5C(3, 4) || fn_802B7D5C(4, 4)) {
            int previous = m_item;
            int direction = 1;
            if (fn_802B7D5C(3, 4)) {
                direction = -1;
            }
            while (direction != 0) {
                m_item += direction;
                if (m_item > 3) {
                    m_item = 0;
                } else if (m_item < 0) {
                    m_item = 3;
                }
                if (m_item == previous) {
                    break;
                }
                switch (m_item) {
                case 1:
                    if (fn_802BB430()) {
                        direction = 0;
                    }
                    break;
                case 2:
                    if (fn_802BB408()) {
                        direction = 0;
                    }
                    break;
                case 3:
                    if (fn_802BB3E4()) {
                        direction = 0;
                    }
                    break;
                default:
                    direction = 0;
                    break;
                }
            }
            if (m_item != previous) {
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE002, 0, NULL);
            }
        } else if (fn_802B7D5C(1, 4)) {
            switch (m_item) {
            case 0:
                fn_802BB584();
                m_state = 3;
                m_step = 0;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE003, 0, NULL);
                Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                    ->SetCopiedState(fn_802B7CE0());
                break;
            case 1:
                m_state = 5;
                m_step = 0;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE003, 0, NULL);
                Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                    ->SetCopiedState(fn_802B7CE0());
                break;
            case 2:
                fn_802BB4C4();
                m_state = 2;
                m_step = 0;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE003, 0, NULL);
                break;
            case 3:
                fn_802BB45C();
                m_state = 3;
                m_step = 0;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE003, 0, NULL);
                Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                    ->SetCopiedState(fn_802B7CE0());
                break;
            }
        } else if (fn_802B7D5C(2, 4)) {
            m_step = 3;
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE004, 0, NULL);
        }
        break;
    case 3:
        m_state = 4;
        m_step = 0;
        break;
    }
    fn_802BB190();
    fn_802BAA2C();
}

/* Runs the library (state 2). Step 0 opens the library (from the title menu, or directly when the
 * constructor's flag is set, with BGM 4), step 1 waits for the window, step 2 browses the entries:
 * set 1 starts the selected one, sets 3 and 4 move by one entry and sets 9 and 8 by one page (with
 * a two-frame delay after each move), set 2 goes back to the title menu; step 3 waits for the
 * scenes and returns to state 1. The page display and the route are redrawn every frame. */
void Phase::phaseImpl::fn_802BBD48() {
    fn_802BA738();
    switch (m_step) {
    case 0:
        if (field_0x1D) {
            m_item = 2;
            fn_802BB190();
            m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("LibraryOpen", 1);
            m_tours.fn_8003C8D8(s_sceneNames[0], true);
            m_tours.fn_8003CEAC(s_sceneNames[6])->fn_8003DA58("DefaultAnim", 1);
            m_tours.fn_8003C8D8(s_sceneNames[6], true);
            Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
                ->fn_802C839C(4);
        } else {
            m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("LibraryOpen", 1);
            m_tours.fn_8003CEAC(s_sceneNames[3])->fn_8003DA58("Close", 1);
        }
        m_tours.fn_8003CEAC(s_sceneNames[5])->fn_8003DA58("Open", 1);
        m_tours.fn_8003C8D8(s_sceneNames[5], true);
        m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003DA58("Open", 1);
        m_tours.fn_8003C8D8(s_sceneNames[4], true);
        m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003CBEC()->fn_803666B4("R2")->SetPattern(1);
        m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003CBEC()->fn_803666B4("L1")->SetPattern(1);
        m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("LibraryOpen", 1);
        m_tours.fn_8003C8D8(s_sceneNames[1], true);
        m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003DA58("LibraryOpen", 1);
        m_tours.fn_8003C8D8(s_sceneNames[2], true);
        field_0x1D = 0;
        m_moveDelay = 0;
        m_step = 1;
        break;
    case 1:
        if (m_tours.fn_8003CEAC(s_sceneNames[5])->fn_8003DBB0()) {
            m_step = 2;
        }
        break;
    case 2:
        if (m_moveDelay != 0) {
            m_moveDelay--;
        } else if (fn_802B7D5C(1, 4)) {
            fn_802BB4C4();
            m_state = 3;
            m_step = 0;
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE003, 0, NULL);
            Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                ->SetCopiedState(fn_802B7CE0());
        } else if (fn_802B7D00(3, 4)) {
            if (m_entry > 1) {
                m_entry--;
                m_page = m_entry / 8 + (m_entry % 8 != 0 ? 1 : 0);
                m_moveDelay = 2;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE002, 0, NULL);
            }
        } else if (fn_802B7D00(4, 4)) {
            if (m_entry < m_entryCount) {
                m_entry++;
                m_page = m_entry / 8 + (m_entry % 8 != 0 ? 1 : 0);
                m_moveDelay = 2;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE002, 0, NULL);
            }
        } else if (fn_802B7D00(9, 4)) {
            if (m_page > 1) {
                m_page--;
                m_entry -= 8;
                m_moveDelay = 2;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE002, 0, NULL);
                m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003D9B0();
                m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003DA58("arrowL", 1);
            }
        } else if (fn_802B7D00(8, 4)) {
            if (m_page < m_pageCount) {
                m_page++;
                m_entry += 8;
                if (m_entry > m_entryCount) {
                    m_entry = m_entryCount;
                }
                m_moveDelay = 2;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE002, 0, NULL);
                m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003D9B0();
                m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003DA58("arrowR", 1);
            }
        } else if (fn_802B7D5C(2, 4)) {
            m_tours.fn_8003CEAC(s_sceneNames[5])->fn_8003DA58("Close", 1);
            m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003DA58("Close", 1);
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("LibraryClose", 1);
            m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003DA58("LibraryClose", 1);
            m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("StoryOpen", 1);
            m_tours.fn_8003CEAC(s_sceneNames[3])->fn_8003DA58("Open", 1);
            m_tours.fn_8003C8D8(s_sceneNames[3], true);
            m_step = 3;
            fn_801D560C(Singleton<UnkSoundManager_80053164,
                                  CreateStatic<UnkSoundManager_80053164> >::Instance(),
                        0xE004, 0, NULL);
        }
        break;
    case 3:
        if (!m_busy) {
            m_tours.fn_8003C8D8(s_sceneNames[5], false);
            m_tours.fn_8003C8D8(s_sceneNames[4], false);
            m_tours.fn_8003C8D8(s_sceneNames[1], false);
            m_tours.fn_8003C8D8(s_sceneNames[2], false);
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("StoryOpen", 1);
            m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003DA58("StoryOpen", 1);
            m_tours.fn_8003CEAC(s_sceneNames[3])->fn_8003DA58("Select", 2);
            m_state = 1;
            m_step = 2;
        }
        break;
    }
    fn_802BA1CC();
    fn_802BA838();
}

/* Fades out, then stops the music and goes to phase 0 (state 3). */
void Phase::phaseImpl::fn_802BBCB8() {
    switch (m_step) {
    case 0:
        fn_80173878(1.0f, 1, 1);
        m_step = 2;
        break;
    case 2:
        if (fn_80044E10() == 1) {
            Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
                ->fn_802C839C(0);
            Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()
                ->fn_802B7528(0);
        }
        break;
    }
}

/* Closes the window and the story route, then goes to phase 1 (state 4). */
void Phase::phaseImpl::fn_802BBBB8() {
    switch (m_step) {
    case 0:
        m_tours.fn_8003CEAC(s_sceneNames[3])->fn_8003DA58("Close", 1);
        m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("StoryClose", 1);
        m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("StoryClose", 1);
        m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003DA58("StoryClose", 1);
        m_step = 2;
        break;
    case 2:
        if (!m_busy) {
            Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()
                ->fn_802B7528(1);
        }
        break;
    }
}

/* Fades out, then releases the cached projects and goes to phase 5 (state 5). */
void Phase::phaseImpl::fn_802BBB2C() {
    switch (m_step) {
    case 0:
        fn_80173878(1.0f, 1, 1);
        m_step = 2;
        break;
    case 2:
        if (fn_80044E10() == 1) {
            Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()
                ->fn_802B57FC();
            Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()
                ->fn_802B7528(5);
        }
        break;
    }
}

/* Draws the effect and the scenes once the project is loaded and has a texture list, and the
 * entry list in state 2 at step 2; returns false until then. Requires the first UnkSlot1 step to
 * have written m_project, which is passed to fn_802B5434 before anything checks it. */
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
    case 2:
        switch (m_step) {
        case 2:
            fn_802BA0B0();
            break;
        }
        break;
    }
    return true;
}

/* Loads the project, registers its seven scenes and creates the effect; false when the project is
 * not loaded. */
bool Phase::phaseImpl::fn_802BB7F8() {
    m_project =
        Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5504(
            s_projectName);
    if (m_project != NULL) {
        RCPtr<CSceneList> scenes = m_project->fn_8036D598(0);
        m_tours.fn_8003CEF8(scenes, s_sceneNames, 7);
        m_effect = boost::shared_ptr<AdvCsdEffect>(new AdvCsdEffect(scenes));
        return true;
    }
    return false;
}

/* Caches the 55 route line nodes of the story route and greys out the select and exit buttons when
 * fn_802B7CC0 says so. */
void Phase::phaseImpl::fn_802BB5EC() {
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
        m_nodes[i] = m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003CBEC()->fn_803666B4(lines[i]);
    }
    if (fn_802B7CC0()) {
        RCPtr<CNode> node;
        node = m_tours.fn_8003CEAC(s_sceneNames[6])->fn_8003CBEC()->fn_803666B4("select_btn");
        node->SetPattern(3);
        node = m_tours.fn_8003CEAC(s_sceneNames[6])->fn_8003CBEC()->fn_803666B4("exit_btn");
        node->SetPattern(3);
    }
}

/* Starts the story stage sequence with "continue" (field_0x04 of lbl_80584720 = 0) and resets the
 * stage records. */
void Phase::phaseImpl::fn_802BB584() {
    Singleton<UnkObject_801E59B8, CreateStatic<UnkObject_801E59B8> >::Instance()->fn_801E5858(5);
    StageSequence::Manager::SetNextMode(1);
    lbl_80584720.field_0x04 = 0;
    fn_802062FC(&lbl_8057D6A0.field_0xCC);
    fn_800CBBFC(&lbl_8057D6A0.field_0x148.field_0x0, 1, 3);
}

/* Starts the library stage sequence (mode 7) for the selected entry: field_0x228 of lbl_80584720
 * gets the index of entry m_entry of page m_page (0x146 when it is not found). */
void Phase::phaseImpl::fn_802BB4C4() {
    Singleton<UnkObject_801E59B8, CreateStatic<UnkObject_801E59B8> >::Instance()->fn_801E5858(5);
    StageSequence::Manager::SetNextMode(7);
    int count = 0;
    int page = 1;
    int row = 0;
    UnkObject_800BB74C *save = fn_800BB74C();
    int i;
    for (i = 0; i < 0x146; i++) {
        if (save->field_0x0.field_0x30.field_0x16A0.fn_801E5774(i)) {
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
    lbl_80584720.field_0x228 = i;
    fn_802062FC(&lbl_8057D6A0.field_0xCC);
}

/* Starts the story stage sequence with "new" (field_0x04 of lbl_80584720 = 2) and resets the
 * stage records. */
void Phase::phaseImpl::fn_802BB45C() {
    Singleton<UnkObject_801E59B8, CreateStatic<UnkObject_801E59B8> >::Instance()->fn_801E5858(5);
    StageSequence::Manager::SetNextMode(1);
    lbl_80584720.field_0x04 = 2;
    fn_802062FC(&lbl_8057D6A0.field_0xCC);
    fn_800CBBFC(&lbl_8057D6A0.field_0x148.field_0x0, 1, 3);
}

/* Returns whether the save data has a story in progress (its first word is non-zero). */
bool Phase::phaseImpl::fn_802BB430() {
    return fn_800BB74C()->field_0x0.field_0x30.field_0x0 != 0;
}

/* Returns whether any library entry is unlocked. */
bool Phase::phaseImpl::fn_802BB408() {
    return fn_802BCABC(&fn_800BB74C()->field_0x0.field_0x30.field_0x16A0);
}

/* Returns the save data's field_0x1698; the title menu shows "laststory" only when it is
 * non-zero (meaning otherwise unknown). */
u8 Phase::phaseImpl::fn_802BB3E4() {
    return fn_800BB74C()->field_0x0.field_0x30.field_0x1698;
}

/* The items of the title menu, in the scene "Window". */
static const char *s_menuItems[4] = {"new", "continue", "library", "laststory"};

static u32 s_disabled = 0x555555FF;
static u32 s_unselected = 0x990000FF;
static u32 s_tint = 0xFFFFFFFF;

/* Colours the four title menu items: unavailable ones grey (no story in progress for
 * "continue", nothing unlocked for "library"), the others red except the selected one; shows
 * "laststory" only when fn_802BB3E4 is set, and tints the items other than the selected one in
 * state 2. */
void Phase::phaseImpl::fn_802BB190() {
    for (int item = 0; item < 4; item++) {
        RCPtr<CNode> node =
            m_tours.fn_8003CEAC(s_sceneNames[3])->fn_8003CBEC()->fn_803666B4(s_menuItems[item]);
        bool unavailable = false;
        switch (item) {
        case 1:
            if (!fn_802BB430()) {
                unavailable = true;
            }
            break;
        case 2:
            if (!fn_802BB408()) {
                unavailable = true;
            }
            break;
        case 3:
            if (fn_802BB3E4()) {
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
        if (item != m_item && m_step == 2) {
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
void Phase::phaseImpl::fn_802BABD4() {
    for (int line = 0; line < 55; line++) {
        for (int corner = 0; corner < 4; corner++) {
            if (m_nodes[line].Get() != NULL) {
                m_nodes[line]->SetColor(corner, s_lineColor);
            }
        }
    }

    RCPtr<CNode> node;
    char name[16];
    int record;
    for (record = 5; record < 0x1B; record++) {
        /* Matching workaround: as in fn_802BAA2C. */
        fn_800B74B4();
        sprintf(name, "%04d", lbl_804C4A18[record].field_0x0);
        node = m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003CBEC()->fn_803666B4(name);
        for (int corner = 0; corner < 4; corner++) {
            node->SetColor(corner, s_stageColor);
        }
        node->SetPattern(0);
    }
    for (int ending = 0; ending < 10; ending++) {
        sprintf(name, "%d", ending + 1);
        node = m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003CBEC()->fn_803666B4(name);
        for (int corner = 0; corner < 4; corner++) {
            node->SetColor(corner, s_endingColor);
        }
        node->SetPattern(0);
    }

    UnkObject_800BB74C *save = fn_800BB74C();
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
        if (save->field_0x0.field_0x30.field_0x16A0.fn_801E5774(i)) {
            s8 route[7];
            fn_801E515C(fn_800BB74C(), route, i);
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

    for (record = 5; record < 0x1B; record++) {
        if (save->field_0x0.field_0x30.field_0x78[record].field_0x4[0].field_0x0 ||
            save->field_0x0.field_0x30.field_0x78[record].field_0x4[1].field_0x0 ||
            save->field_0x0.field_0x30.field_0x78[record].field_0x4[2].field_0x0) {
            /* Matching workaround: as in fn_802BAA2C. */
            fn_800B74B4();
            sprintf(name, "%04d", lbl_804C4A18[record].field_0x0);
            node = m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003CBEC()->fn_803666B4(name);
            for (int corner = 0; corner < 4; corner++) {
                node->SetColor(corner, s_clearedStageColor);
            }
            node->SetPattern(0);
        }
    }
    for (int ending = 0; ending < 10; ending++) {
        if (save->field_0x0.field_0x30.field_0x16E0.fn_800BBDD8(ending)) {
            sprintf(name, "%d", ending + 1);
            node = m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003CBEC()->fn_803666B4(name);
            for (int corner = 0; corner < 4; corner++) {
                node->SetColor(corner, s_reachedEndingColor);
            }
            node->SetPattern(1);
        }
    }
}

/* Shows the story route scenes when the library item is selected and marks the stages of the story
 * in progress on them (pattern 1); hides them otherwise. */
void Phase::phaseImpl::fn_802BAA2C() {
    if (m_item == 1) {
        m_tours.fn_8003C8D8(s_sceneNames[1], true);
        m_tours.fn_8003C8D8(s_sceneNames[2], true);
    } else {
        m_tours.fn_8003C8D8(s_sceneNames[1], false);
        m_tours.fn_8003C8D8(s_sceneNames[2], false);
        return;
    }
    fn_802BABD4();
    int number;
    int index = 0;
    UnkObject_800BB74C *save = fn_800BB74C();
    RCPtr<CNode> node;
    while (index <= save->field_0x0.field_0x30.field_0x0) {
        number = save->field_0x0.field_0x30.field_0x4[index];
        /* Matching workaround: as in folderStoryRoute.cpp, the original calls fn_800B74B4,
         * discards the result and indexes the table (a lookup through the object, inferred).
         * Revisit when UnkObject_800B74B4 is defined. */
        fn_800B74B4();
        char name[8];
        sprintf(name, "%04d", lbl_804C4A18[number].field_0x0);
        node = m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003CBEC()->fn_803666B4(name);
        if (node.Get() != NULL) {
            node->SetPattern(1);
        }
        index++;
    }
}

/* Shows the route of the selected entry on the route icons: the six stages (pattern 1) and the
 * ending (pattern 2). */
void Phase::phaseImpl::fn_802BA838() {
    fn_802BABD4();
    int count = 0;
    UnkObject_800BB74C *save = fn_800BB74C();
    for (int i = 0; i < 0x146; i++) {
        if (save->field_0x0.field_0x30.field_0x16A0.fn_801E5774(i)) {
            count++;
            if (count == m_entry) {
                s8 route[7];
                char name[12];
                fn_801E515C(fn_800BB74C(), route, i);
                RCPtr<CNode> node;
                for (int stage = 0; stage < 6; stage++) {
                    sprintf(name, "%04d", (stage + 1) * 100 + route[stage]);
                    node = m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003CBEC()->fn_803666B4(name);
                    node->SetPattern(1);
                }
                sprintf(name, "%d", route[6] + 1);
                node = m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003CBEC()->fn_803666B4(name);
                node->SetPattern(2);
                break;
            }
        }
    }
}

/* Counts the unlocked entries and pages and clamps the selection to them. */
void Phase::phaseImpl::fn_802BA738() {
    UnkObject_800BB74C *save = fn_800BB74C();
    m_entryCount = 0;
    for (int i = 0; i < 0x146; i++) {
        if (save->field_0x0.field_0x30.field_0x16A0.fn_801E5774(i)) {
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
void Phase::phaseImpl::fn_802BA1CC() {
    RCPtr<CNode> digit;
    digit = m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003CBEC()->fn_803666B4("number_ll");
    digit->SetPattern(m_page / 10);
    digit = m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003CBEC()->fn_803666B4("number_lr");
    digit->SetPattern(m_page % 10);
    digit = m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003CBEC()->fn_803666B4("number_rl");
    digit->SetPattern(m_pageCount / 10);
    digit = m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003CBEC()->fn_803666B4("number_rr");
    digit->SetPattern(m_pageCount % 10);

    RCPtr<CNode> right;
    RCPtr<CNode> left;
    left = m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003CBEC()->fn_803666B4("arrow_left");
    right = m_tours.fn_8003CEAC(s_sceneNames[4])->fn_8003CBEC()->fn_803666B4("arrow_right");
    if (left.Get() != NULL && right.Get() != NULL) {
        /* Matching workaround: the page count read once into a local gives the original's
         * register use in the last comparison (USA 0x802BA624); reading m_pageCount twice
         * swaps its operands. Revisit if another form gives the same code. */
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
void Phase::phaseImpl::fn_802BA0B0() {
    Position positions[8] = {{100.0f, 110.0f}, {100.0f, 145.0f}, {100.0f, 180.0f},
                             {100.0f, 215.0f}, {100.0f, 250.0f}, {100.0f, 285.0f},
                             {100.0f, 320.0f}, {100.0f, 355.0f}};
    /* Matching workaround: the original multiplies each y position by 1.0 at run time (USA
     * 0x802BA184), which a named factor gives; a literal 1.0f is folded away. Name inferred.
     * Revisit if the factor turns out to be a setting or member that happens to hold 1.0. */
    float scale = 1.0f;
    UnkObject_800BB74C *save = fn_800BB74C();
    int count = 0;
    int page = 1;
    int row = 0;
    for (int i = 0; i < 0x146; i++) {
        if (save->field_0x0.field_0x30.field_0x16A0.fn_801E5774(i)) {
            row++;
            count++;
            if (row > 8) {
                row -= 8;
                page++;
            }
            if (page == m_page) {
                if (count == m_entry) {
                    Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                        ->fn_802BEC5C(1.0f, 0);
                } else {
                    Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                        ->fn_802BEC5C(0.6f, 3);
                }
                Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                    ->fn_802BEEC8(i + 0x138F, 1, positions[row - 1].x, positions[row - 1].y * scale,
                                  false);
            }
            if (page > m_page) {
                break;
            }
        }
    }
}

Phase::Phase(int arg) : m_impl(new phaseImpl(arg)) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

bool Phase::UnkSlot2() {
    return m_impl->UnkSlot2();
}

} // namespace StoryLibrary
} // namespace AdvReal
