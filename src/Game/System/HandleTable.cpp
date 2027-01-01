/* The table that HandleUser objects register in (file name inferred from the class). USA (GUPE8P)
 * .text 0x80045C7C..0x80045F9C. Definitions are in reverse address order: the compiler emits the
 * last definition first.
 *
 * HandleUser.cpp and HandleListPool.cpp, just before this file, are separate files: the
 * .sbss of this range is three groups (0x805EE140, 0x805EE150, 0x805EE158), and each of the first
 * two ends with its singleton's static pointer, which the compiler emits after the rest of a file's
 * data. The node pool's .bss also starts 8-aligned after the table's (0x80573200). */
#include "Game/System/HandleTable.h"

/* The PS2 link keeps just eight functions from this file (USA, SLUS_212.61, 0x467250..0x4674E0).
 * The GameCube link also keeps the point, size and static initializer below. */
#ifndef PLATFORM_PS2
#include "Game/Math/Rect.h"

/* A point and a size that only the static constructor touches in the game (placeholder names).
 * They would make the rectangle from (0, 340) to (640, 460). */
static Point<int> lbl_805EE158 = Point<int>(0, 340);
static Size<int> lbl_805EE160 = Size<int>(640, 120);

/* Matching workaround: stand-in for a function the linker stripped from the game (inferred; its
 * body is not the original's). The copy of Rect's constructor that the link keeps (USA (GUPE8P)
 * 0x80045EFC) comes right after HandleSlot::Assign, before the static constructor, where the
 * compiler places it only after a function defined first in the file that calls it; no function the
 * game keeps here calls it, and the linker strips this one (nothing calls it). The two statics
 * above have no other user. Revisit when the stripped code is known. */
static void HandleTable_StrippedRect(void) {
    Rect<int> rect(lbl_805EE158, lbl_805EE160);
}
#endif

void HandleSlot::Assign(HandleUser *user) {
    m_handle.m_serial++;
    user->m_handle = m_handle;
    m_user = user;
}

HandleTable::HandleTable() {
    m_slots = static_cast<HandleSlot *>(AllocateMemory(SLOT_COUNT * sizeof(HandleSlot), HEAP_ETC));
    for (s16 i = 0; i < SLOT_COUNT; i++) {
        HandleSlot *slot = &m_slots[i];
        slot->m_handle.m_serial = 0;
        slot->m_handle.m_index = i;
        slot->m_user = 0;
    }
    m_cursor = 0;
}

HandleTable::~HandleTable() {
    if (m_slots) {
        FreeMemory(m_slots);
        m_slots = 0;
    }
}

bool HandleTable::Register(HandleUser *user) {
    int tries = 0;
    do {
        tries++;
        if (m_cursor >= SLOT_COUNT) {
            m_cursor -= SLOT_COUNT;
        }
        HandleSlot *slot = &m_slots[m_cursor];
        if (!slot->m_user) {
            slot->Assign(user);
            return true;
        }
        m_cursor++;
    } while (tries <= SLOT_COUNT);
    return false;
}

bool HandleTable::Unregister(Handle *handle) {
    if (handle->GetIndex() != -1) {
        m_slots[handle->GetIndex()].Release(handle);
        return true;
    }
    return false;
}

HandleUser *HandleTable::Find(Handle handle) {
    if (handle.GetIndex() != -1) {
        return m_slots[handle.GetIndex()].Get(handle);
    }
    return 0;
}
