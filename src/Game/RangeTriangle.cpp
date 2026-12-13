/* SonicteamUSA::System::Range::RangeTriangle (USA (GUPE8P) 0x80035D84 to 0x800361D8), the range
 * that a hit on a world triangle creates. Its operator new is in Game/fn_8001E858.cpp.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/RangeTriangle.h"

#include "Game/RangeSphere.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkWorld_80021B08.h"
#include "rw/rpcollis.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

/* The pool's blocks: a triangle with no owner at the zero vector, unlinked and not yet
 * computed. */
RangeTriangle::RangeTriangle()
    : RangeBase(-1, lbl_805E07A0, 0, 0, g_emptyOwner), m_poolPrev(0), m_poolNext(0), field_0x68(0) {
}

/* triangle must be non-null with valid vertex pointers, unchecked. The range has no owner.
 *
 * Not matching: the vertex loop's stores. The original adds this to the index times 12 in the
 * loop and stores at displacements 0x38, 0x3C and 0x40 (USA (GUPE8P) 0x800360D4-0x800360F8);
 * this compiler folds the member offset into the index and stores with stfsx (two more
 * instructions). Component-wise stores, a reference or pointer to the element, a pointer to
 * the array and an accessor all give that code or worse. */
RangeTriangle::RangeTriangle(const RpCollisionTriangle *triangle, u32 flags)
    : RangeBase(-1, fn_800169F8(&triangle->point), flags, 0, g_emptyOwner),
      field_0x5C(fn_800169F8(&triangle->normal)), field_0x68(1) {
    for (int i = 0; i < 3; i++) {
        field_0x38[i] = *triangle->vertices[i];
    }
}

void RangeTriangle::operator delete(void *pointer) {
    RangeTriangle *block = static_cast<RangeTriangle *>(pointer);
    if (block != 0) {
        if (block->m_poolPrev != 0) {
            block->m_poolPrev->m_poolNext = block->m_poolNext;
        }
        if (block->m_poolNext != 0) {
            block->m_poolNext->m_poolPrev = block->m_poolPrev;
        }
        if (!block->m_poolHeap) {
            /* Push the block back on the head of the pool's free list. */
            UnkPool_8001FD6C<RangeTriangle> *pool = RangeTrianglePool::Instance();
            pool->m_free->m_poolPrev = block;
            block->m_poolNext = pool->m_free;
            block->m_poolPrev = 0;
            pool->m_free = block;
            pool->m_used--;
        } else {
            fn_80049B34(block);
        }
    }
}

RangeTriangle::~RangeTriangle() {}

Fn8040Vector3 RangeTriangle::fn_80035F0C(int index) {
    return fn_800169F8(&field_0x38[index]);
}

/* The triangle's unit normal, computed from its vertices on first use when the constructor did
 * not copy one (the cross product of the edges from vertex 0 to vertices 1 and 2). */
const Fn8040Vector3 *RangeTriangle::fn_80035E2C() {
    if (!field_0x68) {
        Fn8040Vector3 edge1 = fn_80035F0C(1) - fn_80035F0C(0);
        Fn8040Vector3 edge2 = fn_80035F0C(2) - fn_80035F0C(0);
        field_0x5C = fn_8040CEE8(fn_8040CFB8(edge1, edge2));
        field_0x68 = 1;
    }
    return &field_0x5C;
}

bool RangeTriangle::UnkSlot13(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                              UnkProbeHitPart_8001E9E8 *info) {
    return false;
}

bool RangeTriangle::UnkSlot12(const UnkSphere_80021C04 *sphere, UnkProbeHitPart_8001E9E8 *info) {
    return false;
}

bool RangeTriangle::UnkSlot11(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    return false;
}

bool RangeTriangle::UnkSlot10(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    return false;
}

void RangeTriangle::UnkSlot22() {}

bool RangeTriangle::UnkSlot17(RangeBase *other, UnkProbeHitPart_8001E9E8 *info,
                              UnkProbeHitPart_8001E9E8 *otherInfo) {
    return false;
}

bool RangeTriangle::UnkSlot16(RangeBase *other) {
    return false;
}

void RangeTriangle::UnkSlot20() {}

void RangeTriangle::UnkSlot18(const Fn8040Vector3 *position, const UnkRotation3 *rotation,
                              int arg2) {}

void RangeTriangle::UnkSlot19(const Fn8040Matrix34 *matrix) {}

void RangeTriangle::UnkSlot8(float x, float y, float z) {}

void RangeTriangle::UnkSlot7(const Fn8040Vector3 *vector) {}

void RangeTriangle::UnkSlot6(const UnkRotation3 *rotation) {}

void RangeTriangle::UnkSlot5(const Fn8040Vector3 *center) {}

void RangeTriangle::UnkSlot4(float *out0, float *out1, float *out2) {}

const UnkRotation3 *RangeTriangle::UnkSlot2() {
    return &lbl_805E07B8;
}

Fn8040Vector3 RangeTriangle::UnkSlot1() {
    return lbl_805E07A0;
}

UnkRotation3 RangeTriangle::UnkSlot0() {
    return lbl_805E07B8;
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
