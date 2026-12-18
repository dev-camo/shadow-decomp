#ifndef GAME_UNKWORLDENTRY_800C7768_H
#define GAME_UNKWORLDENTRY_800C7768_H

#include "Game/CharaColliBase.h"
#include "Game/UnkNodePool_8005A91C.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* A node of UnkWorldEntry_800C7768 (placeholder name): the layout of UnkAttackListNode_800535A4
 * with a weak pointer to a collision object (constructor at USA (GUPE8P) 0x800C4D5C). */
class UnkWorldEntryNode_800C4D5C {
  public:
    UnkWorldEntryNode_800C4D5C() : m_ptr(0), m_prev(0), m_next(0), m_allocated(false) {}

    /* Returns a copy of m_value (name inferred). */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> GetValue() const {
        return m_value;
    }

    /* 0x00 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_value;
    /* 0x08 */ SonicteamUSA::System::CharaColli::CharaColliBase *m_ptr;
    /* 0x0C */ UnkWorldEntryNode_800C4D5C *m_prev;
    /* 0x10 */ UnkWorldEntryNode_800C4D5C *m_next;
    /* 0x14 */ bool m_allocated;
};
CHECK_SIZEOF(UnkWorldEntryNode_800C4D5C, 0x18);

/* Iterator over UnkWorldEntry_800C7768 nodes (placeholder name; the same members as
 * UnkAttackListIterator_80054D4C, out-of-line copies at USA (GUPE8P) 0x800C4658..0x800C46CC). */
class UnkWorldEntryIterator_800C4658 {
  public:
    UnkWorldEntryIterator_800C4658() : m_node(0) {}
    UnkWorldEntryIterator_800C4658(UnkWorldEntryNode_800C4D5C *node) : m_node(node) {}

    /* Advances to m_node->m_next and returns the previous iterator (name inferred). */
    UnkWorldEntryIterator_800C4658 operator++(int) {
        UnkWorldEntryIterator_800C4658 prev = *this;
        m_node = m_node != 0 ? m_node->m_next : 0;
        return prev;
    }
    /* Returns a copy of m_node->m_value (name inferred). */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> operator*() const {
        return m_node->GetValue();
    }
    /* Compares the wrapped node pointer (name inferred). */
    bool operator!=(UnkWorldEntryNode_800C4D5C *other) const {
        return m_node != other;
    }
    bool operator==(UnkWorldEntryNode_800C4D5C *other) const {
        return m_node == other;
    }

    /* 0x0 */ UnkWorldEntryNode_800C4D5C *m_node;
};
CHECK_SIZEOF(UnkWorldEntryIterator_800C4658, 0x4);

inline void UnkNodePool_8005A91C::Free(UnkWorldEntryNode_800C4D5C *node) {
    UnkPoolNode_80050B4C *poolNode = reinterpret_cast<UnkPoolNode_80050B4C *>(node);
    m_free->m_prev = poolNode;
    poolNode->m_next = m_free;
    poolNode->m_prev = 0;
    m_free = poolNode;
    node->m_value.reset();
    m_used--;
}

/* One entry of the collision world (placeholder name): a list of weak pointers to collision
 * objects that takes its nodes from the attack list's pool. Its code is UnkAttackList_8005A8C0's
 * with this element type, member for member and of the same sizes (constructor 0x800C7768,
 * destructor 0x800C77C4, Clear 0x800C7834, AllocateNode 0x800C4CBC). It is written as a class of
 * its own because the attack list cannot be a template: every file that includes the attack list
 * reserves the pool's statics, which the compiler does only for a non-template inline constructor
 * (made a template, the original executable's .bss comes out 0x60 bytes short). This header is
 * included only by the file that constructs the world. */
class UnkWorldEntry_800C7768 {
  public:
    UnkWorldEntry_800C7768() {
        UnkWorldEntryNode_800C4D5C *node;
        field_0x0 = UnkAttackListPoolSingleton::Instance();
        AllocateNode(&node);
        node->m_ptr = 0;
        field_0x8 = field_0xC = node;
        field_0x4 = 0;
    }
    ~UnkWorldEntry_800C7768() {
        Clear();
        if (!field_0x8->m_allocated) {
            field_0x0->Free(field_0x8);
        } else {
            delete field_0x8;
        }
    }

    /* Frees every entry before the sentinel node and resets the count to zero (name inferred). */
    void Clear() {
        UnkWorldEntryNode_800C4D5C *node = field_0x8;
        while (node != field_0xC) {
            UnkWorldEntryNode_800C4D5C *next = node->m_next;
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

    /* Returns the first list node (field_0x8; name inferred). */
    UnkWorldEntryNode_800C4D5C *Begin() {
        return field_0x8;
    }
    /* Returns the sentinel end node (field_0xC; name inferred). */
    UnkWorldEntryNode_800C4D5C *End() {
        return field_0xC;
    }

    /* Unlinks node, returns it to the pool or deletes it and decrements the count; a null node is
     * ignored (name inferred; out-of-line copy at USA (GUPE8P) 0x800C4A48). */
    void Erase(UnkWorldEntryNode_800C4D5C *node) {
        if (node == 0) {
            return;
        }
        if (node->m_prev != 0) {
            node->m_prev->m_next = node->m_next;
        } else {
            field_0x8 = node->m_next;
        }
        if (node->m_next != 0) {
            node->m_next->m_prev = node->m_prev;
        } else {
            field_0xC = node->m_prev;
        }
        if (!node->m_allocated) {
            field_0x0->Free(node);
        } else {
            delete node;
        }
        field_0x4--;
    }
    /* The same for the iterator's node (name inferred; copy at USA (GUPE8P) 0x800C4A24). */
    void Erase(const UnkWorldEntryIterator_800C4658 &it) {
        Erase(it.m_node);
    }

    /* Inserts probe at the front of the list, with a copy of its pointer while it is alive (name
     * inferred; out-of-line copy at USA (GUPE8P) 0x800C4BE4). */
    void PushFront(boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe) {
        UnkWorldEntryNode_800C4D5C *node;
        AllocateNode(&node);
        node->m_prev = 0;
        node->m_value = probe;
        if (probe.lock().get() != 0) {
            node->m_ptr = probe.lock().get();
        } else {
            node->m_ptr = 0;
        }
        node->m_next = field_0x8;
        field_0x8->m_prev = node;
        field_0x8 = node;
        field_0x4++;
    }

    /* Stores the next free node or a heap allocation in *out (name inferred). The allocation
     * must succeed. */
    void AllocateNode(UnkWorldEntryNode_800C4D5C **out) {
        UnkWorldEntryNode_800C4D5C *node;
        UnkNodePool_8005A91C *pool = field_0x0;
        node = reinterpret_cast<UnkWorldEntryNode_800C4D5C *>(pool->m_free);
        if (pool->m_used == pool->m_capacity - 1) {
            node = 0;
        } else {
            node->m_next->m_prev = 0;
            pool->m_used++;
            pool->m_free = reinterpret_cast<UnkPoolNode_80050B4C *>(node->m_next);
            node->m_next = 0;
        }
        if (node == 0) {
            node = new UnkWorldEntryNode_800C4D5C();
            node->m_allocated = true;
        }
        *out = node;
    }

    /* 0x0 */ UnkNodePool_8005A91C *field_0x0;
    /* 0x4 */ int field_0x4;
    /* 0x8 */ UnkWorldEntryNode_800C4D5C *field_0x8;
    /* 0xC */ UnkWorldEntryNode_800C4D5C *field_0xC; /* the empty end node */
};
CHECK_SIZEOF(UnkWorldEntry_800C7768, 0x10);

#endif
