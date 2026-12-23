/* UnkObject_802B7534, the singleton that creates and updates the current advertise-mode phase
 * (original file name unknown; the unit's sections start after AdvFolder's at 8-byte boundaries
 * in all three regions). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/UnkObject_802B7534.h"
#include "Game/AdvRealBattleMode.h"
#include "Game/AdvRealLogo.h"
#include "Game/AdvRealMemoryCheck.h"
#include "Game/AdvRealMovie.h"
#include "Game/AdvRealOption.h"
#include "Game/AdvRealSelectMode.h"
#include "Game/AdvRealStoryLibrary.h"
#include "Game/AdvRealSynopsis.h"
#include "Game/AdvRealTitle.h"

UnkObject_802B7534::UnkObject_802B7534() {
    field_0x0 = MODE_TITLE;
}

bool UnkObject_802B7534::fn_802B7528(int mode) {
    field_0x0 = mode;
    return true;
}

bool UnkObject_802B7534::fn_802B74D8() {
    fn_802B6470();
    if (field_0x8) {
        return field_0x8->UnkSlot1();
    }
    return false;
}

bool UnkObject_802B7534::fn_802B7498() {
    if (field_0x8) {
        return field_0x8->UnkSlot2();
    }
    return false;
}

void UnkObject_802B7534::fn_802B6470() {
    if (field_0x0 == field_0x4) {
        return;
    }
    field_0x4 = field_0x0;
    field_0x8.reset();

    switch (field_0x4) {
    case MODE_TITLE:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Title::Phase());
        break;
    case MODE_OPTION:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Option::Phase());
        break;
    case MODE_STORY_MODE:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::StoryLibrary::Phase(0));
        break;
    case MODE_LIBRARY:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::StoryLibrary::Phase(1));
        break;
    case MODE_SYNOPSIS:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Synopsis::Phase());
        break;
    case MODE_SELECT_MODE:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::SelectMode::Phase());
        break;
    case MODE_BATTLE_MODE:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::BattleMode::Phase());
        break;
    case MODE_MOVIE:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Movie::Phase());
        break;
    case MODE_MEMORY_CHECK:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::MemoryCheck::Phase());
        break;
    case MODE_LOGO:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Logo::Phase());
        break;
    }
}
