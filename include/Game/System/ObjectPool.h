#ifndef GAME_SYSTEM_OBJECTPOOL_H
#define GAME_SYSTEM_OBJECTPOOL_H

/* A fixed pool of T blocks with a free list (name inferred). Its constructor allocates an array of
 * default-constructed T and links count of them through T's m_poolPrev and m_poolNext, and its
 * destructor destroys the array. The array always has 0x20 blocks: the PS2 release (SLUS-21261)
 * keeps the constructor for both pools (0x2B9100 and 0x2A0750). The game uses only the default
 * count, which is the same number. It makes one pool per pooled class through
 * Sonicteam::System::Singleton (CollisionDetail: Create at 0x8001FD6C in USA (GUPE8P);
 * RangeTriangle: 0x80020088); the pooled classes' operator new takes blocks with Take() and falls
 * back to the heap when it returns null. Member names are inferred from that use. */
template <class T> class ObjectPool {
  public:
    ObjectPool(int count = 0x20) {
        if ((m_blocks = new T[0x20]) == 0) {
            /* The constructor stops here when the array cannot be allocated. */
            while (true) {
            }
        }
        m_count = count;
        m_used = 0;
        m_free = m_blocks;
        T *block = m_free;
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
        }
    }

    ~ObjectPool() {
        if (m_blocks) {
            delete[] m_blocks;
            m_blocks = 0;
        }
    }

    /* Unlinks the first free block and stores it in *out, or stores 0 while only one block is
     * left free (the last block is never handed out). The out parameter has the form of the
     * result list pool's out-of-line copy (0x800268B0 in USA (GUPE8P)). */
    void Take(T **out) {
        T *block = m_free;
        if (m_used == m_count - 1) {
            *out = 0;
            return;
        }
        block->m_poolNext->m_poolPrev = 0;
        m_used++;
        m_free = block->m_poolNext;
        block->m_poolNext = 0;
        *out = block;
    }

    /* Links block at the head of the free list (name inferred). The GameCube releases expand it in
     * the pooled classes' operator delete; the PS2 release (SLUS-21261) keeps the copies for the
     * hits (0x3C73D0) and the triangles (0x2A0620). */
    void Free(T *block) {
        m_free->m_poolPrev = block;
        block->m_poolNext = m_free;
        block->m_poolPrev = 0;
        m_free = block;
        m_used--;
    }

    /* 0x0 */ T *m_blocks;
    /* 0x4 */ T *m_free;
    /* 0x8 */ int m_count;
    /* 0xC */ int m_used;
};

#endif
