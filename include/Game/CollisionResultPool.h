#ifndef GAME_COLLISIONRESULTPOOL_H
#define GAME_COLLISIONRESULTPOOL_H

#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkFileManager_800371D8.h"

namespace SonicteamUSA {
namespace System {
namespace Collision {

/* The node pool (name, namespace and member names inferred). The list constructor stores
 * the pool at 0x0. Take unlinks the first free node unless only one remains (0x800271A8).
 * Free links a node back at the head (0x80027170). The constructor at 0x80027284 expects
 * a positive count. The accessor passes 0x80.
 * The Singleton base is inferred from the cached pointer at USA (GUPE8P) 0x805EE078.
 * The probe file emits it without calling Instance(). A typedef alone omits it. */
class UnkResultPool_80027284
    : public Sonicteam::System::Singleton<
          UnkResultPool_80027284, Sonicteam::System::CreateStatic<UnkResultPool_80027284> > {
  public:
    UnkResultPool_80027284(int count = 0x80);
    ~UnkResultPool_80027284();
    CollisionResult *Take();
    void Free(CollisionResult *node);

    /* 0x00 */ CollisionResult *m_blocks;
    /* 0x04 */ CollisionResult *m_free;
    /* 0x08 */ int m_count;
    /* 0x0C */ int m_used;
};
CHECK_SIZEOF(UnkResultPool_80027284, 0x10);

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

/* The pool of CollisionResultList blocks (placeholder name). It has the layout of
 * UnkPool_8001FD6C, but its constructor (0x80026964 in USA (GUPE8P)), destructor (0x80026900)
 * and take (0x800268B0, which stores the block or 0 in *out like UnkPool_8001FD6C::Take) are out
 * of line in another file, and the constructor's loop also releases each block's nodes, so it is
 * declared as its own class. */
class UnkResultListPool_80026964 {
  public:
    UnkResultListPool_80026964(int count = 0x20);
    ~UnkResultListPool_80026964();
    void fn_800268B0(SonicteamUSA::System::Collision::CollisionResultList **out);
    /* Links block at the head of the free list (0x800273B8, name inferred). */
    void Free(SonicteamUSA::System::Collision::CollisionResultList *block);

    /* 0x0 */ SonicteamUSA::System::Collision::CollisionResultList *m_blocks;
    /* 0x4 */ SonicteamUSA::System::Collision::CollisionResultList *m_free;
    /* 0x8 */ int m_count;
    /* 0xC */ int m_used;
};
CHECK_SIZEOF(UnkResultListPool_80026964, 0x10);

inline void *UnkProbeHit_8001E9BC::operator new(unsigned long size) {
    UnkProbeHit_8001E9BC *block = 0;
    UnkProbeHitPool::Instance()->Take(&block);
    if (block != 0) {
        block->m_poolHeap = false;
    } else {
        block = static_cast<UnkProbeHit_8001E9BC *>(fn_80049B90(size, 2));
        if (block != 0) {
            block->m_poolHeap = true;
        }
    }
    block->m_poolNext = 0;
    block->m_poolPrev = 0;
    return block;
}

namespace SonicteamUSA {
namespace System {
namespace Collision {

inline void *CollisionResultList::operator new(unsigned long size) {
    CollisionResultList *block = 0;
    UnkResultListPool::Instance()->fn_800268B0(&block);
    if (block != 0) {
        block->m_poolHeap = false;
    } else {
        block = static_cast<CollisionResultList *>(fn_80049B90(size, 2));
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
