/* SonicteamUSA::System::Range::RangeTriangle (USA (GUPE8P) 0x80035D84 to 0x800361D8), the range
 * that a hit on a world triangle creates. Its operator new is in CollisionManager.cpp.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/Collision/RangeTriangle.h"

#include "Game/Collision/RangeSphere.h"
#include "Game/System/AllocateMemory.h"
#include "Game/Math/ToRwV3d.h"
#include "rw/rpcollis.h"

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Collision::CollisionHitInfo;

namespace SonicteamUSA {
namespace System {
namespace Range {

/* A block of the pool: a triangle without an owner and without a normal, in no list. */
RangeTriangle::RangeTriangle()
    : RangeBase(RANGE_TRIANGLE, g_zeroVector, 0, 0, g_emptyOwner), m_poolPrev(0), m_poolNext(0),
      m_hasNormal(false) {}

/* The range has no owner. The constructor reads triangle and the three vertices it points
 * to without checking for null. */
RangeTriangle::RangeTriangle(const RpCollisionTriangle *triangle, u32 flags)
    : RangeBase(RANGE_TRIANGLE, ToVector3(&triangle->point), flags, 0, g_emptyOwner),
      m_normal(ToVector3(&triangle->normal)), m_hasNormal(true) {
    for (int i = 0; i < 3; i++) {
        /* Matching workaround: this local lets MWCC share the address for the three stores.
         * Direct indexing adds two instructions and moving the pointer above the loop adds
         * one. Revisit if a direct copy keeps the stores at offsets 0x38, 0x3C and 0x40. */
        RwV3d *vertices = m_vertices;
        vertices[i] = *triangle->vertices[i];
    }
}

void RangeTriangle::operator delete(void *pointer) {
    RangeTriangle *block = static_cast<RangeTriangle *>(pointer);
    if (block) {
        if (block->m_poolPrev) {
            block->m_poolPrev->m_poolNext = block->m_poolNext;
        }
        if (block->m_poolNext) {
            block->m_poolNext->m_poolPrev = block->m_poolPrev;
        }
        if (!block->m_poolHeap) {
            RangeTrianglePoolSingleton::Instance()->Free(block);
        } else {
            FreeMemory(block);
        }
    }
}

RangeTriangle::~RangeTriangle() {}

Vector3 RangeTriangle::GetVertex(int index) {
    return ToVector3(&m_vertices[index]);
}

const Vector3 *RangeTriangle::GetNormal() {
    if (!m_hasNormal) {
        Vector3 edge1 = GetVertex(1) - GetVertex(0);
        Vector3 edge2 = GetVertex(2) - GetVertex(0);
        m_normal = Cross(edge1, edge2).Normalized();
        m_hasNormal = true;
    }
    return &m_normal;
}

bool RangeTriangle::SweepSphere(const Sphere *sphere, Vector3 *motion, CollisionHitInfo *info) {
    return false;
}

bool RangeTriangle::TestSphere(const Sphere &sphere, CollisionHitInfo *info) {
    return false;
}

bool RangeTriangle::TestVerticalLine(const Line *segment, CollisionHitInfo *info) {
    return false;
}

bool RangeTriangle::TestLine(const Line *segment, CollisionHitInfo *info) {
    return false;
}

void RangeTriangle::UnkSlot22() {}

bool RangeTriangle::DetectIntersectionByMyMethods(RangeBase *other, CollisionHitInfo *info,
                                                  CollisionHitInfo *otherInfo) {
    return false;
}

bool RangeTriangle::DetectIntersectionByMyMethods(RangeBase *other) {
    return false;
}

void RangeTriangle::UpdateBoundingRadius() {}

void RangeTriangle::SetTransform(const Vector3 *position, const Angle3 *rotation,
                                 RotateOrder order) {}

void RangeTriangle::SetTransform(const Matrix34 *matrix) {}

void RangeTriangle::SetSize(float x, float y, float z) {}

void RangeTriangle::Scale(const Vector3 *scale) {}

void RangeTriangle::SetRotation(const Angle3 *rotation) {}

void RangeTriangle::SetCenter(const Vector3 *center) {}

void RangeTriangle::GetSize(float *x, float *y, float *z) {}

const Angle3 *RangeTriangle::GetRotation() {
    return &g_zeroRotation;
}

Vector3 RangeTriangle::GetCenter() {
    return g_zeroVector;
}

Angle3 RangeTriangle::GetWorldRotation() {
    return g_zeroRotation;
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
