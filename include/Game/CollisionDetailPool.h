#ifndef GAME_COLLISIONDETAILPOOL_H
#define GAME_COLLISIONDETAILPOOL_H

#include "Game/AllocateMemory.h"
#include "Game/CollisionDetail.h"

namespace SonicteamUSA {
namespace System {
namespace Collision {

/* The allocation of CollisionDetail. It is separate from Game/CollisionResultPool.h because
 * Game/UnkObject_8001C5C8.cpp has the pointer to this pool in its .sbss (USA (GUPE8P) 0x805EE034),
 * but not the pointers to the two pools of that header: a file gets the pointer when it includes
 * this function, which names the pool's accessor. */
inline void *CollisionDetail::operator new(size_t size) {
    CollisionDetail *block = 0;
    CollisionDetailPoolSingleton::Instance()->Take(&block);
    if (block != 0) {
        block->m_poolHeap = false;
    } else {
        block = static_cast<CollisionDetail *>(AllocateMemory(size, HEAP_ETC));
        if (block != 0) {
            block->m_poolHeap = true;
        }
    }
    block->m_poolNext = 0;
    block->m_poolPrev = 0;
    return block;
}

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

#endif
