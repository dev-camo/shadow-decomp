/* The pool of the nodes of lists with weak pointers (file name inferred from its contents; USA
 * (GUPE8P) .text 0x8005097C..0x80050BA0). The functions are in reverse address order, because the
 * compiler emits them last first. */
#include "Game/System/WeakListPool.h"

WeakListPool::WeakListPool(s32 capacity) {
    if ((m_nodes = new WeakListPoolNode[capacity]) == 0) {
        while (true) {
        }
    }
    m_capacity = capacity;
    m_used = 0;
    m_free = m_nodes;

    WeakListPoolNode *node = m_free;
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

WeakListPool::~WeakListPool() {
    if (m_nodes) {
        delete[] m_nodes;
        m_nodes = 0;
    }
}
