/* AdvReal::MemoryCheck::Phase (file name inferred from the namespace/class name, as for
 * AdvRealMovie.cpp). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The regions differ in phaseImpl's destructor only. Outside the USA it also calls Unload and Load
 * on LoadingCsdProject's instance, and checked_delete<phaseImpl> calls an out-of-line copy of it
 * (0x68 bytes on the GameCube, after phaseImpl::Update). In the USA versions checked_delete
 * contains the destructor's body. */
#include "Game/Advertise/AdvRealMemoryCheck.h"
#include "Game/System/Singleton.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Advertise/AdvModeManager.h"
#include "Game/Advertise/LoadingCsdProject.h"
#include "Game/Advertise/AdvMessageManager.h"
#include "Game/SaveCycle/SaveCycleController.h"
#include <dolphin/types.h>
#include "layout_check.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;
using SonicteamUSA::System::Fade::FadeManager;

namespace AdvReal {
namespace MemoryCheck {

/* The Pimpl (name inferred, as in AdvRealMovie.cpp). */
class Phase::phaseImpl {
  public:
    /* Inferred from Update (stored as a single byte in the PS2 release SLUS-21261 at 0x6125AC,
     * 0x6123AC and 0x6124E4). */
    enum State { STATE_CHECKING = 0, STATE_FADING_OUT = 1 };

    phaseImpl();
    ~phaseImpl();
    bool Update();
    /* Defined in the class: Phase::Draw contains this body, and the scoped_ptr operator->
     * that it reaches the Pimpl through stays out of line (USA 0x80305DB8). */
    bool Draw() {
        if (m_check) {
            m_check->Draw();
        }
        return true;
    }

    /* Name inferred; STATE_CHECKING while the check runs, STATE_FADING_OUT after it. */
    /* 0x00 */ State m_state;
    /* 0x04 */ SaveCycle::CycleController *m_check; /* name inferred */
    /* 0x08 */ Language m_language;                 /* name inferred; the last language seen */
};
CHECK_SIZEOF(Phase::phaseImpl, 0xC);

Phase::phaseImpl::phaseImpl() : m_state(STATE_CHECKING) {
    FadeIn(FALSE, 0.0f);
    m_check = new SaveCycle::CycleController(SaveCycle::MODE_CHECK);
    m_language = g_gameState.languageSettings.language;
}

Phase::phaseImpl::~phaseImpl() {
    if (m_check) {
        delete m_check;
    }
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    Singleton<LoadingCsdProject, CreateStatic<LoadingCsdProject> >::Instance()->Unload();
    Singleton<LoadingCsdProject, CreateStatic<LoadingCsdProject> >::Instance()->Load();
#endif
}

bool Phase::phaseImpl::Update() {
    if (m_check) {
        switch (m_state) {
        case STATE_CHECKING:
            m_check->Update();
            if (m_check->IsFinished()) {
                if (SaveCycle::IsCycleSucceeded()) {
                    g_gameState.optionFlags.canSave = true;
                } else {
                    g_gameState.optionFlags.canSave = false;
                }
                m_state = STATE_FADING_OUT;
                FadeOut(TRUE, TRUE, 1.0f);
            } else {
                if (m_language != g_gameState.languageSettings.language) {
                    m_language = g_gameState.languageSettings.language;
                    Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()
                        ->Unload();
                    Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()
                        ->Load();
                }
            }
            break;

        case STATE_FADING_OUT:
            if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                    ->IsHidden() &&
                GetFadeState() == FadeManager::STATE_COVERED) {
                Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
                    AdvModeManager::MODE_LOGO);
            }
            break;
        }
    } else {
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_LOGO);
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

} // namespace MemoryCheck
} // namespace AdvReal
