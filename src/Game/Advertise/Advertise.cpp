/* Advertise (base GameSystem; class and base names from RTTI; file name inferred from Advertise). */
#include "Game/Advertise/Advertise.h"
#include "Game/Advertise/AdvFolder.h"
#include "Game/Common/NowLoading.h"
#include "Game/System/Singleton.h"
#include "Game/System/Task.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/Event/EventMovieManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Common/TaskManager.h"
#include "layout_check.h"

Advertise::Advertise() {
    NowLoading::Hide();
}

Advertise::~Advertise() {}

bool Advertise::Initialize() {
    m_finished = 0;
    AudioManager::Instance()->SetStageSE(Stage::None, 0, 0);
    switch (g_gameState.buildSettings.rom) {
    case ROM_ALPHA:
    case ROM_BETA:
    case ROM_FINAL:
        m_task =
            new AdvReal::AdvFolder(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite));
        g_gameState.sequence.Reset();
        break;
    }
    EventMovieManager::Instance()->Clear();
    return true;
}

int Advertise::Update() {
    return m_finished ? 1 : 0;
}

/* Lifecycle prerequisite (unresolved): the original loads m_task unconditionally at USA 0x801D3044
 * even though the constructor leaves m_task uninitialized and Initialize writes it only when the
 * ROM kind is ALPHA, BETA or FINAL. What guarantees a valid pointer or null before Finalize runs
 * (e.g. caller zero-initialization or restricting entry to those kinds) is unresolved; native
 * behavior is preserved. */
bool Advertise::Finalize() {
    if (m_task) {
        m_task->Finish();
    }
    AudioManager::Instance()->EndStageSE(0);
    TaskManager::Instance()->ResetScene();
    return true;
}

void Advertise::RequestExit() {
    m_finished = 1;
}

bool FinishAdvertise() {
    Advertise *adv = dynamic_cast<Advertise *>(g_gameSystem);
    if (adv) {
        adv->RequestExit();
        return true;
    }
    return false;
}
