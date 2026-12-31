#ifndef GAME_COLLISION_COLLISIONRESULTLIST_H
#define GAME_COLLISION_COLLISIONRESULTLIST_H

#include "Game/Collision/CollisionResult.h"
#include "Game/System/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* Include CollisionResultPool.h to allocate lists or to access the pools. */

namespace SonicteamUSA {
namespace System {
namespace Collision {

/* An iterator over the results of a CollisionResultList (name inferred). It has a constructor
 * because the postfix step returns the previous value through a hidden pointer, which MWCC does for
 * a class with a constructor but not for a plain struct of one pointer. */
class CollisionResultIterator {
  public:
    /* The default constructor is inferred: the BlockChange gadget stores 0 to its iterator and
     * then assigns the first node, building that temporary with the out-of-line copy of the
     * converting constructor (0x8001EDFC). */
    CollisionResultIterator() : m_node(0) {}
    CollisionResultIterator(CollisionResult *start) : m_node(start) {}
    /* Matching workaround: written out, which is inferred. CharaColliManager::InsertResult of the
     * PS2 release (SLUS-21261) stores the result that it has just compared (0x37157C); the
     * assignment that the compiler makes loads it again. Revisit when a release with a copy turns
     * up. */
    CollisionResultIterator &operator=(const CollisionResultIterator &other) {
        m_node = other.m_node;
        return *this;
    }

    /* Returns the result at this position (inferred from SweepSphere in VehicleCollision.cpp,
     * whose code differs when it reads the member itself). The list owns the node. As with
     * AttackWeakListIterator, compare with the end marker before dereferencing. The list's own
     * functions read the member: with this operator Insert and the three functions that insert in
     * order get other code. */
    CollisionResult *operator*() const {
        return m_node;
    }

    /* Compares the iterator's current node against a sentinel node pointer such as
     * CollisionResultList::End() (inferred from PJSCameraObstacle.cpp). */
    bool operator==(CollisionResult *other) const {
        return m_node == other;
    }

    bool operator!=(CollisionResult *other) const {
        return m_node != other;
    }

    /* Move to the next node; an iterator without a node stays so (USA (GUPE8P) 0x80027398 and
     * 0x80027374, in CollisionResultList.cpp). */
    CollisionResultIterator &operator++();
    CollisionResultIterator operator++(int);

