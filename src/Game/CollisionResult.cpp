/* A result of a collision query, one node of the lists in Game/CollisionResultList.cpp (USA
 * (GUPE8P) 0x80026430 to 0x800266D4, end excluded). The file's name is inferred from the class. The
 * list and the node pool are in the other file: operator delete calls the pool's short Free
 * (0x80026484), which this compiler would have expanded in a file that defines it. The list's
 * destructor has Clear expanded, which calls this destructor (0x80026FE0), and the pool's Instance,
 * whose copy the linker keeps here, has Create expanded, which calls the pool's constructor
 * (0x800264D8). In a file that also defines the function called, Clear and Create would stay calls,
 * because they would contain a call that could be expanded as well. */
#include "Game/CollisionResultPool.h"

#include "Game/AllocateMemory.h"

using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::UnkResultPool;
using SonicteamUSA::System::Range::RangeBase;

CollisionResult::~CollisionResult() {
    /* Recheck ownership after deleting the range. An end marker owns neither object. */
    RangeBase *range = field_0xC;
    if (!(m_flags & NON_OWNING) && field_0x10 == 0 && range != 0 && range->field_0x14 == -1) {
        delete range;
    }
    if (!(m_flags & NON_OWNING) && hit != 0) {
        delete hit;
    }
    target.reset();
}

u32 CollisionResult::GetRangeFlags() const {
    if (field_0xC != 0) {
        return field_0xC->flags;
    }
    return 0;
}

void *CollisionResult::operator new(unsigned long size) {
    CollisionResult *node = UnkResultPool::Instance()->Take();
    if (node != 0) {
        node->m_flags = 0;
    } else {
        node = static_cast<CollisionResult *>(AllocateMemory(size, HEAP_ETC));
        if (node != 0) {
            node->m_flags = FROM_HEAP;
        }
    }
    node->next = 0;
    node->prev = 0;
    node->hit = 0;
    return node;
}

void CollisionResult::operator delete(void *pointer) {
    CollisionResult *node = static_cast<CollisionResult *>(pointer);
    if (node != 0) {
        if (node->prev != 0) {
            node->prev->next = node->next;
        }
        if (node->next != 0) {
            node->next->prev = node->prev;
        }
        if (!(node->m_flags & FROM_HEAP)) {
            UnkResultPool::Instance()->Free(node);
        } else {
            FreeMemory(node);
        }
    }
}
