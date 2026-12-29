/* The list of collision results with the pool of the results and the pool of the lists (USA
 * (GUPE8P) 0x800268B0 to 0x800273E4, end excluded). The file's name is inferred from the class. */
#include "Game/CollisionResultPool.h"

#include "Game/AllocateMemory.h"
#ifndef SHADOW_MATCHING
#include <new>
#endif

using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;
using SonicteamUSA::System::Collision::CollisionResultListPool;
using SonicteamUSA::System::Collision::CollisionResultPool;

/* Matching workaround: automatic inlining is off for this function. The original calls it in the
 * list's operator delete (USA (GUPE8P) 0x800270A8), where the compiler would expand it, and has it
 * at the very end of the file (0x800273B8). Both are what this compiler does with a function that a
 * class template defines outside the class without inline, but the pools of CollisionDetail and
 * RangeTriangle have the same function expanded. Revisit if the pool's class is identified. */
#pragma auto_inline off
void CollisionResultListPool::Free(CollisionResultList *block) {
    m_free->m_poolPrev = block;
    block->m_poolNext = m_free;
    block->m_poolPrev = 0;
    m_free = block;
    m_used--;
}
#pragma auto_inline reset

CollisionResultIterator &CollisionResultIterator::operator++() {
    m_node = m_node != 0 ? m_node->m_next : 0;
    return *this;
}

CollisionResultIterator CollisionResultIterator::operator++(int) {
    CollisionResultIterator previous = *this;
    m_node = m_node != 0 ? m_node->m_next : 0;
    return previous;
}

CollisionResult *CollisionResultList::GetFirst() {
    if (m_first->IsEndMarker()) {
        return 0;
    }
    return m_first;
}

CollisionResultPool::CollisionResultPool(int count) {
    if ((m_blocks = new CollisionResult[count]) == 0) {
        while (true) {
        }
    }
    m_count = count;
    m_used = 0;
    m_free = m_blocks;

    CollisionResult *node = m_free;
    for (int i = 0; i < count; i++, node++) {
        node->m_target.reset();
        //! @bug The array bypasses CollisionResult::operator new. The original never
        //! sets the flags or range of a node that stays free, even though delete[] runs
        //! the destructor on every slot, including the last one that Take reserves.
        /* Matching workaround: the portable build initialises free nodes here and in
         * the default constructor, and reconstructs them in Free. These stores are
         * absent from the original. Revisit if an earlier initialisation is found. */
#ifndef SHADOW_MATCHING
        node->m_flags = 0;
#endif
        if (i == 0) {
            node->m_prev = 0;
        } else {
            node->m_prev = node - 1;
        }
        if (i == count - 1) {
            node->m_next = 0;
        } else {
            node->m_next = node + 1;
        }
    }
}

CollisionResultPool::~CollisionResultPool() {
    if (m_blocks != 0) {
        delete[] m_blocks;
        m_blocks = 0;
    }
}

/* Keep one free node so that Free can always link through the head. */
CollisionResult *CollisionResultPool::Take() {
    CollisionResult *node = m_free;
    if (m_used == m_count - 1) {
        return 0;
    }
    node->m_target.reset();
    node->m_next->m_prev = 0;
    m_used++;
    m_free = node->m_next;
    node->m_next = 0;
    return node;
}

void CollisionResultPool::Free(CollisionResult *node) {
#ifndef SHADOW_MATCHING
    /* The destructor has finished with any owned detail and the weak reference. Give the free slot
     * a live, empty node for the next Take or the final delete[]. */
    node = ::new (node) CollisionResult;
    node->m_flags = 0;
#endif
    m_free->m_prev = node;
    node->m_next = m_free;
    node->m_prev = 0;
    node->m_flags &= ~CollisionResult::END_MARKER;
    m_free = node;
    m_used--;
}

CollisionResultList::CollisionResultList() {
    m_pool = CollisionResultPoolSingleton::Instance();
    CollisionResult *node = new CollisionResult;
    node->m_flags |= CollisionResult::END_MARKER;
    m_first = m_end = node;
    m_count = 0;
}

void CollisionResultList::operator delete(void *pointer) {
    CollisionResultList *block = static_cast<CollisionResultList *>(pointer);
    if (block != 0) {
        if (block->m_poolPrev != 0) {
            block->m_poolPrev->m_poolNext = block->m_poolNext;
        }
        if (block->m_poolNext != 0) {
            block->m_poolNext->m_poolPrev = block->m_poolPrev;
        }
        if (!block->m_poolHeap) {
            CollisionResultListPoolSingleton::Instance()->Free(block);
        } else {
            FreeMemory(block);
        }
    }
}

CollisionResultList::~CollisionResultList() {
    Clear();
    /* Only the end marker is left. */
    delete m_first;
    m_first = m_end = 0;
}

