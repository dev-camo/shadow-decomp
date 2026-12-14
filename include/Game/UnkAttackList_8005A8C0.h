#ifndef GAME_UNKATTACKLIST_8005A8C0_H
#define GAME_UNKATTACKLIST_8005A8C0_H

#include "Game/CharaColliAttack.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* Node of UnkAttackList_8005A8C0 (placeholder name; 0x18 bytes, same layout as
 * UnkPtrListNode_80028B30 with a weak_ptr<CharaColliAttack> element). */
class UnkAttackListNode_800535A4 {
  public:
    UnkAttackListNode_800535A4() : m_ptr(0), m_prev(0), m_next(0), m_allocated(false) {}

    /* Returns a copy of m_value (name inferred; USA (GUPE8P) 0x80054DA0). */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> GetValue() const {
        return m_value;
    }

    /* 0x00 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_value;
    /* 0x08 */ SonicteamUSA::System::CharaColli::CharaColliAttack *m_ptr;
    /* 0x0C */ UnkAttackListNode_800535A4 *m_prev;
    /* 0x10 */ UnkAttackListNode_800535A4 *m_next;
    /* 0x14 */ bool m_allocated;
};
CHECK_SIZEOF(UnkAttackListNode_800535A4, 0x18);

class UnkPoolElement_80050B90;

/* Generic weak_ptr pool node layout (0x18 bytes; matches UnkAttackListNode_800535A4). The pool's
 * own element type is unknown (the original DOL keeps both this node/weak_ptr ctor at USA (GUPE8P)
 * 0x80050B4C/0x80050B90 and BulletCannon's CharaColliAttack copies at 0x80053644/0x80053688). */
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

/* Shared pool of 0x200 UnkPoolNode_80050B4C nodes (placeholder name; constructor at USA (GUPE8P)
 * 0x80050A7C, destructor at 0x8005097C). Lists view pooled nodes with their own element type. */
class UnkNodePool_8005A91C {
  public:
    /* Allocates an array of capacity nodes and links them into the free list (USA (GUPE8P)
     * 0x80050A7C). Contract: requires capacity >= 1; hangs in an infinite loop if allocation
     * fails. */
    UnkNodePool_8005A91C(s32 capacity = 0x200);
    ~UnkNodePool_8005A91C();

    /* Returns a pooled node to the head of the free list and resets its weak_ptr (name inferred;
     * unchecked contract: assumes m_free is non-null, i.e. at least one free node remains). */
    void Free(UnkAttackListNode_800535A4 *node) {
        UnkPoolNode_80050B4C *poolNode = reinterpret_cast<UnkPoolNode_80050B4C *>(node);
        m_free->m_prev = poolNode;
        poolNode->m_next = m_free;
        poolNode->m_prev = 0;
        m_free = poolNode;
        node->m_value.reset();
        m_used--;
    }

    /* 0x0 */ UnkPoolNode_80050B4C *m_nodes;
    /* 0x4 */ UnkPoolNode_80050B4C *m_free;
    /* 0x8 */ s32 m_capacity;
    /* 0xC */ s32 m_used;
};
CHECK_SIZEOF(UnkNodePool_8005A91C, 0x10);

/* Iterator over UnkAttackList_8005A8C0 nodes (placeholder name; out-of-line helpers at USA
 * (GUPE8P) 0x80054D4C..0x80054DC0). */
class UnkAttackListIterator_80054D4C {
  public:
    UnkAttackListIterator_80054D4C(UnkAttackListNode_800535A4 *node) : m_node(node) {}

    /* Advances to m_node->m_next and returns the previous iterator (name inferred). */
    UnkAttackListIterator_80054D4C operator++(int) {
        UnkAttackListIterator_80054D4C prev = *this;
        m_node = m_node != 0 ? m_node->m_next : 0;
        return prev;
    }
    /* Returns a copy of m_node->m_value (name inferred). */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> operator*() const {
        return m_node->GetValue();
    }
    /* Compares the wrapped node pointer (name inferred). */
    bool operator!=(UnkAttackListNode_800535A4 *other) const {
        return m_node != other;
    }

    /* 0x0 */ UnkAttackListNode_800535A4 *m_node;
};
CHECK_SIZEOF(UnkAttackListIterator_80054D4C, 0x4);

/* Matching workaround: AllocateNode, fn_80053340 and fn_800532F8 are defined inline here rather
 * than in CharaColliAttack.h so their weak copies land on-demand after Cannon::OnAttackCallback1
 * (USA (GUPE8P) 0x800532F8, 0x80053340, 0x800535A4), while callers that include only
 * CharaColliAttack.h call them out of line without emitting extra copies (including this header in
 * CommonBomb.cpp or BulletGun.cpp changes those objects). Those callers use the inline functions
 * without their definition (C++03 7.1.2/4), relying on BulletCannon.o's copy, so a port must make
 * the definitions visible. Revisit if the original header split is recovered. */
inline void UnkAttackList_8005A8C0::AllocateNode(UnkAttackListNode_800535A4 **out) {
    UnkAttackListNode_800535A4 *node;
    UnkNodePool_8005A91C *pool = field_0x0;
    node = reinterpret_cast<UnkAttackListNode_800535A4 *>(pool->m_free);
    if (pool->m_used == pool->m_capacity - 1) {
        node = 0;
    } else {
        node->m_next->m_prev = 0;
        pool->m_used++;
        pool->m_free = reinterpret_cast<UnkPoolNode_80050B4C *>(node->m_next);
        node->m_next = 0;
    }
    if (node == 0) {
        node = new UnkAttackListNode_800535A4();
        node->m_allocated = true;
    }
    *out = node;
}

inline void UnkAttackList_8005A8C0::fn_80053340(
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack) {
    UnkAttackListNode_800535A4 *node;
    AllocateNode(&node);
    node->m_prev = 0;
    node->m_value = attack;
    if (attack.lock().get() != 0) {
        node->m_ptr = attack.lock().get();
    } else {
        node->m_ptr = 0;
    }
    node->m_next = field_0x8;
    field_0x8->m_prev = node;
    field_0x8 = node;
    field_0x4++;
}

inline void SonicteamUSA::System::CharaColli::CharaColliAttack::fn_800532F8(
    boost::weak_ptr<CharaColliAttack> attack) {
    field_0x44.fn_80053340(attack);
}

inline void SonicteamUSA::System::CharaColli::CharaColliAttack::fn_80054C6C(
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> other) {
    if (!other.expired()) {
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> locked(other);
        if (locked.get() == 0) {
            return;
        }
        for (UnkAttackListIterator_80054D4C it(locked->field_0x44.Begin());
             it != locked->field_0x44.End(); it++) {
            fn_800532F8(*it);
        }
    }
}

#endif
