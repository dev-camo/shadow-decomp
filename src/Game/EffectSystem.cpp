/* EffectSystem pool and instance routines and EffectPool (file name inferred from EffectSystem). */
#include "Game/EffectPool.h"

namespace Effect {
namespace System {

/* Link names are inferred. The payload begins 0x10 bytes after this header;
 * the final eight header bytes are not accessed by the recovered functions. */
struct EffectPoolEntry {
    /* 0x00 */ EffectPoolEntry *next;
    /* 0x04 */ EffectPoolEntry *previous;
    /* 0x08 */ unsigned char field_0x8[8];
};
CHECK_SIZEOF(EffectPoolEntry, 0x10);

EffectSystem *EffectSystem::s_instance;

void EffectSystem::SetInstance(EffectSystem *system) {
    s_instance = system;
}

EffectSystem *EffectSystem::GetInstance() throw() {
    return s_instance;
}

EffectPool *EffectSystem::SetPool(EffectPool *pool) {
    EffectPool *previous = m_pool;
    m_pool = pool;
    return previous;
}

void *EffectSystem::AllocFromPool() throw() {
    if (m_pool == 0 || m_pool->m_freeHead == 0) {
        return 0;
    }
    EffectPoolEntry *entry = m_pool->m_freeHead;
    m_pool->m_freeHead = entry->next;
    if (m_pool->m_freeHead == 0) {
        m_pool->m_freeTail = 0;
    } else {
        m_pool->m_freeHead->previous = 0;
    }
    --m_pool->m_freeCount;
    if (m_pool->m_usedTail != 0) {
        m_pool->m_usedTail->next = entry;
        entry->previous = m_pool->m_usedTail;
    } else {
        m_pool->m_usedHead = entry;
        entry->previous = 0;
    }
    m_pool->m_usedTail = entry;
    entry->next = 0;
    ++m_pool->m_usedCount;
    return entry + 1;
}

void EffectSystem::FreeToPool(void *block) {
    if (block == 0) {
        return;
    }
    EffectPoolEntry *entry = static_cast<EffectPoolEntry *>(block) - 1;
    if (entry->previous != 0) {
        entry->previous->next = entry->next;
    }
    if (entry->next != 0) {
        entry->next->previous = entry->previous;
    }
    if (entry == m_pool->m_usedHead) {
        m_pool->m_usedHead = entry->next;
    }
    if (entry == m_pool->m_usedTail) {
        m_pool->m_usedTail = entry->previous;
    }
    --m_pool->m_usedCount;
    if (m_pool->m_freeTail != 0) {
        m_pool->m_freeTail->next = entry;
        entry->previous = m_pool->m_freeTail;
    } else {
        m_pool->m_freeHead = entry;
        entry->previous = 0;
    }
    m_pool->m_freeTail = entry;
    entry->next = 0;
    ++m_pool->m_freeCount;
}

EffectPool::EffectPool(unsigned int payloadSize, int count) {
    m_blockStride = payloadSize + sizeof(EffectPoolEntry);
    unsigned int remainder = m_blockStride & 0xF;
    if (remainder != 0) {
        m_blockStride += 0x10 - remainder;
    }

    if (count != 0) {
        m_blockStorage = EffectSystem::GetInstance()->Allocate(m_blockStride * count);
    } else {
        m_blockStorage = 0;
    }
    if (m_blockStorage == 0) {
        count = 0;
    }

    m_freeHead = static_cast<EffectPoolEntry *>(m_blockStorage);
    m_freeTail = 0;
    m_usedTail = 0;
    m_usedHead = 0;
    m_usedCount = 0;
    m_freeCount = count;
    if (m_freeHead != 0) {
        EffectPoolEntry *entry = m_freeHead;
        EffectPoolEntry *previous = 0;
        for (int i = 0; i < count; ++i) {
            entry->previous = previous;
            previous = entry;
            entry->next = reinterpret_cast<EffectPoolEntry *>(
                reinterpret_cast<unsigned char *>(entry) + m_blockStride);
            entry = entry->next;
        }
        // The original does not reject counts below 1, which leave previous null here.
        // cppcheck-suppress nullPointer
        previous->next = 0;
        m_freeTail = previous;
    }
}

EffectPool::~EffectPool() {
    if (m_blockStorage != 0) {
        EffectSystem::GetInstance()->Free(m_blockStorage);
    }
}

} // namespace System
} // namespace Effect
