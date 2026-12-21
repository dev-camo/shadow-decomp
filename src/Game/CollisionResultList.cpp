/* Collision lists, their nodes and the hits they own (USA (GUPE8P) 0x80026430 to
 * 0x800273E4, end excluded). The filename and helper names are inferred. MWCC emits
 * the definitions in reverse order with deferred inlining. */
#include "Game/CollisionResultPool.h"

#include "Game/UnkFileManager_800371D8.h"
#ifndef SHADOW_MATCHING
#include <new>
#endif

using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;
using SonicteamUSA::System::Collision::UnkResultPool;
using SonicteamUSA::System::Collision::UnkResultPool_80027284;
using SonicteamUSA::System::Range::RangeBase;

void UnkResultListPool_80026964::Free(CollisionResultList *block) {
    m_free->m_poolPrev = block;
    block->m_poolNext = m_free;
    block->m_poolPrev = 0;
    m_free = block;
    m_used--;
}

void fn_80027398(UnkProbeIterator_80027374 *iterator) {
    iterator->node = iterator->node != 0 ? iterator->node->next : 0;
}

UnkProbeIterator_80027374 fn_80027374(UnkProbeIterator_80027374 *iterator, int arg1) {
    UnkProbeIterator_80027374 previous = *iterator;
    iterator->node = iterator->node != 0 ? iterator->node->next : 0;
    return previous;
}

CollisionResult *CollisionResultList::fn_8002735C() {
    if ((first->m_flags >> 1) & 1) {
        return 0;
    }
    return first;
}

UnkResultPool_80027284::UnkResultPool_80027284(int count) {
    if ((m_blocks = new CollisionResult[count]) == 0) {
        while (true) {
        }
    }
    m_count = count;
    m_used = 0;
    m_free = m_blocks;

    CollisionResult *node = m_free;
    for (int i = 0; i < count; i++, node++) {
        node->target.reset();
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
            node->prev = 0;
        } else {
            node->prev = node - 1;
        }
        if (i == count - 1) {
            node->next = 0;
        } else {
            node->next = node + 1;
        }
    }
}

UnkResultPool_80027284::~UnkResultPool_80027284() {
    if (m_blocks != 0) {
        delete[] m_blocks;
        m_blocks = 0;
    }
}

/* Keep one free node so that Free can always link through the head. */
CollisionResult *UnkResultPool_80027284::Take() {
    CollisionResult *node = m_free;
    if (m_used == m_count - 1) {
        return 0;
    }
    node->target.reset();
    node->next->prev = 0;
    m_used++;
    m_free = node->next;
    node->next = 0;
    return node;
}

void UnkResultPool_80027284::Free(CollisionResult *node) {
#ifndef SHADOW_MATCHING
    /* The destructor has finished with any owned hit and the weak reference.
     * Give the free slot a live, empty node for the next Take or the final delete[]. */
    node = ::new (node) CollisionResult;
    node->m_flags = 0;
#endif
    m_free->prev = node;
    node->next = m_free;
    node->prev = 0;
    node->m_flags &= ~CollisionResult::NON_OWNING;
    m_free = node;
    m_used--;
}

CollisionResult::CollisionResult() : field_0x10(0), hit(0) {
#ifndef SHADOW_MATCHING
    /* See the pool constructor. Leave the allocator's heap bit intact for end markers. */
    field_0xC = 0;
#endif
}

CollisionResultList::CollisionResultList() {
    m_pool = UnkResultPool::Instance();
    CollisionResult *node = new CollisionResult;
    node->m_flags |= CollisionResult::NON_OWNING;
    first = end = node;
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
            UnkResultListPool::Instance()->Free(block);
        } else {
            fn_80049B34(block);
        }
    }
}

/* fn_80026A40 clears the list and leaves its end marker in place. The destructor
 * at 0x80026FB4 repeats this loop inline before deleting the marker. */
