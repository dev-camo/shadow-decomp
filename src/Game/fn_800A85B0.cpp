/* Player input-state mapping and vector updates. The original filename and the input-state
 * class name are unknown. */
#include "Game/MinMax.h"
#include "Game/PlayerBase.h"
#include "Game/UnkObject_80051734.h"
#include "Game/fn_8040D8DC.h"

/* The masks that the constructor copies to 0x2C. The update sets bit n of the word at 0x18 when
 * the entry's flags share a bit with mask n. */
static const u32 lbl_804B2B30[22] = {
    0x400, 0x400, 0x2,  0x1,   0x1,   0x2,  0x8, 0x10,   0x2000, 0x100,  0x80,
    0x200, 0x40,  0x80, 0x100, 0x200, 0x20, 0x4, 0x1000, 0x2000, 0x4000, 0x8000,
};

UnkObject_80079F8C::UnkObject_80079F8C()
    : m_pad(0), m_padIndex(-1), m_buttons(0), m_buttonsUp(0), m_pressed(0), m_released(0),
      m_idleTime(0.0f) {
    for (int i = 0; i < 22; ++i) {
        m_buttonMasks[i] = lbl_804B2B30[i];
    }
}

UnkObject_80079F8C::~UnkObject_80079F8C() {}

/* index must be 0 or 1. Only the resulting entry number is range-checked. */
void UnkObject_80079F8C::fn_800A871C(int index) {
    const UnkObject_80051734 *mapping = UnkObjectSingleton_80051734::Instance();
    m_padIndex = mapping->field_0x11C[index];

    if (m_padIndex < 2) {
        m_pad = fn_80009208()->fn_8040DB6C(m_padIndex);
    } else {
        m_pad = 0;
    }
}

void UnkObject_80079F8C::fn_800A85B0(float dt) {
    m_idleTime += dt;
    m_idleTime = Min(m_idleTime, 1000.0f);
    m_previousButtons = m_buttons;
    m_buttons = 0;
    Fn8040DB6CEntry *entry = m_pad;
    if (entry != 0) {
        u32 flags = entry->state.flags;
        const u32 *mask = m_buttonMasks;
        u32 bit = 1;
        for (int i = 0; i < 22; ++i) {
            if (flags & *mask) {
                m_buttons |= bit;
            }
            bit <<= 1;
            ++mask;
        }
        m_stick.x = entry->state.field_0x10.x;
        m_stick.y = entry->state.field_0x10.y;
        m_subStick.x = entry->state.field_0x1C.x;
        m_subStick.y = entry->state.field_0x1C.y;
        if (m_stick.LengthSquared() > 1.0f) {
            m_stick.Normalize();
        }
        if (m_subStick.LengthSquared() > 1.0f) {
            m_subStick.Normalize();
        }
        /* Any mapped flag, or a first vector whose squared length is not below 0.0001f, resets
         * the float at 0x84. The original branches on the less-than result alone; >= would add
         * a cror. */
        if (m_buttons != 0 || !(m_stick.x * m_stick.x + m_stick.y * m_stick.y < 0.0001f)) {
            m_idleTime = 0.0f;
        }
    } else {
        m_buttons = 0;
        m_stick.Clear();
        m_subStick.Clear();
    }
    m_buttonsUp = ~m_buttons;
    m_pressed = m_buttons & ~m_previousButtons;
    m_released = m_previousButtons & ~m_buttons;
}
