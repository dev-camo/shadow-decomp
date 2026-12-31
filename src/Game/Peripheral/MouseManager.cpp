/* MouseManager and MouseEntry (file name inferred from the classes; contiguous in the North
 * American Xbox release at 0x3121A0..0x312316). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Peripheral/MouseManager.h"

#include <cstring>

namespace Sonicteam {
namespace System {
namespace Peripheral {

/* Initializes the entry fields, leaving the button-state bytes at 0x0C..0x11 alone as in the
 * original. */
MouseEntry::MouseEntry() {
    m_deltaX = 0;
    m_deltaY = 0;
    m_wheel = 0;
    m_repeatDelay = 30;
    m_repeatInterval = 4;
    m_doubleClickDelay = 30;
    m_wheelScale = 1.0f;
    m_moveScale = 1.0f;
    memset(m_repeatTimers, 0, sizeof(m_repeatTimers));
    memset(m_doubleClickTimers, 0, sizeof(m_doubleClickTimers));
}

void MouseEntry::SetMoveScale(float value) {
    m_moveScale = value;
}

/* Constructs the entry array followed by the pointer-slot array. */
MouseManager::MouseManager() {}

MouseEntry::~MouseEntry() {}

MouseManager::~MouseManager() {}

MouseEntry *MouseManager::GetEntry(unsigned int index) {
    return &m_entries[index];
}

void MouseManager::SetManager(std::auto_ptr<IMouseManagerImp> source, unsigned int index) {
    m_managers[index] = source;
}

} // namespace Peripheral
} // namespace System
} // namespace Sonicteam
