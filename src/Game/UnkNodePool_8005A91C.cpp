/* Pool of 0x18-byte weak_ptr list nodes (placeholder file name; USA (GUPE8P) .text
 * 0x8005097C..0x80050BA0). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). The pool's own element type is unknown (the original DOL keeps
 * both this unit's node/weak_ptr ctors at 0x80050B4C/0x80050B90 and BulletCannon's
 * CharaColliAttack copies at 0x80053644/0x80053688, showing they are distinct types, like
 * UnkPtrListPool_80028B30's UnkPoolNode_80028B30). */
#include "Game/UnkAttackList_8005A8C0.h"

class UnkPoolElement_80050B90;

/* Generic pool node layout (0x18 bytes; matches UnkAttackListNode_800535A4). */
class UnkPoolNode_80050B4C {
  public:
    UnkPoolNode_80050B4C() : m_ptr(0), m_prev(0), m_next(0), m_allocated(false) {}

    /* 0x00 */ boost::weak_ptr<UnkPoolElement_80050B90> m_value;
    /* 0x08 */ UnkPoolElement_80050B90 *m_ptr;
    /* 0x0C */ UnkPoolNode_80050B4C *m_prev;
    /* 0x10 */ UnkPoolNode_80050B4C *m_next;
    /* 0x14 */ bool m_allocated;
};
CHECK_SIZEOF(UnkPoolNode_80050B4C, 0x18);

UnkNodePool_8005A91C::UnkNodePool_8005A91C(s32 capacity) {
    UnkPoolNode_80050B4C *nodes = new UnkPoolNode_80050B4C[capacity];
    if ((m_nodes = reinterpret_cast<UnkAttackListNode_800535A4 *>(nodes)) == 0) {
        while (true) {
        }
    }
    m_capacity = capacity;
    m_used = 0;
    m_free = m_nodes;

    UnkAttackListNode_800535A4 *node = m_free;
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
        delete[] reinterpret_cast<UnkPoolNode_80050B4C *>(m_nodes);
        m_nodes = 0;
    }
}
