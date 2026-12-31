/* AdvReal::Logo::Phase (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Advertise/AdvRealLogo.h"
#include "Game/CSD/csdmProject.h"
#include "Game/System/Singleton.h"
#include "Game/System/TCsdSystem.h"
#include "Game/System/TMovieManager.h"
#include "Game/Event/TPjsSceneTour.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Advertise/AdvModeManager.h"
#include "Game/Advertise/MenuInput.h"
#include "Game/Advertise/fn_802C8308.h"
#include <dolphin/types.h>
#include "layout_check.h"

using Chao::CSD::CProject;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace AdvReal {
namespace Logo {

/* The opening movie, which Update starts and pauses (PauseMovie) during the logo. */
static const char s_movieName[] = "Op.sfd";
/* The logo project, and its version for the JP area. */
static const char s_projectName[] = "csdFiles/Logo";
static const char s_projectNameJP[] = "csdFiles/Logo_JP";
/* The scene of the logo project. */
static const char *const s_sceneNames[1] = {"GC"};

class Phase::phaseImpl {
  public:
    /* Logo state (names inferred from the update flow; one byte in the PS2 release (SLUS-21261) at
     * 0x64FD50, 0x64FC44 and 0x64FC90). */
    enum State { STATE_WAIT = 0, STATE_LOAD = 1, STATE_SHOW = 2, STATE_END = 3, STATE_FAILED = 4 };

    phaseImpl();
    /* Clears g_gameState.isFirstLogo (which Update tests before it lets a button skip the
     * logo). */
    ~phaseImpl() {
        g_gameState.isFirstLogo = false;
    }
    bool Update();
    bool Draw();
    void UpdateWait();
    void UpdateLoad();
    bool LoadProject();

    /* 0x00 */ bool m_busy; /* the last result of m_tours.Update */
    /* 0x04 */ TPjsSceneTourList m_tours;
    /* 0x10 */ CProject m_project;
    /* 0x5C */ bool m_loaded;
    /* 0x60 */ int m_frame; /* steps spent in STATE_SHOW */
    /* 0x64 */ State m_state;
};
CHECK_SIZEOF(Phase::phaseImpl, 0x68);

Phase::phaseImpl::phaseImpl() : m_loaded(false), m_frame(0), m_state(STATE_LOAD) {
    FadeIn(FALSE, 0.0f);
}

/* STATE_SHOW shows the logo until its motion has stopped (then STATE_END requests MODE_MOVIE
 * through AdvModeManager::RequestMode on every later step). After 60 steps it starts "Op.sfd"
 * paused when no movie plays. Unless g_gameState.isFirstLogo is set, start on pad 4 requests
 * MODE_TITLE and stops the movie. */
bool Phase::phaseImpl::Update() {
    switch (m_state) {
    case STATE_WAIT:
        UpdateWait();
        return true;
    case STATE_LOAD:
        UpdateLoad();
        break;
    case STATE_SHOW:
        if (!m_busy) {
            m_state = STATE_END;
        }
        if (++m_frame > 60 && !g_movieManager && PlayMovie(s_movieName, MOVIE_SIZE_640X480, 0, 0)) {
            PauseMovie();
        }
        if (!g_gameState.isFirstLogo && IsMenuButtonPressed(MENU_BUTTON_START, 4)) {
            Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
                AdvModeManager::MODE_TITLE);
            if (g_movieManager) {
                g_movieManager->Finish();
            }
        }
        break;
    case STATE_END:
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_MOVIE);
        break;
    case STATE_FAILED:
        break;
    }

    m_busy = m_tours.Update();
    return true;
}

bool Phase::phaseImpl::Draw() {
    if (m_loaded) {
        if (m_project.GetTexList() == g_nullTexList) {
            return false;
        }
        m_tours.Draw(m_project.GetTexList());
    }
    return true;
}

/* Waits for SaveMessageManager::IsHidden before loading (name inferred). */
void Phase::phaseImpl::UpdateWait() {
    if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->IsHidden()) {
        m_state = STATE_LOAD;
    }
}

/* Loads the project, then starts the "Open" motion of its scene, enables the scene, selects
 * AdvBgmSelector::BGM_NONE and starts a fade (STATE_SHOW); STATE_FAILED when the file load fails
 * (name inferred). Requires the "GC" scene: the tour lookup returns null when the scene is
 * missing, and its result is used without a check. */
void Phase::phaseImpl::UpdateLoad() {
    if (LoadProject()) {
        m_tours.GetTour(s_sceneNames[0])->AddMotion("Open", TPjsSceneTour::REPEAT_ONCE);
        m_tours.SetVisible(s_sceneNames[0], true);
        m_state = STATE_SHOW;
        Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance()->SelectBgm(
            AdvBgmSelector::BGM_NONE);
        FadeIn(TRUE, 0.0f);
        m_loaded = true;
    } else {
        m_state = STATE_FAILED;
    }
}

/* Loads the logo project ("csdFiles/Logo", or "csdFiles/Logo_JP" in the JP area) and creates the
 * tour of its scene (name inferred). Returns whether LoadFile succeeded; the result of the tour
 * creation (TPjsSceneTourList::AddScenes) is ignored. */
bool Phase::phaseImpl::LoadProject() {
    const char *name;
    switch (g_gameState.buildSettings.area) {
    case AREA_JP:
        name = s_projectNameJP;
        break;
    default:
        name = s_projectName;
        break;
    }
    if (m_project.LoadFile(
            Singleton<TCsdSystem, CreateStatic<TCsdSystem> >::Instance()->GetProjectFileName(
                name, false))) {
        RCPtr<CSceneList> scenes = m_project.CreateScenes(0);
        m_tours.AddScenes(scenes, s_sceneNames, 1);
        return true;
    }
    return false;
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

bool Phase::Draw() {
    return m_impl->Draw();
}

} // namespace Logo
} // namespace AdvReal
