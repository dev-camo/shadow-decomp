#ifndef GAME_RANGETRIANGLE_H
#define GAME_RANGETRIANGLE_H

#include "Game/RangeBase.h"
#include "Game/AllocateMemory.h"
#include "Game/RotateOrder.h"
#include "Game/Singleton.h"
#include "Game/UnkPool_8001FD6C.h"
#include "Game/fn_8040_vector_types.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpCollisionTriangle;
struct UnkProbeHitPart_8001E9E8;
struct UnkRotation3;
struct UnkSphere_80021C04;

namespace SonicteamUSA {
namespace System {
namespace Range {

/* RangeTriangle (class name from RTTI, with RangeBase as its base): the range that a hit on a
 * world triangle creates (Game/fn_8001E858.cpp's line query). Defined in RangeTriangle.cpp (USA
 * (GUPE8P) 0x80035D84-0x800361D8) except the inline allocator kept in fn_8001E858.cpp. The
 * virtual functions are declared in the order of the vtable at 0x8051CD6C, with RangeBase's
 * placeholder names. The triangle has no position or rotation of its own and tests nothing: the
 * slots return the zero vector or rotation, false, or do nothing. */
class RangeTriangle : public RangeBase {
  public:
    /* Takes a block from RangeTrianglePool's pool, or from AllocateMemory when the pool has none
     * left, the same way as UnkProbeHit_8001E9BC's (0x8001FFA4). */
    static void *operator new(size_t size);
    /* Unlinks the block from its neighbours and gives a pool block back to RangeTrianglePool's free
     * list, or frees a heap block with FreeMemory (0x80035FA0). */
    static void operator delete(void *block);
    /* The pool's blocks (0x80036158). */
    RangeTriangle();
    /* Copies the triangle's vertices (through its vertex pointers) and normal (0x80036038). */
    RangeTriangle(const RpCollisionTriangle *triangle, u32 flags);
    const Vector3 *fn_80035E2C();
    /* Vertex index (0 to 2) converted with fn_800169F8 (0x80035F0C; behaviour from its body). */
    Vector3 fn_80035F0C(int index);

    virtual UnkRotation3 UnkSlot0();
    virtual Vector3 UnkSlot1();
    virtual const UnkRotation3 *UnkSlot2();
    virtual void UnkSlot4(float *out0, float *out1, float *out2);
    virtual void UnkSlot5(const Vector3 *center);
    virtual void UnkSlot6(const UnkRotation3 *rotation);
    virtual void UnkSlot7(const Vector3 *vector);
    virtual void UnkSlot8(float x, float y, float z);
    virtual ~RangeTriangle();
    virtual bool UnkSlot10(const Sonicteam::System::Geometry::Line *segment,
                           UnkProbeHitPart_8001E9E8 *info);
    virtual bool UnkSlot11(const Sonicteam::System::Geometry::Line *segment,
                           UnkProbeHitPart_8001E9E8 *info);
    virtual bool UnkSlot12(const UnkSphere_80021C04 &sphere, UnkProbeHitPart_8001E9E8 *info);
    virtual bool UnkSlot13(const UnkSphere_80021C04 *sphere, Vector3 *motion,
                           UnkProbeHitPart_8001E9E8 *info);
    virtual bool UnkSlot16(RangeBase *other);
    virtual bool UnkSlot17(RangeBase *other, UnkProbeHitPart_8001E9E8 *info,
                           UnkProbeHitPart_8001E9E8 *otherInfo);
    virtual void UnkSlot18(const Vector3 *position, const UnkRotation3 *rotation,
                           RotateOrder order);
    virtual void UnkSlot19(const Matrix34 *matrix);
    virtual void UnkSlot20();
    /* A slot of the triangle's own after RangeBase's 22; its body is empty, so the parameters
     * and return type are unknown (none assumed). */
    virtual void UnkSlot22();

    /* The pool's free-list links and whether the block came from the heap, as in
     * UnkProbeHit_8001E9BC (only the default constructor clears the links). */
    /* 0x2C */ RangeTriangle *m_poolPrev;
    /* 0x30 */ RangeTriangle *m_poolNext;
    /* 0x34 */ bool m_poolHeap;
    /* The triangle's vertices, copied by the triangle constructor. */
    /* 0x38 */ RwV3d field_0x38[3];
    /* 0x5C */ Vector3 field_0x5C;
    /* Set to 1 by the triangle constructor and to 0 by the default one. */
    /* 0x68 */ u8 field_0x68;
};
CHECK_OFFSETOF(RangeTriangle, field_0x38, 0x38);
CHECK_SIZEOF(RangeTriangle, 0x6C);
} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* Instance() and Create() are kept in Game/fn_8001E858.cpp's object (USA (GUPE8P) 0x80020054 and
 * 0x80020088, the pool at 0x80570CAC). */
typedef Sonicteam::System::Singleton<
    UnkPool_8001FD6C<SonicteamUSA::System::Range::RangeTriangle>,
    Sonicteam::System::CreateStatic<UnkPool_8001FD6C<SonicteamUSA::System::Range::RangeTriangle> > >
    RangeTrianglePool;

namespace SonicteamUSA {
namespace System {
namespace Range {
inline void *RangeTriangle::operator new(size_t size) {
    RangeTriangle *block = 0;
    RangeTrianglePool::Instance()->Take(&block);
    if (block != 0) {
        block->m_poolHeap = false;
    } else {
        block = static_cast<RangeTriangle *>(AllocateMemory(size, HEAP_ETC));
        if (block != 0) {
            block->m_poolHeap = true;
        }
    }
    block->m_poolNext = 0;
    block->m_poolPrev = 0;
    return block;
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
#endif
