/* StageSequence::Manager (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequenceManager.h"
#include "Game/StageSequenceMovieTest.h"
#include "Game/StageSequencePlay2POnce.h"
#include "Game/StageSequencePlay2PThree.h"
#include "Game/StageSequencePlayEvent.h"
#include "Game/StageSequencePlayFlashback.h"
#include "Game/StageSequencePlayHard.h"
#include "Game/StageSequencePlayOnce.h"
#include "Game/StageSequencePlayStory.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_801E59B8.h"

UnkGlobal_80584720 lbl_80584720;

namespace StageSequence {

s32 Manager::s_nextMode = MODE_NONE;
s32 Manager::s_currentMode = MODE_NONE;

Manager::Manager() : field_0x4(MODE_NONE), m_phase() {}

Manager::~Manager() {}

void Manager::SetNextMode(s32 mode) {
    s_nextMode = mode;
}

s32 Manager::GetCurrentMode() {
    return s_currentMode;
}

bool Manager::UnkSlot1() {
    switch (s_nextMode) {
    case MODE_NONE:
        m_phase.reset();
        break;
    case MODE_ONCE:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayOnce::Phase());
        break;
    case MODE_STORY:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayStory::Phase());
        break;
    case MODE_EVENT:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayEvent::Phase());
        break;
    case MODE_2P_ONCE:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new Play2POnce::Phase());
        break;
    case MODE_2P_THREE:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new Play2PThree::Phase());
        break;
    case MODE_MOVIE_TEST:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new MovieTest::Phase());
        break;
    case MODE_HARD:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayHard::Phase());
        break;
    case MODE_FLASHBACK:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayFlashback::Phase());
        break;
    }
    return true;
}

int Manager::UnkSlot2() {
    if (m_phase.get() != 0 && m_phase->UnkSlot1()) {
        return 0;
    }
    return 1;
}

bool Manager::UnkSlot3() {
    s_nextMode = MODE_NONE;
    UnkObject_801E59B8::Instance()->fn_801E5840();
    return true;
}

void Manager::UnkSlot4() {
    if (m_phase.get() != 0) {
        m_phase->UnkSlot2();
    }
}

} // namespace StageSequence
