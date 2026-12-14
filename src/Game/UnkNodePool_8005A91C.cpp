/* Pool of 0x18-byte weak_ptr list nodes (placeholder file name; USA (GUPE8P) .text
 * 0x8005097C..0x80050BA0). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/UnkAttackList_8005A8C0.h"

UnkNodePool_8005A91C::UnkNodePool_8005A91C(s32 capacity) {
    if ((m_nodes = new UnkPoolNode_80050B4C[capacity]) == 0) {
        while (true) {
        }
    }
    m_capacity = capacity;
    m_used = 0;
    m_free = m_nodes;

    UnkPoolNode_80050B4C *node = m_free;
    for (s32 i = 0; i < capacity; i++, node++) {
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

UnkNodePool_8005A91C::~UnkNodePool_8005A91C() {
    if (m_nodes != 0) {
        delete[] m_nodes;
        m_nodes = 0;
    }
}
