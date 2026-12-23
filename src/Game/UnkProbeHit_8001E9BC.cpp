/* The hit of a collision test (USA (GUPE8P) 0x800266D4 to 0x800268B0, end excluded). The file's
 * name is a placeholder. The PS2 release (SLUS-21261) has these functions at 0x3C7310, far from
 * those of Game/CollisionResult.cpp and Game/CollisionResultList.cpp, which follow each other there
 * from 0x2C0210. */
#include "Game/CollisionResultPool.h"

#include "Game/UnkFileManager_800371D8.h"

using SonicteamUSA::System::Range::RangeBase;

UnkProbeHit_8001E9BC::UnkProbeHit_8001E9BC(RangeBase *range, const UnkProbeHitPart_8001E9E8 &info)
    : m_info(info), field_0x44(info.m_distance) {}

UnkProbeHit_8001E9BC::UnkProbeHit_8001E9BC(RangeBase *range, const UnkProbeHitPart_8001E9E8 &info,
                                           float value)
    : m_info(info), field_0x44(value) {}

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
            UnkProbeHitPool::Instance()->Free(block);
        } else {
            fn_80049B34(block);
        }
    }
}

UnkProbeHit_8001E9BC::~UnkProbeHit_8001E9BC() {}

const Vector3 &UnkProbeHit_8001E9BC::GetNormal() const {
    return m_info.m_normal;
}
