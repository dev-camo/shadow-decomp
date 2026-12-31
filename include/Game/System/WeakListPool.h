#ifndef GAME_SYSTEM_WEAKLISTPOOL_H
#define GAME_SYSTEM_WEAKLISTPOOL_H

#include "Game/System/Singleton.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliAttack;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* A node of AttackWeakList (name inferred). SharedListNode, the node of a list with shared
 * pointers, has the same members. Constructor at USA (GUPE8P) 0x80053644. */
class AttackWeakListNode {
  public:
    AttackWeakListNode() : m_ptr(0), m_prev(0), m_next(0), m_allocated(false) {}

    /* Returns a copy of m_value (name inferred; USA (GUPE8P) 0x80054DA0). */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> GetValue() const {
        return m_value;
    }

    /* The PS2 release (SLUS-21261) keeps copies of these three: 0x313BE0, 0x30F710 and 0x30EAC0
     * (names inferred). */
    AttackWeakListNode *GetNext() const {
        return m_next;
    }
    bool IsAllocated() const {
        return m_allocated;
    }
    void SetAllocated() {
        m_allocated = true;
    }

    /* 0x00 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_value;
    /* 0x08 */ SonicteamUSA::System::CharaColli::CharaColliAttack *m_ptr;
    /* 0x0C */ AttackWeakListNode *m_prev;
    /* 0x10 */ AttackWeakListNode *m_next;
    /* 0x14 */ bool m_allocated;
};
CHECK_SIZEOF(AttackWeakListNode, 0x18);

class WeakListPoolElement;

/* A node as the pool sees it (name inferred): a list casts it to its own node class, which has the
 * same members. The class that its pointers are declared with in the original is not known;
 * WeakListPoolElement stands for it. It is not CharaColliAttack, because the original has both this
 * constructor (USA (GUPE8P) 0x80050B4C, with that of the weak pointer at 0x80050B90) and
 * AttackWeakListNode's (0x80053644 and 0x80053688). */
class WeakListPoolNode {
  public:
    WeakListPoolNode() : m_ptr(0), m_prev(0), m_next(0), m_allocated(false) {}

    /* 0x00 */ boost::weak_ptr<WeakListPoolElement> m_value;
    /* 0x08 */ WeakListPoolElement *m_ptr;
    /* 0x0C */ WeakListPoolNode *m_prev;
    /* 0x10 */ WeakListPoolNode *m_next;
    /* 0x14 */ bool m_allocated;
};
CHECK_SIZEOF(WeakListPoolNode, 0x18);

/* The nodes of all lists with weak pointers, 0x200 of them (name inferred; constructor at USA
 * (GUPE8P) 0x80050A7C, destructor at 0x8005097C). AttackWeakList and CharaColliWeakList take their
 * nodes from it. */
class WeakListPool {
  public:
    /* Allocates capacity nodes and links them into the free list. capacity must be at least 1; when
     * the allocation fails, the constructor never returns. */
    WeakListPool(s32 capacity = 0x200);
    ~WeakListPool();

    /* Takes the first free node and stores it in *out, or stores null while only one node is left
     * free: the last one is never handed out (name inferred). The PS2 release (SLUS-21261) keeps a
     * copy for AttackWeakListNode, 0x30EB10, and one for CharaColliWeakListNode, 0x36E110. That
     * Take and Free are templates is inferred: overloads would leave the same copies. */
    template <class Node> void Take(Node **out) {
        WeakListPoolNode *node = m_free;
        if (m_used == m_capacity - 1) {
            *out = 0;
            return;
        }
        node->m_next->m_prev = 0;
        m_used++;
        m_free = node->m_next;
        node->m_next = 0;
        *out = reinterpret_cast<Node *>(node);
    }

    /* Puts a node back at the head of the free list and resets its weak pointer (name inferred). At
     * least one other node must be free: m_free is not tested for null. The copies are at USA
     * (GUPE8P) 0x8005A6CC for AttackWeakListNode and at 0x800C4B34 for CharaColliWeakListNode. */
    template <class Node> void Free(Node *node) {
        WeakListPoolNode *poolNode = reinterpret_cast<WeakListPoolNode *>(node);
        m_free->m_prev = poolNode;
        poolNode->m_next = m_free;
        poolNode->m_prev = 0;
        m_free = poolNode;
        node->m_value.reset();
        m_used--;
    }

    /* 0x0 */ WeakListPoolNode *m_nodes;
    /* 0x4 */ WeakListPoolNode *m_free;
    /* 0x8 */ s32 m_capacity;
    /* 0xC */ s32 m_used;
};
CHECK_SIZEOF(WeakListPool, 0x10);

/* Its Instance() has a copy at USA (GUPE8P) 0x8005A91C. */
typedef Sonicteam::System::Singleton<WeakListPool, Sonicteam::System::CreateStatic<WeakListPool> >
    WeakListPoolSingleton;

#endif
