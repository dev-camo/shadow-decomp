/* AdvReal::Logo::Phase (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/AdvRealLogo.h"
#include "Game/CSD/csdmProject.h"
#include "Game/Singleton.h"
#include "Game/TCsdSystem.h"
#include "Game/TMovieManager.h"
#include "Game/TPjsSceneTour.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkObject_802B7534.h"
#include "Game/MenuInput.h"
#include "Game/fn_802C8308.h"
#include <dolphin/types.h>
#include "layout_check.h"

using Chao::CSD::CProject;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace AdvReal {
namespace Logo {

/* The opening movie, which UnkSlot1 starts and pauses (fn_8003636C) during the logo. */
static const char s_movieName[] = "Op.sfd";
/* The logo project, and its version for the JP area. */
static const char s_projectName[] = "csdFiles/Logo";
static const char s_projectNameJP[] = "csdFiles/Logo_JP";
/* The scene of the logo project. */
static const char *const s_sceneNames[1] = {"GC"};

class Phase::phaseImpl {
  public:
    phaseImpl();
    /* Clears field_0x7F of lbl_8057D6A0 (which UnkSlot1 tests before it lets a button skip the
     * logo). */
    ~phaseImpl() {
        lbl_8057D6A0.field_0x7F = 0;
    }
    bool UnkSlot1();
    bool UnkSlot2();
    void fn_80344140();
    void fn_803440B0();
    bool fn_80343FC4();

    /* 0x00 */ bool m_busy; /* the last result of m_tours.fn_8003CDF4 */
    /* 0x04 */ TPjsSceneTourList m_tours;
    /* 0x10 */ CProject m_project;
    /* 0x5C */ bool m_loaded;
    /* 0x60 */ int m_frame; /* steps spent in state 2 */
    /* 0 waits for fn_802E5810, 1 loads, 2 shows the logo, 3 has ended, 4 failed. */
    /* 0x64 */ int m_state;
};
CHECK_SIZEOF(Phase::phaseImpl, 0x68);

Phase::phaseImpl::phaseImpl() : m_loaded(false), m_frame(0), m_state(1) {
    fn_80173834(0.0f, 0);
}

/* State 2 shows the logo until its motion has stopped (then state 3 requests MODE_MOVIE through
 * UnkObject_802B7534::fn_802B7528 on every later step). After 60 steps it starts "Op.sfd" paused
 * when no movie plays. Unless field_0x7F of lbl_8057D6A0 is set, start on pad 4 requests
 * MODE_TITLE and stops the movie. */
bool Phase::phaseImpl::UnkSlot1() {
    switch (m_state) {
    case 0:
        fn_80344140();
        return true;
    case 1:
        fn_803440B0();
        break;
    case 2:
        if (!m_busy) {
            m_state = 3;
        }
        if (++m_frame > 60 && lbl_805EE0B0 == NULL && fn_80036E78(s_movieName, 0, 0, 0)) {
            fn_8003636C();
        }
        if (lbl_8057D6A0.field_0x7F == 0 && IsMenuButtonPressed(MENU_BUTTON_START, 4)) {
            Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()
                ->fn_802B7528(UnkObject_802B7534::MODE_TITLE);
            if (lbl_805EE0B0 != NULL) {
                lbl_805EE0B0->Finish();
            }
        }
        break;
    case 3:
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            UnkObject_802B7534::MODE_MOVIE);
        break;
    case 4:
        break;
    }

    m_busy = m_tours.fn_8003CDF4();
    return true;
}

bool Phase::phaseImpl::UnkSlot2() {
    if (m_loaded) {
        if (m_project.GetTexList() == lbl_805EE110) {
            return false;
        }
        m_tours.fn_8003C92C(m_project.GetTexList());
    }
    return true;
}

/* Waits for fn_802E5810 before loading. */
void Phase::phaseImpl::fn_80344140() {
    if (fn_802E5810(
            Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance())) {
        m_state = 1;
    }
}

/* Loads the project, then starts the "Open" motion of its scene, enables the scene, selects BGM 0
 * and starts a fade (state 2); state 4 when the file load fails. Requires the "GC" scene: the
 * tour lookup returns null when the scene is missing, and its result is used without a check. */
void Phase::phaseImpl::fn_803440B0() {
    if (fn_80343FC4()) {
        m_tours.GetTour(s_sceneNames[0])->fn_8003DA58("Open", 1);
        m_tours.fn_8003C8D8(s_sceneNames[0], true);
        m_state = 2;
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(0);
        fn_80173834(0.0f, 1);
        m_loaded = true;
    } else {
        m_state = 4;
    }
}

/* Loads the logo project ("csdFiles/Logo", or "csdFiles/Logo_JP" in the JP area) and creates the
 * tour of its scene. Returns whether LoadFile succeeded; the result of the tour creation
 * (fn_8003CEF8) is ignored. */
bool Phase::phaseImpl::fn_80343FC4() {
    const char *name;
    switch (lbl_8057D6A0.field_0x38.area) {
    case AREA_JP:
        name = s_projectNameJP;
        break;
    default:
        name = s_projectName;
        break;
    }
    if (m_project.LoadFile(
            Singleton<TCsdSystem, CreateStatic<TCsdSystem> >::Instance()->fn_800423B8(name, 0))) {
        RCPtr<CSceneList> scenes = m_project.CreateScenes(0);
        m_tours.fn_8003CEF8(scenes, s_sceneNames, 1);
        return true;
    }
    return false;
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

bool Phase::UnkSlot2() {
    return m_impl->UnkSlot2();
}

} // namespace Logo
} // namespace AdvReal
