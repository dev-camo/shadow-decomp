#ifndef GAME_COLLISION_COLLISIONRESULTPOOL_H
#define GAME_COLLISION_COLLISIONRESULTPOOL_H

#include "Game/Collision/CollisionDetailPool.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/System/AllocateMemory.h"

namespace SonicteamUSA {
namespace System {
namespace Collision {

/* The pool of the results (name, namespace and member names inferred). The list constructor stores
 * the pool at 0x0. Take unlinks the first free node unless only one remains (0x800271A8). Free
 * links a node back at the head (0x80027170). The constructor at 0x80027284 expects a positive
 * count. The accessor passes 0x80. The Singleton base is inferred from the cached pointer at USA
 * (GUPE8P) 0x805EE078. CollisionManager.cpp emits it without calling Instance(). A typedef
 * alone omits it. */
class CollisionResultPool
    : public Sonicteam::System::Singleton<CollisionResultPool,
                                          Sonicteam::System::CreateStatic<CollisionResultPool> > {
  public:
    CollisionResultPool(int count = 0x80);
    ~CollisionResultPool();
    CollisionResult *Take();
    void Free(CollisionResult *node);

    /* 0x00 */ CollisionResult *m_blocks;
    /* 0x04 */ CollisionResult *m_free;
    /* 0x08 */ int m_count;
    /* 0x0C */ int m_used;
};
CHECK_SIZEOF(CollisionResultPool, 0x10);

/* The pool of the lists (name and namespace inferred). It has the layout of ObjectPool, but its
 * constructor (0x80026964 in USA (GUPE8P)), destructor (0x80026900) and Take (0x800268B0, which
 * stores the block or 0 in *out like ObjectPool::Take) are out of line in another file, and the
 * constructor's loop also releases each block's nodes, so it is declared as its own class. */
class CollisionResultListPool {
  public:
    CollisionResultListPool(int count = 0x20);
    ~CollisionResultListPool();
    void Take(CollisionResultList **out);
    /* Links block at the head of the free list (0x800273B8, name inferred). */
    void Free(CollisionResultList *block);

    /* 0x0 */ CollisionResultList *m_blocks;
    /* 0x4 */ CollisionResultList *m_free;
    /* 0x8 */ int m_count;
    /* 0xC */ int m_used;
};
CHECK_SIZEOF(CollisionResultListPool, 0x10);

inline void *CollisionResultList::operator new(size_t size) {
    CollisionResultList *block = 0;
    CollisionResultListPoolSingleton::Instance()->Take(&block);
    if (block) {
        block->m_poolHeap = false;
    } else {
        block = static_cast<CollisionResultList *>(AllocateMemory(size, HEAP_ETC));
        if (block) {
            block->SetPoolHeap();
        }
    }
    block->m_poolNext = 0;
    block->m_poolPrev = 0;
    return block;
}

inline void CollisionResultList::operator delete(void *pointer) {
    CollisionResultList *block = static_cast<CollisionResultList *>(pointer);
    if (block) {
        if (block->m_poolPrev) {
            block->m_poolPrev->m_poolNext = block->m_poolNext;
        }
        if (block->m_poolNext) {
            block->m_poolNext->m_poolPrev = block->m_poolPrev;
        }
        if (!block->IsPoolHeap()) {
            CollisionResultListPoolSingleton::Instance()->Free(block);
        } else {
            FreeMemory(block);
        }
    }
}

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

#endif
