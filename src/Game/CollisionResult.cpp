/* A result of a collision query, one node of the lists in Game/CollisionResultList.cpp (USA
 * (GUPE8P) 0x80026430 to 0x800266D4, end excluded). The file's name is inferred from the class. The
 * list and the pool of the results are in the other file: operator delete calls the pool's short
 * Free (0x80026484), which this compiler would have expanded in a file that defines it. The list's
 * destructor has Clear expanded, which calls this destructor (0x80026FE0), and the pool's Instance,
 * whose copy the linker keeps here, has Create expanded, which calls the pool's constructor
 * (0x800264D8). In a file that also defines the function called, Clear and Create would stay calls,
 * because they would contain a call that could be expanded as well. */
#include "Game/CollisionResultPool.h"

#include "Game/AllocateMemory.h"

using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Range::RangeBase;

CollisionResult::~CollisionResult() {
    /* Recheck ownership after deleting the range. An end marker owns neither object. */
    RangeBase *range = m_range;
    if (!IsEndMarker() && m_targetPointer == 0 && range != 0 && range->m_type == RANGE_TRIANGLE) {
        delete range;
    }
    if (!IsEndMarker() && m_detail != 0) {
        delete m_detail;
    }
    m_target.reset();
}

u32 CollisionResult::GetRangeFlags() const {
    if (m_range != 0) {
        return m_range->m_flags;
    }
    return 0;
}

void *CollisionResult::operator new(size_t size) {
    CollisionResult *node = CollisionResultPoolSingleton::Instance()->Take();
    if (node != 0) {
        node->m_flags = 0;
    } else {
        node = static_cast<CollisionResult *>(AllocateMemory(size, HEAP_ETC));
        if (node != 0) {
            node->m_flags = FROM_HEAP;
        }
    }
    node->m_next = 0;
    node->m_prev = 0;
    node->m_detail = 0;
    return node;
}

void CollisionResult::operator delete(void *pointer) {
    CollisionResult *node = static_cast<CollisionResult *>(pointer);
    if (node != 0) {
        if (node->m_prev != 0) {
            node->m_prev->m_next = node->m_next;
        }
        if (node->m_next != 0) {
            node->m_next->m_prev = node->m_prev;
        }
        if (!(node->m_flags & FROM_HEAP)) {
            CollisionResultPoolSingleton::Instance()->Free(node);
        } else {
            FreeMemory(node);
        }
    }
}