static inline void ClearNodes(CollisionResultList *list) {
    CollisionResult *node = list->first;
    while (node != list->end) {
        CollisionResult *next = node->next;
        delete node;
        node = next;
    }
    if (list->end != 0) {
        list->end->prev = 0;
    }
    list->first = list->end;
    list->m_count = 0;
}

CollisionResultList::~CollisionResultList() {
    ClearNodes(this);
    delete first;
    first = end = 0;
}

/* Shared by the three ordered insertions and the iterator insertion at 0x80026B20.
 * The end marker is a node, so the same operation also appends to the list. */
static inline void InsertBefore(CollisionResultList *list, CollisionResult *at,
                                CollisionResult *node) {
    if (at != 0) {
        node->prev = at->prev;
        node->next = at;
        if (at->prev != 0) {
            at->prev->next = node;
        } else {
            list->first = node;
        }
        at->prev = node;
        list->m_count++;
    }
}

void CollisionResultList::fn_80026EA0(CollisionResult *node) {
    UnkProbeIterator_80027374 it;
    for (it = fn_8001EE04(); it != fn_8001EDEC(); fn_80027374(&it, 0)) {
        if (it.node->GetHit() == 0 || node->GetHit()->field_0x44 <= it.node->GetHit()->field_0x44) {
            InsertBefore(this, it.node, node);
            return;
        }
    }
    InsertBefore(this, it.node, node);
}

void CollisionResultList::fn_80026D8C(CollisionResult *node) {
    UnkProbeIterator_80027374 it;
    for (it = fn_8001EE04(); it != fn_8001EDEC(); fn_80027374(&it, 0)) {
        if (it.node->GetHit() == 0 ||
            node->GetHit()->field_0xC.field_0xC <= it.node->GetHit()->field_0xC.field_0xC) {
            InsertBefore(this, it.node, node);
            return;
        }
    }
    InsertBefore(this, it.node, node);
}

void CollisionResultList::fn_80026BF4(CollisionResult *node) {
    UnkProbeIterator_80027374 it;
    for (it = fn_8001EE04(); it != fn_8001EDEC(); fn_80027374(&it, 0)) {
        if (node->GetHit()->field_0x44 <= it.node->GetHit()->field_0x44) {
            InsertBefore(this, it.node, node);
            break;
        }
    }
    if (it == fn_8001EDEC()) {
        InsertBefore(this, it.node, node);
    } else {
        /* Start at the displaced node. Advance before deleting so the next link
         * still belongs to the result list when we read it. */
        UnkProbeIterator_80027374 current;
        while (it != fn_8001EDEC()) {
            current = it;
            fn_80027374(&it, 0);
            if (node->GetHit()->field_0x44 + 0.001f < current.node->GetHit()->field_0x44) {
                fn_80026AAC(current);
            }
        }
    }
}

void CollisionResultList::fn_80026BB4(CollisionResult *node) {
    node->prev = 0;
    node->next = first;
    //! @bug On a nonempty list this makes the old head's successor point back to the
    //! new head. Unlinking that successor can then skip the old head. The three calls
    //! in fn_8001E858.cpp use fresh lists, but the call at 0x800C539C can reuse one.
    if (first->next != 0) {
        first->next->prev = node;
    }
    first->prev = node;
    first = node;
    m_count++;
}

void CollisionResultList::fn_80026B64(CollisionResult *node) {
    node->prev = end->prev;
    node->next = end;
    if (end->prev != 0) {
        end->prev->next = node;
    }
    end->prev = node;
    if (m_count == 0) {
        first = node;
    }
    m_count++;
}

void CollisionResultList::fn_80026B20(const UnkProbeIterator_80027374 &it, CollisionResult *node) {
    CollisionResult *at = it.node;
    InsertBefore(this, at, node);
}

