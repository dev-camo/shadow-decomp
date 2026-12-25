#ifndef GAME_UNKPROBEHITPOOL_H
#define GAME_UNKPROBEHITPOOL_H

#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/AllocateMemory.h"

/* The allocation of the probe hits. It is separate from Game/CollisionResultPool.h because
 * Game/UnkObject_8001C5C8.cpp has the pointer to this pool in its .sbss (USA (GUPE8P) 0x805EE034),
 * but not the pointers to the two pools of that header: a file gets the pointer when it includes
 * this function, which names the pool's accessor. */
inline void *UnkProbeHit_8001E9BC::operator new(unsigned long size) {
    UnkProbeHit_8001E9BC *block = 0;
    UnkProbeHitPool::Instance()->Take(&block);
    if (block != 0) {
        block->m_poolHeap = false;
    } else {
        block = static_cast<UnkProbeHit_8001E9BC *>(AllocateMemory(size, HEAP_ETC));
        if (block != 0) {
            block->m_poolHeap = true;
        }
    }
    block->m_poolNext = 0;
    block->m_poolPrev = 0;
    return block;
}

#endif
