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

/* Shared pool of 0x200 UnkAttackListNode_800535A4 nodes (placeholder name; constructor at USA
 * (GUPE8P) 0x80050A7C, destructor at 0x8005097C). */
class UnkNodePool_8005A91C {
  public:
    UnkNodePool_8005A91C(s32 capacity = 0x200);
    ~UnkNodePool_8005A91C();

    /* Returns a pooled node to the head of the free list and resets its weak_ptr (name inferred;
     * unchecked contract: assumes m_free is non-null, i.e. at least one free node remains). */
    void Free(UnkAttackListNode_800535A4 *node) {
        m_free->m_prev = node;
        node->m_next = m_free;
        node->m_prev = 0;
        m_free = node;
        node->m_value.reset();
        m_used--;
    }

    /* 0x0 */ UnkAttackListNode_800535A4 *m_nodes;
    /* 0x4 */ UnkAttackListNode_800535A4 *m_free;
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
