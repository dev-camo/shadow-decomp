#ifndef GAME_EFFECT_EFFECTPOOL_H
#define GAME_EFFECT_EFFECTPOOL_H

#include <cstddef>

#include "Game/Effect/EffectSystem.h"
#include "layout_check.h"

namespace Effect {
namespace System {

struct EffectPoolEntry;

/* Fixed-size block pool for effect command and unit allocations (type and member names
 * inferred from the pool operations in EffectSystem.cpp). */
struct EffectPool {
    EffectPool(unsigned int payloadSize, int count);
    ~EffectPool();

    static void *operator new(size_t size) {
        return EffectSystem::GetInstance()->Allocate(size);
    }

    static void operator delete(void *block) {
        EffectSystem::GetInstance()->Free(block);
    }

    /* Inline helpers in the North American Xbox release (0x3125D0 and 0x3125F0); names inferred. */
    unsigned int GetBufferSize() const {
        return m_blockStride * (m_usedCount + m_freeCount);
    }
    unsigned int GetTotalSize() const {
        return m_blockStride * (m_usedCount + m_freeCount) + sizeof(EffectPool);
    }

    /* 0x00 */ EffectPoolEntry *m_freeHead;
    /* 0x04 */ EffectPoolEntry *m_freeTail;
    /* 0x08 */ EffectPoolEntry *m_usedHead;
    /* 0x0C */ EffectPoolEntry *m_usedTail;
    /* 0x10 */ int m_freeCount;
    /* 0x14 */ int m_usedCount;
    /* 0x18 */ void *m_blockStorage;
    /* 0x1C */ unsigned int m_blockStride;
};
CHECK_SIZEOF(EffectPool, 0x20);

} // namespace System
} // namespace Effect

#endif
