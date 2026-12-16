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
    field_0x0 = 1;
}

bool UnkObject_802B7534::fn_802B7528(int phase) {
    field_0x0 = phase;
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
    case 1:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Title::Phase());
        break;
    case 2:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Option::Phase());
        break;
    case 3:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::StoryLibrary::Phase(0));
        break;
    case 4:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::StoryLibrary::Phase(1));
        break;
    case 5:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Synopsis::Phase());
        break;
    case 6:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::SelectMode::Phase());
        break;
    case 7:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::BattleMode::Phase());
        break;
    case 8:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Movie::Phase());
        break;
    case 9:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::MemoryCheck::Phase());
        break;
    case 10:
        field_0x8 = boost::shared_ptr<AdvReal::AdvBase>(new AdvReal::Logo::Phase());
        break;
    }
}
