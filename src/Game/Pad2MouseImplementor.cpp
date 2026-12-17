#include "Game/PeripheralManagerImp.h"
#include "Game/fn_8040D8DC.h"

namespace Sonicteam {
namespace System {
namespace Peripheral {

Pad2MouseImplementor::~Pad2MouseImplementor() {}

bool Pad2MouseImplementor::Read(MouseSample *sample) {
    Fn8040DB6CEntry *entry = fn_80009208()->fn_8040DB6C(m_pad);
    if (entry) {
        sample->x = static_cast<int>(4.0f * entry->state.field_0x10.x);
        sample->y = static_cast<int>(4.0f * entry->state.field_0x10.y);
        sample->field_0x8 = static_cast<int>(4.0f * entry->state.field_0x1C.y);
        sample->buttons = 0;
        unsigned int flags = entry->state.flags;
        if (flags & 1) {
            sample->buttons |= 1;
        }
        if (flags & 2) {
            sample->buttons |= 2;
        }
    } else {
        sample->x = 0;
        sample->y = 0;
        sample->field_0x8 = 0;
        sample->buttons = 0;
    }
    return true;
}

} // namespace Peripheral
} // namespace System
} // namespace Sonicteam
