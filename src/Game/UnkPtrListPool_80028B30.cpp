/* Pool of 0x18-byte shared_ptr list nodes (placeholder file name; USA (GUPE8P) .text
 * 0x8004E870..0x8004EA3C). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/UnkPtrList_80028B30.h"

UnkPtrListPool_80028B30::UnkPtrListPool_80028B30(s32 capacity) {
    if ((m_nodes = new UnkPoolNode_80028B30[capacity]) == 0) {
        while (true) {
        }
    }
    m_capacity = capacity;
    m_used = 0;
    m_free = m_nodes;

    UnkPoolNode_80028B30 *node = m_free;
    for (s32 i = 0; i < capacity; i++, node++) {
        /* Original resets each freshly default-constructed node's shared_ptr. */
        node->m_value.reset();
        if (i == 0) {
            node->m_prev = 0;
        } else {
            node->m_prev = node - 1;
        }
        if (i == capacity - 1) {
            node->m_next = 0;
        } else {
            node->m_next = node + 1;
        }
    }
}

UnkPtrListPool_80028B30::~UnkPtrListPool_80028B30() {
    if (m_nodes != 0) {
        delete[] m_nodes;
        m_nodes = 0;
    }
}