void CollisionResultList::InsertBySortKey(CollisionResult *node) {
    CollisionResultIterator it;
    for (it = Begin(); it != End(); it++) {
        if (it.m_node->GetDetail() == 0 ||
            node->GetDetail()->m_sortKey <= it.m_node->GetDetail()->m_sortKey) {
            Insert(it, node);
            return;
        }
    }
    Insert(it, node);
}

void CollisionResultList::InsertByDistance(CollisionResult *node) {
    CollisionResultIterator it;
    for (it = Begin(); it != End(); it++) {
        if (it.m_node->GetDetail() == 0 ||
            node->GetDetail()->m_info.m_distance <= it.m_node->GetDetail()->m_info.m_distance) {
            Insert(it, node);
            return;
        }
    }
    Insert(it, node);
}

void CollisionResultList::InsertNearest(CollisionResult *node) {
    CollisionResultIterator it;
    for (it = Begin(); it != End(); it++) {
        if (node->GetDetail()->m_sortKey <= it.m_node->GetDetail()->m_sortKey) {
            Insert(it, node);
            break;
        }
    }
    if (it == End()) {
        Insert(it, node);
    } else {
        /* Start at the displaced node. Advance before deleting so the next link
         * still belongs to the result list when we read it. */
        CollisionResultIterator current;
        while (it != End()) {
            current = it;
            it++;
            if (node->GetDetail()->m_sortKey + 0.001f < current.m_node->GetDetail()->m_sortKey) {
                Erase(current);
            }
        }
    }
}

void CollisionResultList::PushFront(CollisionResult *node) {
    node->m_prev = 0;
    node->m_next = m_first;
    //! @bug On a nonempty list this makes the old head's successor point back to the
    //! new head. Unlinking that successor can then skip the old head. The three calls
    //! in CollisionManager.cpp use fresh lists, but the call at 0x800C539C can reuse one.
    if (m_first->m_next != 0) {
        m_first->m_next->m_prev = node;
    }
    m_first->m_prev = node;
    m_first = node;
    m_count++;
}

void CollisionResultList::PushBack(CollisionResult *node) {
    node->m_prev = m_end->m_prev;
    node->m_next = m_end;
    if (m_end->m_prev != 0) {
        m_end->m_prev->m_next = node;
    }
    m_end->m_prev = node;
    if (m_count == 0) {
        m_first = node;
    }
    m_count++;
}

/* The end marker is a node too, so inserting before it appends to the list. */
void CollisionResultList::Insert(const CollisionResultIterator &it, CollisionResult *node) {
    CollisionResult *at = it.m_node;
    if (at != 0) {
        node->m_prev = at->m_prev;
        node->m_next = at;
        if (at->m_prev != 0) {
            at->m_prev->m_next = node;
        } else {
            m_first = node;
        }
        at->m_prev = node;
        m_count++;
    }
}

void CollisionResultList::Erase(const CollisionResultIterator &iterator) {
    CollisionResult *node = *iterator;
    if (node != 0) {
        if (node->m_prev == 0) {
            m_first = node->m_next;
        }
        if (node->m_next == 0) {
            m_end = node->m_prev;
        }
        delete node;
        m_count--;
    }
}

void CollisionResultList::Clear() {
    CollisionResult *node = m_first;
    while (node != m_end) {
        CollisionResult *next = node->m_next;
        delete node;
        node = next;
    }
    if (m_end != 0) {
        m_end->m_prev = 0;
    }
    m_first = m_end;
    m_count = 0;
}

/* The accessor passes 0x20. The array length is fixed even though count controls the
 * loop. Each list constructor made an end marker. Free it before pooling the block. */
CollisionResultListPool::CollisionResultListPool(int count) {
    if ((m_blocks = new CollisionResultList[0x20]) == 0) {
        while (true) {
        }
    }
    m_count = count;
    m_used = 0;
    m_free = m_blocks;
    CollisionResultList *block = m_free;
    for (int i = 0; i < count; i++, block++) {
        if (i == 0) {
            block->m_poolPrev = 0;
        } else {
            block->m_poolPrev = block - 1;
        }
        if (i == count - 1) {
            block->m_poolNext = 0;
        } else {
            block->m_poolNext = block + 1;
        }
        delete block->m_first;
        block->m_first = block->m_end = 0;
    }
}

CollisionResultListPool::~CollisionResultListPool() {
    if (m_blocks != 0) {
        delete[] m_blocks;
        m_blocks = 0;
    }
}

void CollisionResultListPool::Take(CollisionResultList **out) {
    CollisionResultList *block = m_free;
    if (m_used == m_count - 1) {
        *out = 0;
    } else {
        block->m_poolNext->m_poolPrev = 0;
        m_used++;
        m_free = block->m_poolNext;
        block->m_poolNext = 0;
        *out = block;
    }
}
