/* AdvReal::AdvFolder, the task that runs the advertise-mode phases. The file name is inferred
 * from the class name. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/AdvFolder.h"
#include "Game/Advertise.h"
#include "Game/Singleton.h"
#include "Game/StageSequenceManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkManager_80044254.h"
#include "Game/CsdProjectCache.h"
#include "Game/AdvModeManager.h"
#include "Game/UnkObject_802BF214.h"
#include "Game/fn_802C8308.h"
#include "Game/fn_80353808.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace AdvReal {

AdvFolder::AdvFolder(Task *parent) : Task(parent) {
    m_name = "AdvReal::AdvFolder";
    SetUpdateWhilePaused();
    Initialize();
    fn_80173834(0.0f, 1);
}

AdvFolder::~AdvFolder() {
    Finalize();
}

void AdvFolder::Update(float dt) {
    if (Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->Update()) {
        Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance()->Draw();
    } else {
        fn_801D2FD4();
    }
}

void AdvFolder::Initialize() {
    Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance()->Initialize();
    Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BF1BC();
    Singleton<UnkHolder_802C8390, CreateStatic<UnkHolder_802C8390> >::Instance()->fn_802C8338();
    Singleton<UnkDigitFontLoader_80353AB0, CreateStatic<UnkDigitFontLoader_80353AB0> >::Instance()
        ->fn_80353A90();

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
    Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BF184();
    Singleton<UnkHolder_802C8390, CreateStatic<UnkHolder_802C8390> >::Instance()->fn_802C8308();
    Singleton<UnkDigitFontLoader_80353AB0, CreateStatic<UnkDigitFontLoader_80353AB0> >::Instance()
        ->fn_80353A70();
}

} // namespace AdvReal
