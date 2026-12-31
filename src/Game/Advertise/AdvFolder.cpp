/* AdvReal::AdvFolder, the task that runs the advertise-mode phases. The file name is inferred
 * from the class name. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Advertise/AdvFolder.h"
#include "Game/Advertise/Advertise.h"
#include "Game/System/Singleton.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/System/Fade.h"
#include "Game/Advertise/CsdProjectCache.h"
#include "Game/Advertise/AdvModeManager.h"
#include "Game/Advertise/AdvMessageManager.h"
#include "Game/Advertise/fn_802C8308.h"
#include "Game/Advertise/AdvDigitFontLoader.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace AdvReal {

AdvFolder::AdvFolder(Task *parent) : Task(parent) {
    m_name = "AdvReal::AdvFolder";
    SetUpdateWhilePaused();
    Initialize();
    FadeIn(TRUE, 0.0f);
}

AdvFolder::~AdvFolder() {
    Finalize();
}

void AdvFolder::Update(float dt) {
    if (Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->Update()) {
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->Draw();
    } else {
        FinishAdvertise();
    }
}

void AdvFolder::Initialize() {
    Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Initialize();
    Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Initialize();
    Singleton<AdvStoryCheckHolder, CreateStatic<AdvStoryCheckHolder> >::Instance()->Initialize();
    Singleton<AdvDigitFontLoader, CreateStatic<AdvDigitFontLoader> >::Instance()->Initialize();

    switch (StageSequence::Manager::GetCurrentMode()) {
    case StageSequence::Manager::MODE_NONE:
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_MEMORY_CHECK);
        break;
    case StageSequence::Manager::MODE_2P_ONCE:
    case StageSequence::Manager::MODE_2P_THREE:
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_BATTLE_MODE);
        break;
    case StageSequence::Manager::MODE_STORY:
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_STORY_MODE);
        break;
    case StageSequence::Manager::MODE_ONCE:
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_SELECT_MODE);
        break;
    case StageSequence::Manager::MODE_FLASHBACK:
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_LIBRARY);
        break;
    default:
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->RequestMode(
            AdvModeManager::MODE_TITLE);
        break;
    }
}

void AdvFolder::Finalize() {
    Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Finalize();
    Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance()->Finalize();
    Singleton<AdvStoryCheckHolder, CreateStatic<AdvStoryCheckHolder> >::Instance()->Finalize();
    Singleton<AdvDigitFontLoader, CreateStatic<AdvDigitFontLoader> >::Instance()->Finalize();
}

} // namespace AdvReal
