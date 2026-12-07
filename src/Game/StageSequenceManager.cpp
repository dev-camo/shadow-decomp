/* StageSequence::Manager (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequenceManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_801E59B8.h"
#include "Game/Singleton.h"
#include "layout_check.h"

namespace StageSequence {

namespace PlayOnce {
class Phase : public StageSequenceBase {
  public:
    Phase();
    virtual ~Phase();
    /* 0x4 */ void *field_0x4;
};
CHECK_SIZEOF(Phase, 0x8);
} // namespace PlayOnce

namespace PlayStory {
class Phase : public StageSequenceBase {
  public:
    Phase();
    virtual ~Phase();
    /* 0x4 */ void *field_0x4;
};
CHECK_SIZEOF(Phase, 0x8);
} // namespace PlayStory

namespace PlayEvent {
class Phase : public StageSequenceBase {
  public:
    Phase();
    virtual ~Phase();
    /* 0x4 */ void *field_0x4;
};
CHECK_SIZEOF(Phase, 0x8);
} // namespace PlayEvent

namespace Play2POnce {
class Phase : public StageSequenceBase {
  public:
    Phase();
    virtual ~Phase();
    /* 0x4 */ void *field_0x4;
};
CHECK_SIZEOF(Phase, 0x8);
} // namespace Play2POnce

namespace Play2PThree {
class Phase : public StageSequenceBase {
  public:
    Phase();
    virtual ~Phase();
    /* 0x4 */ void *field_0x4;
};
CHECK_SIZEOF(Phase, 0x8);
} // namespace Play2PThree

namespace MovieTest {
class Phase : public StageSequenceBase {
  public:
    Phase();
    virtual ~Phase();
    /* 0x4 */ void *field_0x4;
};
CHECK_SIZEOF(Phase, 0x8);
} // namespace MovieTest

namespace PlayHard {
class Phase : public StageSequenceBase {
  public:
    Phase();
    virtual ~Phase();
    /* 0x4 */ void *field_0x4;
};
CHECK_SIZEOF(Phase, 0x8);
} // namespace PlayHard

namespace PlayFlashback {
class Phase : public StageSequenceBase {
  public:
    Phase();
    virtual ~Phase();
    /* 0x4 */ void *field_0x4;
};
CHECK_SIZEOF(Phase, 0x8);
} // namespace PlayFlashback

s32 Manager::s_nextMode = -1;
s32 Manager::s_currentMode = -1;

Manager::Manager() : field_0x4(-1), m_phase() {}

Manager::~Manager() {}

void Manager::SetNextMode(s32 mode) {
    s_nextMode = mode;
}

s32 Manager::GetCurrentMode() {
    return s_currentMode;
}

bool Manager::UnkSlot1() {
    switch (s_nextMode) {
    case -1:
        m_phase.reset();
        break;
    case 0:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayOnce::Phase());
        break;
    case 1:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayStory::Phase());
        break;
    case 2:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayEvent::Phase());
        break;
    case 3:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new Play2POnce::Phase());
        break;
    case 4:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new Play2PThree::Phase());
        break;
    case 5:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new MovieTest::Phase());
        break;
    case 6:
        m_phase.reset();
        field_0x4 = s_nextMode;
        s_currentMode = field_0x4;
        lbl_8057D6A0.field_0xCC.field_0x0 = field_0x4;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayHard::Phase());
        break;
    case 7:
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
    s_nextMode = -1;
    Sonicteam::System::Singleton<UnkObject_801E59B8,
                                 Sonicteam::System::CreateStatic<UnkObject_801E59B8> >::Instance()
        ->fn_801E5840();
    return true;
}

void Manager::UnkSlot4() {
    if (m_phase.get() != 0) {
        m_phase->UnkSlot2();
    }
}

} // namespace StageSequence