void CollisionResultList::fn_80026AAC(const UnkProbeIterator_80027374 &iterator) {
    CollisionResult *node = *iterator;
    if (node != 0) {
        if (node->prev == 0) {
            first = node->next;
        }
        if (node->next == 0) {
            end = node->prev;
        }
        delete node;
        m_count--;
    }
}

void fn_80026A40(CollisionResultList *hits) {
    ClearNodes(hits);
}

/* The accessor passes 0x20. The array length is fixed even though count controls the
 * loop. Each list constructor made an end marker. Free it before pooling the block. */
UnkResultListPool_80026964::UnkResultListPool_80026964(int count) {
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
        delete block->first;
        block->first = block->end = 0;
    }
}

UnkResultListPool_80026964::~UnkResultListPool_80026964() {
    if (m_blocks != 0) {
        delete[] m_blocks;
        m_blocks = 0;
    }
}

void UnkResultListPool_80026964::fn_800268B0(CollisionResultList **out) {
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

UnkProbeHit_8001E9BC::UnkProbeHit_8001E9BC(RangeBase *range, const UnkProbeHitPart_8001E9E8 &info)
    : field_0xC(info), field_0x44(info.field_0xC) {}

UnkProbeHit_8001E9BC::UnkProbeHit_8001E9BC(RangeBase *range, const UnkProbeHitPart_8001E9E8 &info,
                                           float value)
    : field_0xC(info), field_0x44(value) {}

void UnkProbeHit_8001E9BC::operator delete(void *pointer) {
    UnkProbeHit_8001E9BC *block = static_cast<UnkProbeHit_8001E9BC *>(pointer);
    if (block != 0) {
        if (block->m_poolPrev != 0) {
            block->m_poolPrev->m_poolNext = block->m_poolNext;
        }
        if (block->m_poolNext != 0) {
            block->m_poolNext->m_poolPrev = block->m_poolPrev;
        }
        if (!block->m_poolHeap) {
            UnkPool_8001FD6C<UnkProbeHit_8001E9BC> *pool = UnkProbeHitPool::Instance();
            pool->m_free->m_poolPrev = block;
            block->m_poolNext = pool->m_free;
            block->m_poolPrev = 0;
            pool->m_free = block;
            pool->m_used--;
        } else {
            fn_80049B34(block);
        }
    }
}

UnkProbeHit_8001E9BC::~UnkProbeHit_8001E9BC() {}

Fn8040Vector3 *fn_800266D4(UnkProbeHit_8001E9BC *hit) {
    return &hit->field_0xC.field_0x14;
}

CollisionResult::~CollisionResult() {
    /* Recheck ownership after deleting the range. An end marker owns neither object. */
    RangeBase *range = field_0xC;
    if (!(m_flags & NON_OWNING) && field_0x10 == 0 && range != 0 && range->field_0x14 == -1) {
        delete range;
    }
    if (!(m_flags & NON_OWNING) && hit != 0) {
        delete hit;
    }
    target.reset();
}

u32 fn_80026588(CollisionResult *node) {
    if (node->field_0xC != 0) {
        return node->field_0xC->flags;
    }
    return 0;
}

void *CollisionResult::operator new(unsigned long size) {
    CollisionResult *node = UnkResultPool::Instance()->Take();
    if (node != 0) {
        node->m_flags = 0;
    } else {
        node = static_cast<CollisionResult *>(fn_80049B90(size, 2));
        if (node != 0) {
            node->m_flags = FROM_HEAP;
        }
    }
    node->next = 0;
    node->prev = 0;
    node->hit = 0;
    return node;
}

void CollisionResult::operator delete(void *pointer) {
    CollisionResult *node = static_cast<CollisionResult *>(pointer);
    if (node != 0) {
        if (node->prev != 0) {
            node->prev->next = node->next;
        }
        if (node->next != 0) {
            node->next->prev = node->prev;
        }
        if (!(node->m_flags & FROM_HEAP)) {
            UnkResultPool::Instance()->Free(node);
        } else {
            fn_80049B34(node);
        }
    }
}
