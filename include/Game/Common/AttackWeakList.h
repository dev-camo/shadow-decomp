#ifndef GAME_COMMON_ATTACKWEAKLIST_H
#define GAME_COMMON_ATTACKWEAKLIST_H

#include "Game/System/WeakListPool.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* A list of weak pointers to attack objects (name inferred), in which an attack object keeps those
 * that it has hit. The entries and the empty node at the end come from the WeakListPool, or from
 * operator new when the pool has only one node left. */
class AttackWeakList {
  public:
    /* Out-of-line copy at USA (GUPE8P) 0x8005A8C0. Its definition in the class makes every file
     * that includes this header reserve the pool's statics: the 12-byte registration record
     * precedes the first vectors in Weight and Helicopter. */
    AttackWeakList() {
        AttackWeakListNode *node;
        m_pool = WeakListPoolSingleton::Instance();
        AllocateNode(&node);
        node->m_ptr = 0;
        m_first = m_end = node;
        m_count = 0;
    }
    /* Clears the list and releases the end node (0x8005A610). */
    ~AttackWeakList() {
        Clear();
        if (!m_first->m_allocated) {
            m_pool->Free(m_first);
        } else {
            delete m_first;
        }
    }

    /* Frees every node before the end node and resets the count to zero (name inferred). */
    void Clear() {
        AttackWeakListNode *node = m_first;
        while (node != m_end) {
            AttackWeakListNode *next = node->m_next;
            if (!node->m_allocated) {
                m_pool->Free(node);
            } else {
                delete node;
            }
            node = next;
        }
        m_end->m_prev = 0;
        m_first = m_end;
        m_count = 0;
    }
    /* Stores the next free node or a heap allocation in *out (name inferred). The allocation must
     * succeed. */
    inline void AllocateNode(AttackWeakListNode **out);
    /* Returns the first node (name inferred). */
    AttackWeakListNode *Begin() {
        return m_first;
    }
    /* Returns the end node (name inferred). */
    AttackWeakListNode *End() {
        return m_end;
    }

    /* Inserts attack at the front of the list, with a copy of its pointer while it is alive (name
     * inferred). */
    inline void
    PushFront(boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack);

    /* 0x0 */ WeakListPool *m_pool;
    /* 0x4 */ int m_count;
    /* 0x8 */ AttackWeakListNode *m_first;
    /* 0xC */ AttackWeakListNode *m_end; /* the empty node behind the last one */
};
CHECK_SIZEOF(AttackWeakList, 0x10);

inline void AttackWeakList::AllocateNode(AttackWeakListNode **out) {
    AttackWeakListNode *node;
    WeakListPool *pool = m_pool;
    node = reinterpret_cast<AttackWeakListNode *>(pool->m_free);
    if (pool->m_used == pool->m_capacity - 1) {
        node = 0;
    } else {
        node->m_next->m_prev = 0;
        pool->m_used++;
        pool->m_free = reinterpret_cast<WeakListPoolNode *>(node->m_next);
        node->m_next = 0;
    }
    if (!node) {
        node = new AttackWeakListNode();
        node->m_allocated = true;
    }
    *out = node;
}

inline void AttackWeakList::PushFront(
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack) {
    AttackWeakListNode *node;
    AllocateNode(&node);
    node->m_prev = 0;
    node->m_value = attack;
    if (attack.lock()) {
        node->m_ptr = attack.lock().get();
    } else {
        node->m_ptr = 0;
    }
    node->m_next = m_first;
    m_first->m_prev = node;
    m_first = node;
    m_count++;
}

/* Iterator over the nodes of an AttackWeakList (name inferred; out-of-line copies at USA (GUPE8P)
 * 0x80054D4C..0x80054DC0). */
class AttackWeakListIterator {
  public:
    AttackWeakListIterator(AttackWeakListNode *node) : m_node(node) {}

    /* Advances to m_node->m_next and returns the previous iterator (name inferred). */
    AttackWeakListIterator operator++(int) {
        AttackWeakListIterator prev = *this;
        m_node = m_node ? m_node->m_next : 0;
        return prev;
    }
    /* Returns a copy of m_node->m_value (name inferred). */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> operator*() const {
        return m_node->GetValue();
    }
    /* Compares the wrapped node pointer (name inferred). */
    bool operator!=(AttackWeakListNode *other) const {
        return m_node != other;
    }

    /* 0x0 */ AttackWeakListNode *m_node;
};
CHECK_SIZEOF(AttackWeakListIterator, 0x4);

#endif
