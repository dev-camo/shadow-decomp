#ifndef GAME_COLLISION_RANGETRIANGLE_H
#define GAME_COLLISION_RANGETRIANGLE_H

#include "Game/Collision/RangeBase.h"
#include "Game/System/Memory.h"
#include "Game/Math/RotateOrder.h"
#include "Game/System/Singleton.h"
#include "Game/System/ObjectPool.h"
#include "Game/Math/Geometry.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpCollisionTriangle;
struct Angle3;

namespace SonicteamUSA {
namespace System {
namespace Range {

/* RangeTriangle (class name from RTTI, with RangeBase as its base): a triangle of the land. The
 * queries make one for each triangle that they hit, as the range of the hit (Game/
 * CollisionManager.cpp, whose object also keeps the inline allocator). It belongs to no collision
 * object and has no place of its own. Its virtual functions return the zero vector, the zero
 * rotation or false, or do nothing. They are declared in the order of the vtable (USA (GUPE8P)
 * 0x8051CD6C); RangeBase describes them. */
class RangeTriangle : public RangeBase {
  public:
    /* Takes a block from RangeTrianglePoolSingleton's pool, or from AllocateMemory when the pool
     * has none left, the same way as CollisionDetail's (0x8001FFA4). */
    static void *operator new(size_t size);
    /* Marks a block that came from the heap (name inferred). The PS2 release (SLUS-21261) keeps a
     * copy (0x2B9240). */
    void SetPoolHeap() {
        m_poolHeap = true;
    }
    /* Whether the block came from the heap (name inferred). The PS2 release (SLUS-21261) keeps a
     * copy (0x2A0830). */
    bool IsPoolHeap() const {
        return m_poolHeap;
    }
    /* Unlinks the block from its neighbours and gives a pool block back to
     * RangeTrianglePoolSingleton's free list, or frees a heap block with FreeMemory
     * (0x80035FA0). */
    static void operator delete(void *block);
    /* For the blocks of the pool. */
    RangeTriangle();
    /* Copies the vertices and the normal of triangle. */
    RangeTriangle(const RpCollisionTriangle *triangle, u32 flags);
    const Vector3 *GetNormal();
    Vector3 GetVertex(int index);

    virtual Angle3 GetWorldRotation();
    virtual Vector3 GetCenter();
    virtual const Angle3 *GetRotation();
    virtual void GetSize(float *x, float *y, float *z);
    virtual void SetCenter(const Vector3 *center);
    virtual void SetRotation(const Angle3 *rotation);
    virtual void Scale(const Vector3 *scale);
    virtual void SetSize(float x, float y, float z);
    virtual ~RangeTriangle();
    virtual bool TestLine(const Sonicteam::System::Geometry::Line *segment,
                          Collision::CollisionHitInfo *info);
    virtual bool TestVerticalLine(const Sonicteam::System::Geometry::Line *segment,
                                  Collision::CollisionHitInfo *info);
    virtual bool TestSphere(const Sonicteam::System::Geometry::Sphere &sphere,
                            Collision::CollisionHitInfo *info);
    virtual bool SweepSphere(const Sonicteam::System::Geometry::Sphere *sphere, Vector3 *motion,
                             Collision::CollisionHitInfo *info);
    virtual bool DetectIntersectionByMyMethods(RangeBase *other);
    virtual bool DetectIntersectionByMyMethods(RangeBase *other, Collision::CollisionHitInfo *info,
                                               Collision::CollisionHitInfo *otherInfo);
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation, RotateOrder order);
    virtual void SetTransform(const Matrix34 *matrix);
    virtual void UpdateBoundingRadius();
    /* A slot of the triangle's own after RangeBase's 22; its body is empty, so the parameters
     * and return type are unknown (none assumed). */
    virtual void UnkSlot22();

    /* The pool's free-list links and whether the block came from the heap, as in CollisionDetail
     * (only the default constructor clears the links). */
    /* 0x2C */ RangeTriangle *m_poolPrev;
    /* 0x30 */ RangeTriangle *m_poolNext;
    /* 0x34 */ bool m_poolHeap;
    /* 0x38 */ RwV3d m_vertices[3];
    /* The unit normal. GetNormal makes it from the vertices if there is none yet. */
    /* 0x5C */ Vector3 m_normal;
    /* 0x68 */ bool m_hasNormal;
};
CHECK_OFFSETOF_GC(RangeTriangle, m_vertices, 0x38);
CHECK_SIZEOF_GC(RangeTriangle, 0x6C);
CHECK_SIZEOF_PS2(RangeTriangle, 0x90);
} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* Instance() and Create() are kept in CollisionManager.cpp's object (USA (GUPE8P) 0x80020054
 * and 0x80020088, the pool at 0x80570CAC). */
typedef Sonicteam::System::Singleton<
    ObjectPool<SonicteamUSA::System::Range::RangeTriangle>,
    Sonicteam::System::CreateStatic<ObjectPool<SonicteamUSA::System::Range::RangeTriangle> > >
    RangeTrianglePoolSingleton;

namespace SonicteamUSA {
namespace System {
namespace Range {
inline void *RangeTriangle::operator new(size_t size) {
    RangeTriangle *block = 0;
    RangeTrianglePoolSingleton::Instance()->Take(&block);
    if (block) {
        block->m_poolHeap = false;
    } else {
        block = static_cast<RangeTriangle *>(AllocateMemory(size, HEAP_ETC));
        if (block) {
            block->SetPoolHeap();
        }
    }
    block->m_poolNext = 0;
    block->m_poolPrev = 0;
    return block;
}

inline void RangeTriangle::operator delete(void *pointer) {
    RangeTriangle *block = static_cast<RangeTriangle *>(pointer);
    if (block) {
        if (block->m_poolPrev) {
            block->m_poolPrev->m_poolNext = block->m_poolNext;
        }
        if (block->m_poolNext) {
            block->m_poolNext->m_poolPrev = block->m_poolPrev;
        }
        if (!block->IsPoolHeap()) {
            RangeTrianglePoolSingleton::Instance()->Free(block);
        } else {
            FreeMemory(block);
        }
    }
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
#endif
