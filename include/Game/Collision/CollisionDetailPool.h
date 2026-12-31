#ifndef GAME_COLLISION_COLLISIONDETAILPOOL_H
#define GAME_COLLISION_COLLISIONDETAILPOOL_H

#include "Game/System/AllocateMemory.h"
#include "Game/Collision/CollisionDetail.h"

namespace SonicteamUSA {
namespace System {
namespace Collision {

/* The allocation of CollisionDetail. It is separate from CollisionResultPool.h because
 * UnkObject_8001C5C8.cpp has the pointer to this pool in its .sbss (USA (GUPE8P) 0x805EE034),
 * but not the pointers to the two pools of that header: a file gets the pointer when it includes
 * this function, which names the pool's accessor. */
inline void *CollisionDetail::operator new(size_t size) {
    CollisionDetail *block = 0;
    CollisionDetailPoolSingleton::Instance()->Take(&block);
    if (block) {
        block->m_poolHeap = false;
    } else {
        block = static_cast<CollisionDetail *>(AllocateMemory(size, HEAP_ETC));
        if (block) {
            block->SetPoolHeap();
        }
    }
    block->m_poolNext = 0;
    block->m_poolPrev = 0;
    return block;
}

inline void CollisionDetail::operator delete(void *pointer) {
    CollisionDetail *block = static_cast<CollisionDetail *>(pointer);
    if (block) {
        if (block->m_poolPrev) {
            block->m_poolPrev->m_poolNext = block->m_poolNext;
        }
        if (block->m_poolNext) {
            block->m_poolNext->m_poolPrev = block->m_poolPrev;
        }
        if (!block->IsPoolHeap()) {
            CollisionDetailPoolSingleton::Instance()->Free(block);
        } else {
            FreeMemory(block);
        }
    }
}

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

#endif
