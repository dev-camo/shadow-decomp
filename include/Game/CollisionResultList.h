#ifndef GAME_COLLISIONRESULTLIST_H
#define GAME_COLLISIONRESULTLIST_H

#include "Game/CollisionResult.h"
#include "Game/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* Include Game/CollisionResultPool.h to allocate lists or to access the pools. */

/* An iterator over the nodes of the list (behaviour inferred). It has a constructor because the
 * postfix step returns the previous value through a hidden pointer, which MWCC does for a class
 * with a constructor but not for a plain struct of one pointer. */
struct UnkProbeIterator_80027374 {
    /* The default constructor is inferred: the BlockChange gadget stores 0 to its iterator and
     * then assigns the first node, building that temporary with the out-of-line copy of the
     * converting constructor (0x8001EDFC). */
    UnkProbeIterator_80027374() : node(0) {}
    UnkProbeIterator_80027374(SonicteamUSA::System::Collision::CollisionResult *start)
        : node(start) {}

    /* Returns the result at this position (inferred from the ground sweep). The list owns the node.
     * As with AttackWeakListIterator, compare with the end marker before dereferencing. */
    SonicteamUSA::System::Collision::CollisionResult *operator*() const {
        return node;
    }

    /* Compares the iterator's current node against a sentinel node pointer such as
     * CollisionResultList::End() (inferred from Game/PJSCameraObstacle.cpp). */
    bool operator==(SonicteamUSA::System::Collision::CollisionResult *other) const {
        return node == other;
    }

    bool operator!=(SonicteamUSA::System::Collision::CollisionResult *other) const {
        return node != other;
    }

    /* Move to the next node; an iterator without a node stays so (USA (GUPE8P) 0x80027398 and
     * 0x80027374, in Game/CollisionResultList.cpp). */
    UnkProbeIterator_80027374 &operator++();
    UnkProbeIterator_80027374 operator++(int);

    /* 0x0 */ SonicteamUSA::System::Collision::CollisionResult *node;
};
CHECK_SIZEOF(UnkProbeIterator_80027374, 0x4);

