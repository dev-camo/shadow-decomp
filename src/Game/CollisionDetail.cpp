/* The hit of a collision test (USA (GUPE8P) 0x800266D4 to 0x800268B0, end excluded). The file's
 * name is inferred from the class. The PS2 release (SLUS-21261) has these functions at 0x3C7310,
 * far from those of Game/CollisionResult.cpp and Game/CollisionResultList.cpp, which follow each
 * other there from 0x2C0210. */
#include "Game/CollisionResultPool.h"

#include "Game/AllocateMemory.h"

using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionHitInfo;
using SonicteamUSA::System::Range::RangeBase;

CollisionDetail::CollisionDetail(RangeBase *range, const CollisionHitInfo &info)
    : m_info(info), m_sortKey(info.m_distance) {}

CollisionDetail::CollisionDetail(RangeBase *range, float sortKey, const CollisionHitInfo &info)
    : m_info(info), m_sortKey(sortKey) {}

void CollisionDetail::operator delete(void *pointer) {
    CollisionDetail *block = static_cast<CollisionDetail *>(pointer);
    if (block != 0) {
        if (block->m_poolPrev != 0) {
            block->m_poolPrev->m_poolNext = block->m_poolNext;
        }
        if (block->m_poolNext != 0) {
            block->m_poolNext->m_poolPrev = block->m_poolPrev;
        }
        if (!block->m_poolHeap) {
            CollisionDetailPoolSingleton::Instance()->Free(block);
        } else {
            FreeMemory(block);
        }
    }
}

CollisionDetail::~CollisionDetail() {}

const Vector3 &CollisionDetail::GetNormal() const {
    return m_info.m_normal;
}
