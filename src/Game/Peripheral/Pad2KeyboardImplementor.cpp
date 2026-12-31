#include "Game/Peripheral/PeripheralManagerImp.h"
#include "Game/Peripheral/PadManager.h"

#include <cstring>

namespace Sonicteam {
namespace System {
namespace Peripheral {
namespace Pad2Keyboard {

void Implementor::SetKey(int index, unsigned short value) {
    m_keys[index].SetKey(value);
}

void Implementor::SetMask(int index, unsigned int value) {
    m_keys[index].SetMask(value);
}

/* The arrow keys for the directions, Return for X, Backspace for Y, the right Shift key for R and
 * the left Control key for L. */
void Implementor::SetDefaults() {
    SetKey(6, 82);
    SetKey(7, 81);
    SetKey(8, 80);
    SetKey(9, 79);
    SetKey(9, 79); // The original sets the right arrow twice.
    SetKey(3, 40);
    SetKey(4, 42);
    SetMask(13, 32);
    SetMask(12, 1);
}

} // namespace Pad2Keyboard
} // namespace Peripheral
} // namespace System
} // namespace Sonicteam

Pad2KeyboardBinding::Pad2KeyboardBinding() {
    Clear();
}

Pad2KeyboardBinding::~Pad2KeyboardBinding() {}

void Pad2KeyboardBinding::SetKey(unsigned short value) {
    Clear();
    key = value;
    mode = 1;
}

void Pad2KeyboardBinding::SetMask(unsigned int value) {
    Clear();
    mask = value;
    mode = 2;
}

namespace Sonicteam {
namespace System {
namespace Peripheral {
namespace Pad2Keyboard {

Implementor::Implementor(int pad) : m_pad(pad) {
    m_sample.status = SAMPLE_STATUS_DISCONNECTED;
    m_sample.toggles = 0;
    m_sample.mask = 0;
    m_sample.count = 0;
    std::memset(m_sample.keys, 0, sizeof(m_sample.keys));
    SetDefaults();
}

Implementor::~Implementor() {}

bool Implementor::Read(KeyboardSample *samples, unsigned int count) {
    PadEntry *entry = GetPadManager()->GetEntry(m_pad);
    if (entry) {
        unsigned int flags = entry->state.held;
        std::memset(m_sample.keys, 0, sizeof(m_sample.keys));
        m_sample.count = 0;
        m_sample.mask = 0;
        //! @bug The original uses the byte size as a record count, reading past the 18
        //! bindings and potentially shifting by 32 or more. Portable builds count records.
#ifdef SHADOW_MATCHING
        const unsigned int keyCount = sizeof(m_keys);
#else
        const unsigned int keyCount = sizeof(m_keys) / sizeof(m_keys[0]);
#endif
        for (unsigned int i = 0; i < keyCount; ++i) {
            if (m_keys[i].mode == 0) {
                continue;
            }
            if (m_keys[i].mode == 1) {
                if (m_sample.count < 8 && (flags & (1u << i))) {
                    unsigned short key = m_keys[i].key;
                    if (key == 0x53) {
                        m_sample.toggles ^= 1;
                    } else if (key == 0x39) {
                        m_sample.toggles ^= 2;
                    } else if (key == 0x47) {
                        m_sample.toggles ^= 4;
                    }
                    m_sample.keys[m_sample.count] = key;
                    ++m_sample.count;
                }
            } else if (m_keys[i].mode == 2) {
                if (flags & (1u << i)) {
                    m_sample.mask |= m_keys[i].mask;
                }
            }
        }
        m_sample.status = SAMPLE_STATUS_OK;
    } else {
        m_sample.status = SAMPLE_STATUS_DISCONNECTED;
        m_sample.toggles = 0;
        m_sample.mask = 0;
        m_sample.count = 0;
        std::memset(m_sample.keys, 0, sizeof(m_sample.keys));
    }
    std::memcpy(samples, &m_sample, sizeof(m_sample));
    for (unsigned int i = 1; i < count; ++i) {
        samples[i].status = SAMPLE_STATUS_DISCONNECTED;
    }
    return true;
}

void Implementor::UnkSlot1() {}

} // namespace Pad2Keyboard
} // namespace Peripheral
} // namespace System
} // namespace Sonicteam
