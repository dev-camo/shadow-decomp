/* AdvReal::Movie::Phase (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/AdvRealMovie.h"
#include "Game/Singleton.h"
#include "Game/TMovieManager.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/CsdProjectCache.h"
#include "Game/AdvModeManager.h"
#include "Game/MenuInput.h"
#include "Game/fn_802C8308.h"
#include <dolphin/types.h>
#include "layout_check.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace AdvReal {
namespace Movie {

class Phase::phaseImpl {
  public:
    /* Movie playback state (names inferred; one byte in the PS2 release (SLUS-21261) at 0x5C247C,
     * 0x5C2300, 0x5C2340 and 0x5C23AC). */
    enum State { STATE_START = 0, STATE_PLAYING = 1, STATE_FINISHED = 2 };

    phaseImpl();
    ~phaseImpl();
    bool Update();
    bool Draw();

    /* 0x00 */ State m_state; /* name inferred */
};
CHECK_SIZEOF(Phase::phaseImpl, 0x4);

Phase::phaseImpl::~phaseImpl() {}

Phase::phaseImpl::phaseImpl() : m_state(STATE_START) {
    Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->ReleaseAll();
    fn_80173834(0.0f, 0);
    Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
        AdvBgmSelector::BGM_NONE);
}

bool Phase::phaseImpl::Update() {
    if (m_state == STATE_FINISHED) {
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_TITLE);
    }
    return true;
}

bool Phase::phaseImpl::Draw() {
    switch (m_state) {
    case STATE_START:
        if (lbl_805EE0B0 != 0) {
            m_state = STATE_PLAYING;
            fn_801E4F70(UnkObject_800BB74C::Instance(), "Op.sfd");
            fn_80036244();
        } else if (fn_80036E78("Op.sfd", 0, 0, 0)) {
            m_state = STATE_PLAYING;
            fn_801E4F70(UnkObject_800BB74C::Instance(), "Op.sfd");
        } else {
            m_state = STATE_FINISHED;
        }
        break;

    case STATE_PLAYING: {
        TMovieManager *mgr = lbl_805EE0B0;
        if (mgr != 0) {
            if (IsMenuButtonPressed(MENU_BUTTON_START, 4)) {
                mgr->Finish();
                m_state = STATE_FINISHED;
            } else {
                fn_80036570(0, 0, 1.0f, 1.0f);
            }
        } else {
            m_state = STATE_FINISHED;
        }
        break;
    }
    case STATE_FINISHED:
        break;
    }
    return true;
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

bool Phase::Draw() {
    return m_impl->Draw();
}

} // namespace Movie
} // namespace AdvReal
