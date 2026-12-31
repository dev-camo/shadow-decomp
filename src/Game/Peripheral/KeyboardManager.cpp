/* KeyboardManager and its two KeyboardEntry records (file name and member roles inferred). The
 * constructor assigns each entry's index and owner after both records have been constructed.
 * Definitions are in reverse address order (deferred inlining emits last-defined first). */
#include "Game/Peripheral/KeyboardManager.h"
#include "Game/Peripheral/PeripheralManagerImp.h"

namespace Sonicteam {
namespace System {
namespace Peripheral {

KeyboardEntry::KeyboardEntry()
    : m_char(0), m_pressedKey(0), m_lastKey(0xFFFF), m_modifiers(0), m_repeatInterval(4),
      m_repeatDelay(30), m_heldCount(0), m_repeatTimer(0) {}

KeyboardManager::KeyboardManager() {
    for (int i = 0; i < 2; ++i) {
        m_entries[i].m_index = i;
        m_entries[i].m_manager = this;
    }
}

KeyboardEntry::~KeyboardEntry() {}

KeyboardManager::~KeyboardManager() {}

KeyboardEntry *KeyboardManager::GetEntry(unsigned int index) {
    return &m_entries[index];
}

void KeyboardManager::SetManager(std::auto_ptr<IKeyboardManagerImp> manager) {
    m_manager = manager;
}

} // namespace Peripheral
} // namespace System
} // namespace Sonicteam
