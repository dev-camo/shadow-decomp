/* The hit of a collision test (USA (GUPE8P) 0x800266D4 to 0x800268B0, end excluded). The file's
 * name is inferred from the class. The PS2 release (SLUS-21261) has these functions at 0x3C7310,
 * far from those of CollisionResult.cpp and CollisionResultList.cpp, which follow each
 * other there from 0x2C0210. */
#include "Game/Collision/CollisionResultPool.h"

#include "Game/System/AllocateMemory.h"

using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionHitInfo;
using SonicteamUSA::System::Range::RangeBase;

CollisionDetail::CollisionDetail(RangeBase *range, const CollisionHitInfo &info)
    : m_info(info), m_sortKey(info.m_distance) {}

CollisionDetail::CollisionDetail(RangeBase *range, float sortKey, const CollisionHitInfo &info)
    : m_info(info), m_sortKey(sortKey) {}

CollisionDetail::~CollisionDetail() {}

const Vector3 &CollisionDetail::GetNormal() const {
    return m_info.GetNormal();
}
