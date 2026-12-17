/* Installation takes ownership even when replacing an existing manager. */
#include "Game/fn_8040D8DC.h"
#include "Game/PeripheralManagerImp.h"
#include <algorithm>

using Sonicteam::System::Peripheral::IManagerImp;

/* Inferred name. The original reads a writable word, separate from the count
 * returned by the installed manager. */
static unsigned int s_padCount = 4;

void UnkEntryArray_8040DC5C::fn_8040D8DC(std::auto_ptr<IManagerImp> manager) {
    m_manager = manager;
    if (m_manager.get()) {
        field_0xB0 = std::min(m_manager->GetCount(), s_padCount);
    } else {
        field_0xB0 = 0;
    }
}
