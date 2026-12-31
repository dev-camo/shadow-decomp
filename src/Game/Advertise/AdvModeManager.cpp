/* AdvModeManager, the singleton that creates and updates the current advertise-mode phase (class,
 * method, member and file names inferred from use; the unit's sections start after AdvFolder's at
 * 8-byte boundaries in all three regions). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Advertise/AdvModeManager.h"
#include "Game/Advertise/AdvRealBattleMode.h"
#include "Game/Advertise/AdvRealLogo.h"
#include "Game/Advertise/AdvRealMemoryCheck.h"
#include "Game/Advertise/AdvRealMovie.h"
#include "Game/Advertise/AdvRealOption.h"
#include "Game/Advertise/AdvRealSelectMode.h"
#include "Game/Advertise/AdvRealStoryLibrary.h"
#include "Game/Advertise/AdvRealSynopsis.h"
#include "Game/Advertise/AdvRealTitle.h"

AdvModeManager::AdvModeManager() {
    m_requestedMode = MODE_TITLE;
}

bool AdvModeManager::RequestMode(int mode) {
    m_requestedMode = mode;
    return true;
}

bool AdvModeManager::Update() {
    ApplyModeChange();
    if (m_phase) {
        return m_phase->Update();
    }
    return false;
}

bool AdvModeManager::Draw() {
    if (m_phase) {
        return m_phase->Draw();
    }
    return false;
}

void AdvModeManager::ApplyModeChange() {
    if (m_requestedMode != m_currentMode) {
        m_currentMode = m_requestedMode;
        m_phase.reset();

        switch (m_currentMode) {
        case MODE_TITLE:
            m_phase = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Title::Phase());
            break;
        case MODE_OPTION:
            m_phase = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Option::Phase());
            break;
        case MODE_STORY_MODE:
            m_phase = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::StoryLibrary::Phase(0));
            break;
        case MODE_LIBRARY:
            m_phase = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::StoryLibrary::Phase(1));
            break;
        case MODE_SYNOPSIS:
            m_phase = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Synopsis::Phase());
            break;
        case MODE_SELECT_MODE:
            m_phase = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::SelectMode::Phase());
            break;
        case MODE_BATTLE_MODE:
            m_phase = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::BattleMode::Phase());
            break;
        case MODE_MOVIE:
            m_phase = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Movie::Phase());
            break;
        case MODE_MEMORY_CHECK:
            m_phase = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::MemoryCheck::Phase());
            break;
        case MODE_LOGO:
            m_phase = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Logo::Phase());
            break;
        }
    }
}
