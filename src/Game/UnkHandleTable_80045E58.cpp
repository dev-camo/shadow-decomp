/* The table that HandleUser objects register in (placeholder name; the original source filename
 * is unknown). USA (GUPE8P) .text 0x80045C7C..0x80045F9C. Definitions are in reverse address
 * order: the compiler emits the last definition first.
 *
 * Game/fn_800459CC.cpp and Game/fn_80045AD0.cpp, just before this file, are separate files: the
 * .sbss of this range is three groups (0x805EE140, 0x805EE150, 0x805EE158), and each of the first
 * two ends with its singleton's static pointer, which the compiler emits after the rest of a
 * file's data. The node pool's .bss also starts 8-aligned after the table's (0x80573200). */
#include "Game/UnkHandleTable_80045E58.h"
#include "Game/UnkScreen_80272E94.h"

/* A point and a size that only the static constructor touches in the game (placeholder names).
 * They would make the rectangle from (0, 340) to (640, 460). */
static UnkPoint_80272EDC<int> lbl_805EE158 = UnkPoint_80272EDC<int>(0, 340);
static UnkSize_80272EDC<int> lbl_805EE160 = UnkSize_80272EDC<int>(640, 120);

/* Matching workaround: stand-in for a function the linker stripped from the game (inferred; its
 * body is not the original's). The copy of UnkRect_80272E94's constructor that the link keeps
 * (USA (GUPE8P) 0x80045EFC) comes right after UnkHandleSlot_80045ED8::Assign, before the static
 * constructor, where the compiler places it only after a function defined first in the file that
 * calls it; no function the game keeps here calls it, and the linker strips this one (nothing
 * calls it). The two statics above have no other user. Revisit when the stripped code is
 * known. */
static void UnkHandleTable_StrippedRect(void) {
    UnkRect_80272E94<int> rect(lbl_805EE158, lbl_805EE160);
}

void UnkHandleSlot_80045ED8::Assign(HandleUser *user) {
    m_handle.m_serial++;
    user->field_0x4 = m_handle;
    m_user = user;
}

UnkHandleTable_80045E58::UnkHandleTable_80045E58() {
    m_slots = static_cast<UnkHandleSlot_80045ED8 *>(
        fn_80049B90(SLOT_COUNT * sizeof(UnkHandleSlot_80045ED8), 2));
    for (s16 i = 0; i < SLOT_COUNT; i++) {
        UnkHandleSlot_80045ED8 *slot = &m_slots[i];
        slot->m_handle.m_serial = 0;
        slot->m_handle.m_index = i;
        slot->m_user = 0;
    }
    m_cursor = 0;
}

UnkHandleTable_80045E58::~UnkHandleTable_80045E58() {
    if (m_slots != 0) {
        fn_80049B34(m_slots);
        m_slots = 0;
    }
}

int UnkHandleTable_80045E58::Register(HandleUser *user) {
    int tries = 0;
    do {
        tries++;
        if (m_cursor >= SLOT_COUNT) {
            m_cursor -= SLOT_COUNT;
        }
        UnkHandleSlot_80045ED8 *slot = &m_slots[m_cursor];
        if (slot->m_user == 0) {
            slot->Assign(user);
            return 1;
        }
        m_cursor++;
    } while (tries <= SLOT_COUNT);
    return 0;
}

s16 UnkHandle_80039ED4::GetIndex() const {
    return m_index;
}

int UnkHandleTable_80045E58::Unregister(UnkHandle_80039ED4 *handle) {
    if (handle->m_index != -1) {
        UnkHandleSlot_80045ED8 *slot = &m_slots[handle->GetIndex()];
        handle->Reset();
        slot->m_user = 0;
        return 1;
    }
    return 0;
}

HandleUser *UnkHandleSlot_80045ED8::Get(UnkHandle_80039ED4 handle) {
    if (handle == m_handle) {
        return m_user;
    }
    return 0;
}

HandleUser *UnkHandleTable_80045E58::Find(const UnkHandle_80039ED4 handle) {
    if (handle.m_index != -1) {
        return m_slots[handle.m_index].Get(handle);
    }
    return 0;
}
