#ifndef GAME_UNKATTACKLIST_8005A8C0_H
#define GAME_UNKATTACKLIST_8005A8C0_H

#include "Game/UnkNodePool_8005A91C.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The attack object's member at 0x44 (placeholder name). The list holds weak pointers to
 * attack objects. Its sentinel and its entries use the same pool of 0x18-byte nodes and
 * fall back to operator new when the pool has only one node left. */
class UnkAttackList_8005A8C0 {
  public:
    /* The constructor at USA (GUPE8P) 0x8005A8C0. Defining it in the class also emits the
     * pool statics in files that include this header. The 12-byte registration record
     * precedes the first vectors in Weight and Helicopter. */
    UnkAttackList_8005A8C0() {
        UnkAttackListNode_800535A4 *node;
        field_0x0 = UnkAttackListPoolSingleton::Instance();
        AllocateNode(&node);
        node->m_ptr = 0;
        field_0x8 = field_0xC = node;
        field_0x4 = 0;
    }
    /* Clears the list and releases its sentinel (0x8005A610). */
    ~UnkAttackList_8005A8C0() {
        Clear();
        if (!field_0x8->m_allocated) {
            field_0x0->Free(field_0x8);
        } else {
            delete field_0x8;
        }
    }

    /* Frees every entry before the sentinel node and resets the count to zero (name inferred). */
    void Clear() {
        UnkAttackListNode_800535A4 *node = field_0x8;
        while (node != field_0xC) {
            UnkAttackListNode_800535A4 *next = node->m_next;
            if (!node->m_allocated) {
                field_0x0->Free(node);
            } else {
                delete node;
            }
            node = next;
        }
        field_0xC->m_prev = 0;
        field_0x8 = field_0xC;
        field_0x4 = 0;
    }
    /* Stores the next free node or a heap allocation in *out (name inferred). The caller
     * must supply a writable pointer and the allocation must succeed. */
    inline void AllocateNode(UnkAttackListNode_800535A4 **out);
    /* Returns the first list node (field_0x8; name inferred). */
    UnkAttackListNode_800535A4 *Begin() {
        return field_0x8;
    }
    /* Returns the sentinel end node (field_0xC; name inferred). */
    UnkAttackListNode_800535A4 *End() {
        return field_0xC;
    }

    /* Inserts the attack at the front of the list (behaviour inferred). */
    inline void
    fn_80053340(boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack);

    /* 0x0 */ UnkNodePool_8005A91C *field_0x0; /* the pool fn_8005A91C returns */
    /* 0x4 */ int field_0x4;                   /* zeroed whenever the list is emptied */
    /* 0x8 */ UnkAttackListNode_800535A4 *field_0x8;
    /* 0xC */ UnkAttackListNode_800535A4 *field_0xC; /* the node the destructor's walk stops at */
};
CHECK_SIZEOF(UnkAttackList_8005A8C0, 0x10);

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

#endif
