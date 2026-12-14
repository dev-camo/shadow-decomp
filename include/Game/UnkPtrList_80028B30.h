#ifndef GAME_UNKPTRLIST_80028B30_H
#define GAME_UNKPTRLIST_80028B30_H

#include "Game/Singleton.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* A doubly linked list of shared pointers whose nodes come from one shared pool (placeholder
 * names; the original names are unknown). The objects of the boss tasks BossCharaColli, BossCtrl
 * and BossTarget keep their elements in such lists, and each of their files has its own
 * out-of-line copies of the inline members below. Member names and the meanings in the comments are inferred from that
 * code. */

/* A node: the element, a copy of its pointer, the neighbouring nodes and whether the node was
 * allocated on the heap rather than taken from the pool. */
template <class T> struct UnkPtrListNode_80028B30 {
    UnkPtrListNode_80028B30() : m_ptr(0), m_prev(0), m_next(0), m_allocated(false) {}

    /* Returns a copy of the element. */
    boost::shared_ptr<T> GetValue() const {
        return m_value;
    }

    /* 0x00 */ boost::shared_ptr<T> m_value;
    /* 0x08 */ T *m_ptr;
    /* 0x0C */ UnkPtrListNode_80028B30 *m_prev;
    /* 0x10 */ UnkPtrListNode_80028B30 *m_next;
    /* 0x14 */ bool m_allocated;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: a memberwise copy would take over the links of a node that a list or the pool
     * still holds. Declared and not defined. */
    UnkPtrListNode_80028B30(const UnkPtrListNode_80028B30 &);
    UnkPtrListNode_80028B30 &operator=(const UnkPtrListNode_80028B30 &);
};

/* The element type of the pool's own nodes is not known; the pool's constructor (USA (GUPE8P)
 * 0x8004E920) and destructor (0x8004E870) live in Game/UnkPtrListPool_80028B30.cpp. */
class UnkPoolElement_80028B30;
typedef UnkPtrListNode_80028B30<UnkPoolElement_80028B30> UnkPoolNode_80028B30;
CHECK_SIZEOF(UnkPoolNode_80028B30, 0x18);

/* The pool that UnkPtrListPoolSingleton_80028B30::Instance() returns: an array of 0x200 nodes (the
 * constructor links them into the free list), the first free node, the number of nodes and the
 * number in use. Every
 * list takes its nodes from it, whatever its element type, so a list's nodes are pool nodes viewed
 * with the list's element type: the layout does not depend on it. */
struct UnkPtrListPool_80028B30 {
    /* Allocates an array of capacity nodes and links them into the free list (USA (GUPE8P)
     * 0x8004E920). Contract: requires capacity >= 1; hangs in an infinite loop if allocation
     * fails. The default argument is inferred: the singleton's creating function constructs its
     * static pool with 0x200 nodes, and a function-local static object takes no arguments. */
    UnkPtrListPool_80028B30(s32 capacity = 0x200);
    /* Destroys the node array (USA (GUPE8P) 0x8004E870). */
    ~UnkPtrListPool_80028B30();

    /* Releases the node's element, puts the node back at the head of the free list, resets its
     * pointer again as a pool node and counts it as free. The second reset is
     * shared_ptr<UnkPoolElement_80028B30>::reset (USA (GUPE8P) 0x80028A1C), whose out-of-line
     * copy the linker keeps from Game/EffectManagerUSA.cpp. */
    template <class T> void Free(UnkPtrListNode_80028B30<T> *node) {
        UnkPoolNode_80028B30 *poolNode = reinterpret_cast<UnkPoolNode_80028B30 *>(node);

        node->m_value.reset();
        m_free->m_prev = poolNode;
        poolNode->m_next = m_free;
        poolNode->m_prev = 0;
        m_free = poolNode;
        m_free->m_value.reset();
        m_used--;
    }

    /* 0x0 */ UnkPoolNode_80028B30 *m_nodes;
    /* 0x4 */ UnkPoolNode_80028B30 *m_free;
    /* 0x8 */ s32 m_capacity;
    /* 0xC */ s32 m_used;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the singleton creates the only pool, and a memberwise copy would share its node
     * array and free list. Declared and not defined. */
    UnkPtrListPool_80028B30(const UnkPtrListPool_80028B30 &);
    UnkPtrListPool_80028B30 &operator=(const UnkPtrListPool_80028B30 &);
};
CHECK_SIZEOF(UnkPtrListPool_80028B30, 0x10);

/* The accessor constructs the pool on the first call. It and its creating function are expanded
 * into one out-of-line copy (USA (GUPE8P) 0x80028B30), as for the other classes with out-of-line
 * constructors in Game/Singleton.h; that the pool uses these templates is inferred from that
 * code. */
typedef Sonicteam::System::Singleton<UnkPtrListPool_80028B30,
                                     Sonicteam::System::CreateStatic<UnkPtrListPool_80028B30> >
    UnkPtrListPoolSingleton_80028B30;

