/* AdvReal::Movie::Phase (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Advertise/AdvRealMovie.h"
#include "Game/System/Singleton.h"
#include "Game/System/MovieManager.h"
#include "Game/System/Fade.h"
#include "Game/Common/SaveData.h"
#include "Game/Advertise/AdvCsdProjectCache.h"
#include "Game/Advertise/AdvModeManager.h"
#include "Game/Advertise/MenuInput.h"
#include "Game/Advertise/fn_802C8308.h"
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
CHECK_SIZEOF_GC(Phase::phaseImpl, 0x4);
CHECK_SIZEOF_PS2(Phase::phaseImpl, 0x1);

Phase::phaseImpl::~phaseImpl() {}

Phase::phaseImpl::phaseImpl() : m_state(STATE_START) {
    Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->ReleaseAll();
    FadeIn(FALSE, 0.0f);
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
        if (g_movieManager) {
            m_state = STATE_PLAYING;
            SaveData::Instance()->SetAudioFlag("Op.sfd");
            ResumeMovie();
        } else if (PlayMovie("Op.sfd", MOVIE_SIZE_640X480, 0, 0)) {
            m_state = STATE_PLAYING;
            SaveData::Instance()->SetAudioFlag("Op.sfd");
        } else {
            m_state = STATE_FINISHED;
        }
        break;

    case STATE_PLAYING: {
        TMovieManager *mgr = g_movieManager;
        if (mgr) {
            if (IsMenuButtonPressed(MENU_BUTTON_START, 4)) {
                mgr->Finish();
                m_state = STATE_FINISHED;
            } else {
                DrawMovie(0, 0, 1.0f, 1.0f);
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
