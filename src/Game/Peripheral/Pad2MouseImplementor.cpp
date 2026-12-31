#include "Game/Peripheral/PeripheralManagerImp.h"
#include "Game/Peripheral/PadManager.h"

namespace Sonicteam {
namespace System {
namespace Peripheral {

Pad2MouseImplementor::~Pad2MouseImplementor() {}

bool Pad2MouseImplementor::Read(MouseSample *sample) {
    PadEntry *entry = GetPadManager()->GetEntry(m_pad);
    if (entry) {
        sample->x = static_cast<int>(4.0f * entry->state.stick.x);
        sample->y = static_cast<int>(4.0f * entry->state.stick.y);
        sample->wheel = static_cast<int>(4.0f * entry->state.substick.y);
        sample->buttons = 0;
        unsigned int flags = entry->state.held;
        if (flags & PadState::BUTTON_A) {
            sample->buttons |= 1;
        }
        if (flags & PadState::BUTTON_B) {
            sample->buttons |= 2;
        }
    } else {
        sample->x = 0;
        sample->y = 0;
        sample->wheel = 0;
        sample->buttons = 0;
    }
    return true;
}

} // namespace Peripheral
} // namespace System
} // namespace Sonicteam