/* An iterator over the nodes of a list. */
template <class T> struct UnkPtrListIterator_80028B30 {
    UnkPtrListIterator_80028B30() : m_node(0) {}
    UnkPtrListIterator_80028B30(UnkPtrListNode_80028B30<T> *node) : m_node(node) {}

    /* Moves to the next node and returns the previous position. */
    UnkPtrListIterator_80028B30 operator++(int) {
        UnkPtrListIterator_80028B30 previous(*this);

        m_node = m_node != 0 ? m_node->m_next : 0;
        return previous;
    }
    boost::shared_ptr<T> operator*() const {
        return m_node->GetValue();
    }
    /* Matching workaround: an inline comparison with a node pointer, whose name and form are
     * inferred. The original calls an out-of-line copy of the list's End where the loops of the
     * BossTarget, BossCharaColli and BossCtrl objects compare their iterators with the end node
     * (USA (GUPE8P) 0x8017AF60, 0x801790F0, 0x80179C80). With this comparison as the loop
     * condition End stays a call; written as a plain comparison of the node pointers, End is
     * expanded there (measured: the update of BossTarget's object, 0x8017ADCC, is 0x1B4 bytes
     * against 0x1B8, with no copy of End). Revisit when the original list header is found. */
    bool operator!=(const UnkPtrListNode_80028B30<T> *node) const {
        return m_node != node;
    }

    /* 0x0 */ UnkPtrListNode_80028B30<T> *m_node;
};
CHECK_SIZEOF(UnkPtrListIterator_80028B30<UnkPoolElement_80028B30>, 0x4);

/* The list: the pool, the number of elements, the first node and the end node, an empty node that
 * follows the last element. */
template <class T> class UnkPtrList_80028B30 {
  public:
    typedef UnkPtrListNode_80028B30<T> Node;
    typedef UnkPtrListIterator_80028B30<T> Iterator;

    UnkPtrList_80028B30() {
        Node *node;

        m_pool = UnkPtrListPoolSingleton_80028B30::Instance();
        AllocateNode(node);
        node->m_value.reset();
        node->m_ptr = 0;
        m_first = m_end = node;
        m_count = 0;
    }
    ~UnkPtrList_80028B30() {
        Clear();
        if (!m_first->m_allocated) {
            m_pool->Free(m_first);
        } else {
            delete m_first;
        }
    }

    /* Size returns the count signed: the destructor of BossTarget's object tests Size() > 0 with
     * a signed compare (USA (GUPE8P) 0x8017B030). The member is unsigned (inferred): PushBack's
     * test for zero has the same result for either signedness, but the compiler picks the compare
     * from the operand type, and the original has cmplwi there (0x8017B354 in BossTarget's copy);
     * declared s32 the member gives cmpwi (measured), as the s32 equality in AllocateNode gives
     * cmpw (0x8017B3AC). */
    s32 Size() const {
        return m_count;
    }
    Node *Begin() {
        return m_first;
    }
    /* The end node: the empty sentinel after the last element, not an element itself. */
    Node *End() {
        return m_end;
    }

    /* Adds value before the end node. */
    void PushBack(boost::shared_ptr<T> value) {
        Node *node;

        AllocateNode(node);
        node->m_prev = m_end->m_prev;
        node->m_next = m_end;
        node->m_value = value;
        node->m_ptr = value.get();
        if (m_end->m_prev != 0) {
            m_end->m_prev->m_next = node;
        }
        m_end->m_prev = node;
        if (m_count == 0) {
            m_first = node;
        }
        m_count++;
    }

    /* Removes the element at it. it must be at a live element or null (EraseNode does nothing for
     * a null node). The end node is not an element: passed here, EraseNode would free the sentinel
     * and leave m_end at the last element. */
    void Erase(Iterator it) {
        EraseNode(it.m_node);
    }

    /* Releases every element and returns its node to the pool, or deletes it when it came from the
     * heap. */
    void Clear() {
        Node *node = m_first;

        while (node != m_end) {
            Node *next = node->m_next;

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

  private:
    /* Unlinks the node and returns it to the pool, or deletes it when it came from the heap; does
     * nothing for a null node. */
    void EraseNode(Node *node) {
        if (node != 0) {
            if (node->m_prev != 0) {
                node->m_prev->m_next = node->m_next;
            } else {
                m_first = node->m_next;
            }
            if (node->m_next != 0) {
                node->m_next->m_prev = node->m_prev;
            } else {
                m_end = node->m_prev;
            }
            if (!node->m_allocated) {
                m_pool->Free(node);
            } else {
                delete node;
            }
            m_count--;
        }
    }

    /* Takes the first free node of the pool, or a node from the heap when only one free node is
     * left (the pool keeps that one). The heap path assumes the allocation succeeds: when operator
     * new returns null the node is not constructed, but the allocated flag is still stored through
     * the null result (USA (GUPE8P) 0x8017B3F4 skips the constructor, 0x8017B408 stores the flag
     * in BossTarget's copy). */
    void AllocateNode(Node *&node) {
        Node *result;
        UnkPtrListPool_80028B30 *pool = m_pool;

        result = reinterpret_cast<Node *>(pool->m_free);
        if (pool->m_used == pool->m_capacity - 1) {
            result = 0;
        } else {
            result->m_next->m_prev = 0;
            pool->m_used++;
            pool->m_free = reinterpret_cast<UnkPoolNode_80028B30 *>(result->m_next);
            result->m_next = 0;
        }

        if (result == 0) {
            result = new Node;
            result->m_allocated = true;
        }
        node = result;
    }

    /* 0x0 */ UnkPtrListPool_80028B30 *m_pool;
    /* 0x4 */ u32 m_count;
    /* 0x8 */ Node *m_first;
    /* 0xC */ Node *m_end;

    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the list owns its nodes and the destructor releases them. Declared and not
     * defined. */
    UnkPtrList_80028B30(const UnkPtrList_80028B30 &);
    UnkPtrList_80028B30 &operator=(const UnkPtrList_80028B30 &);
};
CHECK_SIZEOF(UnkPtrList_80028B30<UnkPoolElement_80028B30>, 0x10);

#endif
