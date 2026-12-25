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
    phaseImpl();
    ~phaseImpl();
    bool Update();
    bool Draw();

    /* 0x00 */ s32 m_state; /* name inferred; 0 = start, 1 = playing, 2 = finished */
};
CHECK_SIZEOF(Phase::phaseImpl, 0x4);

Phase::phaseImpl::~phaseImpl() {}

Phase::phaseImpl::phaseImpl() : m_state(0) {
    Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->ReleaseAll();
    fn_80173834(0.0f, 0);
    Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
        AdvBgmSelector::BGM_NONE);
}

bool Phase::phaseImpl::Update() {
    if (m_state == 2) {
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_TITLE);
    }
    return true;
}

bool Phase::phaseImpl::Draw() {
    switch (m_state) {
    case 0:
        if (lbl_805EE0B0 != 0) {
            m_state = 1;
            fn_801E4F70(UnkObject_800BB74C::Instance(), "Op.sfd");
            fn_80036244();
        } else if (fn_80036E78("Op.sfd", 0, 0, 0)) {
            m_state = 1;
            fn_801E4F70(UnkObject_800BB74C::Instance(), "Op.sfd");
        } else {
            m_state = 2;
        }
        break;

    case 1: {
        TMovieManager *mgr = lbl_805EE0B0;
        if (mgr != 0) {
            if (IsMenuButtonPressed(MENU_BUTTON_START, 4)) {
                mgr->Finish();
                m_state = 2;
            } else {
                fn_80036570(0, 0, 1.0f, 1.0f);
            }
        } else {
            m_state = 2;
        }
        break;
    }
    case 2:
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
