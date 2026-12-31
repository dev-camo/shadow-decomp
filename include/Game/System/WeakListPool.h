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

    /* 0x00 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_value;
    /* 0x08 */ SonicteamUSA::System::CharaColli::CharaColliAttack *m_ptr;
    /* 0x0C */ AttackWeakListNode *m_prev;
    /* 0x10 */ AttackWeakListNode *m_next;
    /* 0x14 */ bool m_allocated;
};
CHECK_SIZEOF(AttackWeakListNode, 0x18);

class WeakListPoolElement;
class CharaColliWeakListNode;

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

    /* Puts a node back at the head of the free list and resets its weak pointer (name inferred). At
     * least one other node must be free: m_free is not tested for null. */
    void Free(AttackWeakListNode *node) {
        WeakListPoolNode *poolNode = reinterpret_cast<WeakListPoolNode *>(node);
        m_free->m_prev = poolNode;
        poolNode->m_next = m_free;
        poolNode->m_prev = 0;
        m_free = poolNode;
        node->m_value.reset();
        m_used--;
    }

    /* The same for the nodes of CharaColliManager's lists (defined in CharaColliWeakList.h;
     * out-of-line copy at USA (GUPE8P) 0x800C4B34). */
    inline void Free(CharaColliWeakListNode *node);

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
