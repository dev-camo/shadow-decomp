/* The pool of the nodes of all lists with shared pointers (file name inferred from the class; USA
 * (GUPE8P) .text 0x8004E870..0x8004EA3C). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/System/SharedList.h"

SharedListPool::SharedListPool(s32 capacity) {
    if ((m_nodes = new SharedListPoolNode[capacity]) == 0) {
        while (true) {
        }
    }
    m_capacity = capacity;
    m_used = 0;
    m_free = m_nodes;

    SharedListPoolNode *node = m_free;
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

SharedListPool::~SharedListPool() {
    if (m_nodes) {
        delete[] m_nodes;
        m_nodes = 0;
    }
}