    /* 0x0 */ CollisionResult *m_node;
};
CHECK_SIZEOF(CollisionResultIterator, 0x4);

class CollisionResultPool;

/* The list that FindHits returns. Its class name comes from the type name
 * boost::detail::sp_counted_base_impl<SonicteamUSA::System::Collision::CollisionResultList *,
 * boost::checked_deleter<SonicteamUSA::System::Collision::CollisionResultList>> (0x804B6C90), which
 * the type info at 0x805E4E20 references. That type info heads the vtable at 0x80522F00, which the
 * count constructor at 0x800CFF5C installs; the counter's dispose function (0x800D1150) deletes the
 * list through 0x800CFF34, which calls this class's destructor (0x80026FB4). The names of its
 * functions are inferred from their bodies. */
class CollisionResultList {
  public:
    /* Takes a block from the pool of CollisionResultListPoolSingleton, or from AllocateMemory when
     * the pool has none left, the same way as CollisionDetail's (0x8001FADC). */
    static inline void *operator new(size_t size);
    /* Marks a block that came from the heap (name inferred). The PS2 release (SLUS-21261) keeps a
     * copy (0x2B8EF0). */
    void SetPoolHeap() {
        m_poolHeap = true;
    }
    /* Whether the block came from the heap (name inferred). The PS2 release (SLUS-21261) keeps a
     * copy (0x2C0D80). */
    bool IsPoolHeap() const {
        return m_poolHeap;
    }
    /* Delete unlinks the block and returns it to that pool or the heap (0x80027054). */
    static void operator delete(void *block);
    /* Makes a list containing just its end marker (0x800270CC). The allocation must succeed.
     * The insertions below take a live, unlinked node, unchecked. */
    CollisionResultList();
    /* Inserts before it unless its node is null (iterator reference inferred, 0x80026B20). */
    void Insert(const CollisionResultIterator &it, CollisionResult *node);
    /* Appends before the end marker (0x80026B64). */
    void PushBack(CollisionResult *node);
    /* Prepends a result (0x80026BB4). On a nonempty list it also changes the back link
     * of the old head's successor. */
    void PushFront(CollisionResult *node);
    /* Inserts node before the first result that has no detail or an equal or greater distance, or
     * at the end (0x80026D8C). node must have a detail for the comparison. */
    void InsertByDistance(CollisionResult *node);
    /* For a sphere that moves (0x80026BF4): inserts node before the first result with an equal or
     * greater sort key, or at the end, and then deletes the results behind it whose key is more
     * than 0.001 above the new one, because the sphere does not get that far any more. node and
     * every result in the list must have a detail (unchecked). */
    void InsertNearest(CollisionResult *node);
    /* InsertByDistance for the sort key instead of the distance (0x80026EA0). */
    void InsertBySortKey(CollisionResult *node);
    /* Destroys the nodes; delete also frees the list. */
    ~CollisionResultList();
    /* Unlinks the iterator's node, deletes it and decrements the count; does nothing when the node
     * is null (0x80026AAC). The iterator is left on the deleted node, so the caller must have moved
     * past it first. */
    void Erase(const CollisionResultIterator &iterator);
    /* Deletes all nodes but the end marker (USA (GUPE8P) 0x80026A40). */
    void Clear();
    /* The first node and the end marker, which iteration compares against (USA (GUPE8P) 0x8001EE04
     * and 0x8001EDEC). */
    CollisionResult *Begin() {
        return m_first;
    }
    CollisionResult *End() {
        return m_end;
    }

    /* Returns the first result, or 0 when the list is empty: the first node then is the end marker
     * (USA (GUPE8P) 0x8002735C). The original does not test m_first for null. */
    CollisionResult *GetFirst();
    /* The result count (name and const inferred). The append at USA (GUPE8P) 0x80026B98 compares
     * the stored count as unsigned. ComputeSphereCollisionPush tests it as signed at 0x8026EF58 and
     * calls the copy of Size at 0x8026F0B4 when averaging its offsets. SharedList also returns a
     * signed size over an unsigned count. */
    s32 Size() const {
        return m_count;
    }

    /* The pool of the results (name inferred from the call of Instance at 0x800270E0). */
    /* 0x00 */ CollisionResultPool *m_pool;
    /* 0x04 */ u32 m_count;
    /* 0x08 */ CollisionResult *m_first;
    /* 0x0C */ CollisionResult *m_end;
    /* The pool's free-list links and whether the block came from the heap, as in
     * CollisionDetail. */
    /* 0x10 */ CollisionResultList *m_poolPrev;
    /* 0x14 */ CollisionResultList *m_poolNext;
    /* 0x18 */ bool m_poolHeap;
};
CHECK_SIZEOF(CollisionResultList, 0x1C);

class CollisionResultListPool;

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

/* The accessor at USA (GUPE8P) 0x800264A8. Its cached pointer (0x805EE078) precedes the guard at
 * 0x805EE088. The instance is at 0x80570CDC. */
typedef Sonicteam::System::Singleton<
    SonicteamUSA::System::Collision::CollisionResultPool,
    Sonicteam::System::CreateStatic<SonicteamUSA::System::Collision::CollisionResultPool> >
    CollisionResultPoolSingleton;

/* Instance() is kept in CollisionManager.cpp's object (USA (GUPE8P) 0x8001FB68, the pool at
 * 0x80570C80). */
typedef Sonicteam::System::Singleton<
    SonicteamUSA::System::Collision::CollisionResultListPool,
    Sonicteam::System::CreateStatic<SonicteamUSA::System::Collision::CollisionResultListPool> >
    CollisionResultListPoolSingleton;

#endif
