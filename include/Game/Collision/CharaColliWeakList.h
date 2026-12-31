#ifndef GAME_COLLISION_CHARACOLLIWEAKLIST_H
#define GAME_COLLISION_CHARACOLLIWEAKLIST_H

#include "Game/Collision/CharaColliBase.h"
#include "Game/System/WeakListPool.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* A node of CharaColliWeakList (name inferred): the layout of AttackWeakListNode with a weak
 * pointer to a collision object (constructor at USA (GUPE8P) 0x800C4D5C). */
class CharaColliWeakListNode {
  public:
    CharaColliWeakListNode() : m_ptr(0), m_prev(0), m_next(0), m_allocated(false) {}

    /* Returns a copy of m_value (name inferred). */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> GetValue() const {
        return m_value;
    }

    /* The PS2 release (SLUS-21261) keeps copies of these three: 0x36D910, 0x36E230 and 0x36E0C0
     * (names inferred). */
    CharaColliWeakListNode *GetNext() const {
        return m_next;
    }
    bool IsAllocated() const {
        return m_allocated;
    }
    void SetAllocated() {
        m_allocated = true;
    }

    /* 0x00 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_value;
    /* 0x08 */ SonicteamUSA::System::CharaColli::CharaColliBase *m_ptr;
    /* 0x0C */ CharaColliWeakListNode *m_prev;
    /* 0x10 */ CharaColliWeakListNode *m_next;
    /* 0x14 */ bool m_allocated;
};
CHECK_SIZEOF(CharaColliWeakListNode, 0x18);

/* Iterator over CharaColliWeakList nodes (name inferred; the same members as
 * AttackWeakListIterator, out-of-line copies at USA (GUPE8P) 0x800C4658..0x800C46CC). */
class CharaColliWeakListIterator {
  public:
    CharaColliWeakListIterator() : m_node(0) {}
    CharaColliWeakListIterator(CharaColliWeakListNode *node) : m_node(node) {}
    /* Matching workaround: written out, which is inferred. CharaColliManager::Remove of the PS2
     * release (SLUS-21261) stores the node that it has just compared (0x36D9F4); the assignment
     * that the compiler makes loads it again. Revisit when a release with a copy turns up. */
    CharaColliWeakListIterator &operator=(const CharaColliWeakListIterator &other) {
        m_node = other.m_node;
        return *this;
    }

    /* Advances to m_node->m_next and returns the previous iterator (name inferred). */
    CharaColliWeakListIterator operator++(int) {
        CharaColliWeakListIterator prev = *this;
        m_node = m_node ? m_node->GetNext() : 0;
        return prev;
    }
    /* Returns a copy of m_node->m_value (name inferred). */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> operator*() const {
        return m_node->GetValue();
    }
    /* Compares the wrapped node pointer (name inferred). */
    bool operator!=(CharaColliWeakListNode *other) const {
        return m_node != other;
    }
    bool operator==(CharaColliWeakListNode *other) const {
        return m_node == other;
    }

    /* 0x0 */ CharaColliWeakListNode *m_node;
};
CHECK_SIZEOF(CharaColliWeakListIterator, 0x4);

/* The collision objects of one group of the CharaColliManager: a list of weak pointers that takes
 * its nodes from the attack list's pool (name inferred). Its code is AttackWeakList's with this
 * element type, member for member and of the same sizes (constructor 0x800C7768, destructor
 * 0x800C77C4, Clear 0x800C7834, AllocateNode 0x800C4CBC). It is written as a class of its own
 * because the attack list cannot be a template: every file that includes the attack list reserves
 * the pool's statics, which the compiler does only for a non-template inline constructor (made a
 * template, the original executable's .bss comes out 0x60 bytes short). This header is included
 * only by the file of the manager. */
class CharaColliWeakList {
  public:
    CharaColliWeakList() {
        CharaColliWeakListNode *node;
        m_pool = WeakListPoolSingleton::Instance();
        AllocateNode(&node);
        node->m_ptr = 0;
        m_first = m_end = node;
        m_count = 0;
    }
    ~CharaColliWeakList() {
        Clear();
        if (!m_first->IsAllocated()) {
            m_pool->Free(m_first);
        } else {
            delete m_first;
        }
    }

    /* Frees every node before the end node and resets the count to zero (name inferred). */
    void Clear() {
        CharaColliWeakListNode *node = m_first;
        while (node != m_end) {
            CharaColliWeakListNode *next = node->m_next;
            if (!node->IsAllocated()) {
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

    /* Returns the first node (name inferred). */
    CharaColliWeakListNode *Begin() {
        return m_first;
    }
    /* Returns the end node (name inferred). */
    CharaColliWeakListNode *End() {
        return m_end;
    }

    /* Unlinks node, returns it to the pool or deletes it and decrements the count; a null node is
     * ignored (name inferred; out-of-line copy at USA (GUPE8P) 0x800C4A48). */
    void Erase(CharaColliWeakListNode *node) {
        if (node) {
            if (node->m_prev) {
                node->m_prev->m_next = node->m_next;
            } else {
                m_first = node->m_next;
            }
            if (node->m_next) {
                node->m_next->m_prev = node->m_prev;
            } else {
                m_end = node->m_prev;
            }
            if (!node->IsAllocated()) {
                m_pool->Free(node);
            } else {
                delete node;
            }
            m_count--;
        }
    }
    /* The same for the iterator's node (name inferred; copy at USA (GUPE8P) 0x800C4A24). */
    void Erase(const CharaColliWeakListIterator &it) {
        Erase(it.m_node);
    }

    /* Inserts collision at the front of the list, with a copy of its pointer while it is alive
     * (name inferred; out-of-line copy at USA (GUPE8P) 0x800C4BE4). */
    void PushFront(boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> collision) {
        CharaColliWeakListNode *node;
        AllocateNode(&node);
        node->m_prev = 0;
        node->m_value = collision;
        if (collision.lock()) {
            node->m_ptr = collision.lock().get();
        } else {
            node->m_ptr = 0;
        }
        node->m_next = m_first;
        m_first->m_prev = node;
        m_first = node;
        m_count++;
    }

    /* Stores the next free node or a heap allocation in *out (name inferred). The allocation must
     * succeed. */
    void AllocateNode(CharaColliWeakListNode **out) {
        CharaColliWeakListNode *node = 0;
        m_pool->Take(&node);
        if (!node) {
            node = new CharaColliWeakListNode();
            node->SetAllocated();
        }
        *out = node;
    }

    /* 0x0 */ WeakListPool *m_pool;
    /* 0x4 */ int m_count;
    /* 0x8 */ CharaColliWeakListNode *m_first;
    /* 0xC */ CharaColliWeakListNode *m_end; /* the empty node behind the last one */
};
CHECK_SIZEOF(CharaColliWeakList, 0x10);

#endif
