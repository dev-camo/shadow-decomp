/* AdvReal::AdvFolder, the task that runs the advertise-mode phases. The file name is inferred
 * from the class name. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/AdvFolder.h"
#include "Game/Advertise.h"
#include "Game/Singleton.h"
#include "Game/StageSequenceManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkObject_802B585C.h"
#include "Game/UnkObject_802B7534.h"
#include "Game/UnkObject_802BF214.h"
#include "Game/fn_802C8308.h"
#include "Game/fn_80353808.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace AdvReal {

AdvFolder::AdvFolder(Task *parent) : Task(parent) {
    m_name = "AdvReal::AdvFolder";
    SetUpdateWhilePaused();
    fn_802B62AC();
    fn_80173834(0.0f, 1);
}

AdvFolder::~AdvFolder() {
    fn_802B61B8();
}

void AdvFolder::Update(float dt) {
    if (Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()
            ->fn_802B74D8()) {
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7498();
    } else {
        fn_801D2FD4();
    }
}

void AdvFolder::fn_802B62AC() {
    Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5858();
    Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BF1BC();
    Singleton<UnkHolder_802C8390, CreateStatic<UnkHolder_802C8390> >::Instance()->fn_802C8338();
    Singleton<UnkDigitFontLoader_80353AB0, CreateStatic<UnkDigitFontLoader_80353AB0> >::Instance()
        ->fn_80353A90();

    switch (StageSequence::Manager::GetCurrentMode()) {
    case StageSequence::Manager::MODE_NONE:
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            UnkObject_802B7534::MODE_MEMORY_CHECK);
        break;
    case StageSequence::Manager::MODE_2P_ONCE:
    case StageSequence::Manager::MODE_2P_THREE:
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            UnkObject_802B7534::MODE_BATTLE_MODE);
        break;
    case StageSequence::Manager::MODE_STORY:
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            UnkObject_802B7534::MODE_STORY_MODE);
        break;
    case StageSequence::Manager::MODE_ONCE:
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            UnkObject_802B7534::MODE_SELECT_MODE);
        break;
    case StageSequence::Manager::MODE_FLASHBACK:
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            UnkObject_802B7534::MODE_LIBRARY);
        break;
    default:
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            UnkObject_802B7534::MODE_TITLE);
        break;
    }
}

void AdvFolder::fn_802B61B8() {
    Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5838();
    Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BF184();
    Singleton<UnkHolder_802C8390, CreateStatic<UnkHolder_802C8390> >::Instance()->fn_802C8308();
    Singleton<UnkDigitFontLoader_80353AB0, CreateStatic<UnkDigitFontLoader_80353AB0> >::Instance()
        ->fn_80353A70();
}

} // namespace AdvReal
