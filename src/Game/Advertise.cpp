/* Advertise (base GameSystem; class and base names from RTTI; file name inferred from Advertise). */
#include "Game/Advertise.h"
#include "Game/AdvFolder.h"
#include "Game/NowLoading.h"
#include "Game/Singleton.h"
#include "Game/Task.h"
#include "Game/GameState.h"
#include "Game/Render.h"
#include "Game/EventMovieManager.h"
#include "Game/AudioManager.h"
#include "Game/TaskManager.h"
#include "layout_check.h"

Advertise::Advertise() {
    NowLoading::Hide();
}

Advertise::~Advertise() {}

bool Advertise::UnkSlot1() {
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

int Advertise::UnkSlot2() {
    return m_finished ? 1 : 0;
}

/* Lifecycle prerequisite (unresolved): the original loads m_task unconditionally at USA 0x801D3044
 * even though the constructor leaves m_task uninitialized and UnkSlot1 writes it only when the ROM
 * kind is ALPHA, BETA or FINAL. What guarantees a valid pointer or null before UnkSlot3 runs (e.g.
 * caller zero-initialization or restricting entry to those kinds) is unresolved; native behavior
 * is preserved. */
bool Advertise::UnkSlot3() {
    if (m_task != 0) {
        m_task->Finish();
    }
    AudioManager::Instance()->EndStageSE(0);
    TaskManager::Instance()->ResetScene();
    return true;
}

void Advertise::UnkSlot4() {
    m_finished = 1;
}

/* If the active GameSystem is an Advertise instance, invokes its slot 4 and returns true
 * (behaviour from its body; name unknown). */
extern "C" bool fn_801D2FD4(void) {
    Advertise *adv = dynamic_cast<Advertise *>(g_unk805EF9A8);
    if (adv != 0) {
        adv->UnkSlot4();
        return true;
    }
    return false;
}