namespace SonicteamUSA {
namespace System {
namespace Collision {

class UnkResultPool_80027284;

/* The accessor at USA (GUPE8P) 0x800264A8. Its cached pointer (0x805EE078) precedes the
 * guard at 0x805EE088. The instance is at 0x80570CDC. */
typedef Sonicteam::System::Singleton<UnkResultPool_80027284,
                                     Sonicteam::System::CreateStatic<UnkResultPool_80027284> >
    UnkResultPool;

/* The list returned by FindHits. Its class name comes from the type name
 * boost::detail::sp_counted_base_impl<SonicteamUSA::System::Collision::CollisionResultList *,
 * boost::checked_deleter<SonicteamUSA::System::Collision::CollisionResultList>> (0x804B6C90), which
 * the type info at 0x805E4E20 references. That type info heads the vtable at 0x80522F00, which the
 * count constructor at 0x800CFF5C installs; the counter's dispose function (0x800D1150) deletes the
 * list through 0x800CFF34, which calls this class's destructor (0x80026FB4). The names of its
 * functions are inferred from their bodies. */
class CollisionResultList {
  public:
    /* Takes a block from UnkResultListPool's pool, or from AllocateMemory when the pool has none
     * left, the same way as UnkProbeHit_8001E9BC's (0x8001FADC). */
    static inline void *operator new(size_t size);
    /* Delete unlinks the block and returns it to that pool or the heap (0x80027054). */
    static void operator delete(void *block);
    /* Makes a list containing just its end marker (0x800270CC). The allocation must succeed.
     * The insertions below take a live, unlinked node, unchecked. */
    CollisionResultList();
    /* Inserts before it unless its node is null (iterator reference inferred, 0x80026B20). */
    void Insert(const UnkProbeIterator_80027374 &it, CollisionResult *node);
    /* Appends before the end marker (0x80026B64). */
    void PushBack(CollisionResult *node);
    /* Prepends a result (0x80026BB4). On a nonempty list it also changes the back link
     * of the old head's successor. */
    void PushFront(CollisionResult *node);
    /* Inserts before a node with no hit or one with an equal or greater distance (the float
     * at byte 0x18 of the hit, 0x80026D8C). The new node must have a hit for the comparison. */
    void InsertByDistance(CollisionResult *node);
    /* Two more insertions, which SweepSphereInWorld uses for its later hits (behaviour from their
     * bodies). Both keep the nodes ordered by their hit's field_0x44: the new node goes before the
     * first node whose hit has a value at least as large (fn_80026EA0 also stops at a node with no
     * hit), or before the end marker, linking through the nodes' words at 0x18 and 0x1C, becoming
     * first when nothing precedes it and adding 1 to the count at 0x4 (USA (GUPE8P)
     * 0x80026C4C-0x80026C8C, 0x80026F00-0x80026F38). When it goes before an existing node,
     * fn_80026BF4 (used while the sphere moves) then removes, from that node on, every node whose
     * value is more than 0.001 above the new one; fn_80026EA0 (used once it rests) removes nothing.
     * The new node's hit must not be null, and fn_80026BF4 reads every node's hit the same way
     * (unchecked). */
    void fn_80026BF4(SonicteamUSA::System::Collision::CollisionResult *node);
    void fn_80026EA0(SonicteamUSA::System::Collision::CollisionResult *node);
    /* Destroys the nodes (behaviour inferred); delete also frees the list. */
    ~CollisionResultList();
    /* Unlinks the iterator's node, deletes it and decrements the count; does nothing when
     * the node is null (0x80026AAC; behaviour from its body). The iterator is left on the deleted
     * node, so the caller must have moved past it first. */
    void Erase(const UnkProbeIterator_80027374 &iterator);
    /* Deletes all nodes but the end marker (name inferred; USA (GUPE8P) 0x80026A40). */
    void Clear();
    /* The first node and the end marker, which iteration compares against (USA (GUPE8P) 0x8001EE04
     * and 0x8001EDEC). */
    CollisionResult *Begin() {
        return first;
    }
    CollisionResult *End() {
        return end;
    }

    /* Returns first unless bit 0x2 of its flags is set, in which case it returns null (USA
     * 0x8002735C). The original does not test first for null. */
    SonicteamUSA::System::Collision::CollisionResult *GetFirst();
    /* The result count (name and const inferred). The append at USA (GUPE8P) 0x80026B98 compares
     * the stored count as unsigned. ComputeSphereCollisionPush tests it as signed at 0x8026EF58
     * and calls the copy of Size at 0x8026F0B4 when averaging its offsets. UnkPtrList_80028B30
     * also returns a signed size over an unsigned count. */
    s32 Size() const {
        return m_count;
    }

    /* The result node pool (name inferred from the call of Instance at 0x800270E0). */
    /* 0x00 */ UnkResultPool_80027284 *m_pool;
    /* 0x04 */ u32 m_count;
    /* 0x08 */ SonicteamUSA::System::Collision::CollisionResult *first;
    /* 0x0C */ SonicteamUSA::System::Collision::CollisionResult *end;
    /* The pool's free-list links and whether the block came from the heap, as in
     * UnkProbeHit_8001E9BC. */
    /* 0x10 */ CollisionResultList *m_poolPrev;
    /* 0x14 */ CollisionResultList *m_poolNext;
    /* 0x18 */ bool m_poolHeap;
};
CHECK_SIZEOF(CollisionResultList, 0x1C);

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

class UnkResultListPool_80026964;

/* Instance() is kept in Game/CollisionManager.cpp's object (USA (GUPE8P) 0x8001FB68, the pool at
 * 0x80570C80). */
typedef Sonicteam::System::Singleton<UnkResultListPool_80026964,
                                     Sonicteam::System::CreateStatic<UnkResultListPool_80026964> >
    UnkResultListPool;

#endif
