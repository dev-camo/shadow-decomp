#ifndef GAME_UNKWORLDPROBE_80021FE4_H
#define GAME_UNKWORLDPROBE_80021FE4_H

#include "Game/DebugDisp.h"
#include "Game/RangeBase.h"
#include "Game/Singleton.h"
#include "Game/UnkPool_8001FD6C.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include <list>
#include "layout_check.h"

/* Include Game/CollisionResultPool.h to allocate probe hits or result lists, or to
 * access the pools. Queries that only inspect results need just this header. */

/* The world probe that the TestNakazawa task calls, with placeholder names: ProbeWorldSingleton
 * returns a world object, and fn_80021FE4 asks it for the objects along a line segment, returning a
 * newly allocated CollisionResultList of 0x1C bytes (nullable). The list is a doubly linked list of
 * nodes whose first eight bytes are a weak pointer to the object found; the original class names of
 * the world, the nodes and the iterator are unknown. */
/* The world the probes below search (placeholder name). It has no members that the code reads: its
 * creating function (USA (GUPE8P) 0x80020D74) constructs nothing and registers the destructor
 * (0x80022150), which is defined out of line in Game/fn_8001E858.cpp. The empty inline constructor
 * is inferred: without a constructor the compiler expands the creating function into the accessor,
 * while the original keeps it as a function of its own. */
class UnkWorld_80020D40 {
  public:
    UnkWorld_80020D40() {}
    ~UnkWorld_80020D40();
};
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA
struct UnkSphere_80021C04;

/* The record supplied to probe predicates (names inferred from its producers). */
struct UnkProbeFilterRecord {
    /* 0x00 */ RwV3d **vertices;
    /* The range about to be tested: CharaColliBody's tests store their range here before they
     * call the predicate, while fn_8001EE0C, which supplies the vertices, leaves it null (its
     * record template at 0x804AA848 is zero). */
    /* 0x04 */ SonicteamUSA::System::Range::RangeBase *field_0x4;
    /* 0x08 */ SonicteamUSA::System::CharaColli::CharaColliBase *target;
    /* 0x0C */ u32 flags;
    /* 0x10 */ void *context;
};
CHECK_SIZEOF(UnkProbeFilterRecord, 0x14);
typedef bool (*UnkProbePredicate)(const UnkProbeFilterRecord *record);

/* The record that a collision test fills for one hit (placeholder name; the original type name is
 * unknown). The callers of the collision objects' tests construct it (0x8001FF00: clears the word
 * at 0x2C, sets 0x30 to -1 and 0x34 to 1) and pass its address; a hit copies one into its 0xC
 * (0x800267F8 copies the 0x38 bytes member by member). The original passes the address of a hit's
 * copy, the hit's plus 0xC, to fn_8001E9E8, which returns the float at 0x10 (USA (GUPE8P) calls at
 * 0x8001E8B8, 0x8017922C, 0x801A82E0 and 0x8026EFFC); fn_8001E9BC returns the same address as the
 * vector at 0x0. */
struct UnkProbeHitPart_8001E9E8 {
    UnkProbeHitPart_8001E9E8();
    /* WIP (0x8001FF1C). */
    UnkProbeHitPart_8001E9E8(const Fn8040Vector3 &point, const Fn8040Vector3 &normal, int arg2,
                             int arg3, int arg4, const Fn8040Vector3 &arg5, float arg6, float arg7);

    /* Accessors of the vectors at 0x0, 0x14 and 0x20 and the float at 0xC (placeholder names). The
     * range files call them out of line; the copies they use are kept in RangeBox's object (USA
     * (GUPE8P) 0x8002B29C, 0x8002B278, 0x8002B24C and 0x8002B270). */
    void fn_8002B29C(const Fn8040Vector3 &vector) {
        field_0x0 = vector;
    }
    void fn_8002B278(const Fn8040Vector3 &vector) {
        field_0x14 = vector;
    }
    void fn_8002B24C(const Fn8040Vector3 &vector) {
        field_0x20 = vector;
    }
    /* Matching workaround: fn_8002B270 reads the float through a second inline accessor. Its
     * copy is 8 bytes (lfs f1,0xC(r3); blr), yet the range files call it out of line (ten calls
     * in RangeBox, more in the unit at 0x8002DC88), which this compiler does with a one-line
     * inline function only when its body calls another inline function. The original inner
     * function is not identified; revisit if a sub-object or accessor for 0x0-0xF turns up. */
    float GetField0xC() {
        return field_0xC;
    }
    float fn_8002B270() {
        return GetField0xC();
    }

    /* Edge or vertex index for a triangle hit (name inferred from fn_8001E9F8).
     * Matching workaround: a direct field read in fn_8001EDF4 makes fn_8001E9F8 inline
     * fn_8001EDF4, shortening the caller from 0x3F4 bytes to 0x3EC.
     * Revisit if the original hit accessors are identified. */
    int GetIndex() const {
        return field_0x30;
    }

    /* 0x00 */ Fn8040Vector3 field_0x0;
    /* 0x0C */ float field_0xC;
    /* While this is negative, fn_8026EF38 adds the hit's vector at 0x20 times its negation; when
     * the hit's word at 0x38 is 0, 3 or 4, fn_8001E858 returns the vector of fn_8001E9C4 times
     * its negation. */
    /* 0x10 */ float field_0x10;
    /* The hit's vector at 0x20: fn_800266D4 returns it, and fn_8001E9C4 does unless the hit's
     * word at 0x38 is 1 or 2. */
    /* 0x14 */ Fn8040Vector3 field_0x14;
    /* The hit's vector at 0x2C: fn_8001E9C4 returns it when the hit's word at 0x38 is 1 or 2. */
    /* 0x20 */ Fn8040Vector3 field_0x20;
    /* The hit's word at 0x38, which fn_8001E9F0 returns. */
    /* 0x2C */ int field_0x2C;
    /* 0x30 */ int field_0x30;
    /* The hit's word at 0x40, which fn_80099080 returns. */
    /* 0x34 */ int field_0x34;
};
CHECK_OFFSETOF(UnkProbeHitPart_8001E9E8, field_0x10, 0x10);
CHECK_OFFSETOF(UnkProbeHitPart_8001E9E8, field_0x2C, 0x2C);
CHECK_SIZEOF(UnkProbeHitPart_8001E9E8, 0x38);

/* The unit vector along y (USA (GUPE8P) 0x80570C00), defined in Game/fn_8001E858.cpp. The range
 * tests store it as the hit's vector at 0x14 when the two centres coincide. */
extern Fn8040Vector3 lbl_80570C00;

/* What a node's pointer at 0x14 refers to: one hit of a collision test (placeholder name; the
 * class is not identified). CharaColliBody's UnkSlot30 creates hits of 0x48 bytes. */
struct UnkProbeHit_8001E9BC {
    /* Takes a block from UnkProbeHitPool's pool, or, when Take() returns 0, from fn_80049B90 (an
     * unchecked null from it is then written through); sets m_poolHeap to whether the block came
     * from the heap, clears the links and returns it (behaviour from its body, 0x8001FC88). */
    static inline void *operator new(unsigned long size);
    /* The pool's blocks (0x8001FEB8). */
    UnkProbeHit_8001E9BC() : m_poolPrev(0), m_poolNext(0), field_0x44(0.0f) {}
    /* Copies info into 0xC and info's float at 0xC into 0x44 (0x8002686C); range is not used (its
     * type comes from CharaColliBody's calls). */
    UnkProbeHit_8001E9BC(SonicteamUSA::System::Range::RangeBase *range,
                         const UnkProbeHitPart_8001E9E8 &info);
    /* Copies info into 0xC and stores value at 0x44 (0x800267B0); range is not used. fn_8001EE0C
     * passes the squared length of the sphere's motion as value. */
    UnkProbeHit_8001E9BC(SonicteamUSA::System::Range::RangeBase *range,
                         const UnkProbeHitPart_8001E9E8 &info, float value);
    /* The probe node's destructor destroys its hit with this destructor's deleting form
     * (0x800266DC, which does nothing else). */
    ~UnkProbeHit_8001E9BC();
    /* Unlinks the block through its words at 0x0 and 0x4, then returns it to the free list of
     * fn_8001FD38's object when its byte at 0x8 is 0 and passes it to fn_80049B34 otherwise
     * (behaviour inferred from its body, 0x80026718). */
    static void operator delete(void *block);

    /* The pool's free-list links and whether the block came from the heap (names inferred from
     * UnkPool_8001FD6C and the operators). Only the default constructor clears the links; the
     * other two constructors leave all three to operator new. */
    /* 0x00 */ UnkProbeHit_8001E9BC *m_poolPrev;
    /* 0x04 */ UnkProbeHit_8001E9BC *m_poolNext;
    /* 0x08 */ bool m_poolHeap;
    /* 0x0C */ UnkProbeHitPart_8001E9E8 field_0xC;
    /* 0x44 */ float field_0x44;

  private:
    /* Reconstruction safeguard: a memberwise copy would duplicate the allocator's links at 0x0
     * and 0x4 and its byte at 0x8; the native copy and assignment are not recovered. */
    UnkProbeHit_8001E9BC(const UnkProbeHit_8001E9BC &);
    UnkProbeHit_8001E9BC &operator=(const UnkProbeHit_8001E9BC &);
};
CHECK_OFFSETOF(UnkProbeHit_8001E9BC, field_0xC, 0xC);
CHECK_OFFSETOF(UnkProbeHit_8001E9BC, field_0x44, 0x44);
CHECK_SIZEOF(UnkProbeHit_8001E9BC, 0x48);

/* Instance() and Create() are kept in Game/fn_8001E858.cpp's object (USA (GUPE8P) 0x8001FD38 and
 * 0x8001FD6C, the pool at 0x80570CBC). */
typedef Sonicteam::System::Singleton<
    UnkPool_8001FD6C<UnkProbeHit_8001E9BC>,
    Sonicteam::System::CreateStatic<UnkPool_8001FD6C<UnkProbeHit_8001E9BC> > >
    UnkProbeHitPool;

namespace SonicteamUSA {
namespace System {
namespace Collision {

/* A result of a collision query: one node of a CollisionResultList (class name from the type name
 * boost::detail::sp_counted_base_impl<SonicteamUSA::System::Collision::CollisionResult *,
 * boost::checked_deleter<SonicteamUSA::System::Collision::CollisionResult>> at 0x804CEB10 in USA
 * (GUPE8P), which the type info at 0x805E86C4 references; that type info heads the counter vtable
 * at 0x8053C0E4, whose dispose slot (0x801C4BE4) deletes through this class's destructor). */
struct CollisionResult {
    enum Flag { FROM_HEAP = 1, NON_OWNING = 2 };

    /* Takes a node from UnkResultPool, or uses the heap when only the reserve node remains.
     * The heap allocation must succeed. It writes the links and hit without a null check
     * (USA (GUPE8P) 0x80026518).
     * Delete unlinks the node and returns it according to bit 0 of m_flags (0x80026430). */
    static void *operator new(unsigned long size);
    static void operator delete(void *block);

    /* Pool storage and end markers (0x80027134). Only the object pointer at 0x10, hit and
     * the weak pointer are cleared in the original. The node allocator supplies the links and
     * flags for individual allocations. */
    CollisionResult();
    /* The node for a query result (0x8001FBD8). */
    CollisionResult(SonicteamUSA::System::Range::RangeBase *range, UnkProbeHit_8001E9BC *hit,
                    SonicteamUSA::System::Range::RangeBase *arg2);
    /* The node for a probe that the collision world's tests hit (out-of-line copy at USA (GUPE8P)
     * 0x800C53F0): it keeps a non-owning pointer to the probe while the probe still exists. */
    CollisionResult(boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe,
                    SonicteamUSA::System::Range::RangeBase *range, UnkProbeHit_8001E9BC *hit,
                    SonicteamUSA::System::Range::RangeBase *arg3)
        : target(probe) {
        field_0x8 = arg3;
        field_0xC = range;
        this->hit = hit;
        if (!probe.expired()) {
            field_0x10 = probe.lock().get();
        } else {
            field_0x10 = 0;
        }
    }
    /* Releases the owned range and hit under the conditions below, then resets the weak
     * pointer (0x800265A4). */
    ~CollisionResult();

    /* Whether the word at 0x14 of the object at 0x0C is -1 (placeholder name; behaviour from the
     * original's out-of-line copy at 0x800F8E88, which ContainerBehavior::ProbeGround and the code
     * at 0x801B9E54 and 0x802A2980 call in the original). The compiler expands this inline form
     * where it is called; the source form that gives the original's call and its out-of-line copy
     * is not recovered (see configure.py). */
    bool fn_800F8E88() {
        return field_0xC->field_0x14 == -1;
    }

    /* Returns the probe hit pointer at 0x14 (name inferred).
     * Matching workaround: inline getter applied across every external reader of
     * CollisionResult::hit (40 Game/*.cpp files and EggMecaModeCtrlUnit.h). Replacing direct
     * `->hit` reads with `->GetHit()` matches BlackDoomCtrlUnit_Disk::Update (USA (GUPE8P)
     * 0x80280BB8) and fn_8005A9D0 / fn_8005AFE4 / fn_8005B2F0 (0x8005A9D0..0x8005B2F0), improves
     * PlayerCharaColli::SweepSphere and Vehicle::fn_801B9CA8, keeps all 22 existing Matching
     * callers code-identical, and only shifts register numbering slightly in the already-NonMatching
     * ResolveOverlap helpers of PlayerCharaColli and fn_80333098. Revisit if the original
     * CollisionResult accessor name or interface is recovered. */
    UnkProbeHit_8001E9BC *GetHit() const {
        return hit;
    }

    /* 0x00 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> target;
    /* The constructor's last argument (0x8001FBD8); every known caller passes 0. A range pointer:
     * fn_800C6664 copies it into the attack callback parameter's range slots at 0x10 and 0x14. */
    /* 0x08 */ SonicteamUSA::System::Range::RangeBase *field_0x8;
    /* The range that was hit. The destructor deletes it when bit 0x2 of the word at 0x20 is clear,
     * the word at 0x10 is 0, the pointer is not null and the range's word at 0x14 is -1. */
    /* 0x0C */ SonicteamUSA::System::Range::RangeBase *field_0xC;
    /* 0x10: a non-owning pointer to the object of the weak pointer at 0x00. The node constructor
     * (0x800C53F0) copies that weak pointer and, unless it has expired, locks it, stores the raw
     * pointer here and destroys the temporary shared pointer; otherwise it stores 0. */
    /* 0x10 */ SonicteamUSA::System::CharaColli::CharaColliBase *field_0x10;
    /* 0x14 */ UnkProbeHit_8001E9BC *hit;
    /* 0x18 */ CollisionResult *prev;
    /* 0x1C */ CollisionResult *next;
    /* Bit 0 marks heap allocation. Bit 1 marks a node that does not own its range or hit.
     * The list sets it on its end marker (USA (GUPE8P) 0x8002710C). Meanings inferred. */
    /* 0x20 */ u32 m_flags;

  private:
    // Reconstruction safeguard: unless bit 0x2 of the word at 0x20 is set (tested at USA
    // 0x80026610), the destructor destroys the hit at 0x14 with deleting flag 1 (0x80026628), so
    // a memberwise copy would share the hit and both nodes would destroy it.
    CollisionResult(const CollisionResult &);
    CollisionResult &operator=(const CollisionResult &);
};
/* Both producers allocate 0x24 bytes per node (0x80021890, 0x800C5C3C). */
CHECK_OFFSETOF(CollisionResult, prev, 0x18);
CHECK_OFFSETOF(CollisionResult, next, 0x1C);
CHECK_OFFSETOF(CollisionResult, m_flags, 0x20);
CHECK_SIZEOF(CollisionResult, 0x24);

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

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

    /* Returns the result at this position (inferred from the ground sweep). The list
     * owns the node. As with UnkAttackListIterator_80054D4C, compare with the end
     * marker before dereferencing. */
    SonicteamUSA::System::Collision::CollisionResult *operator*() const {
        return node;
    }

    /* Compares the iterator's current node against a sentinel node pointer such as
     * CollisionResultList::fn_8001EDEC() (inferred from Game/fn_801C72B8.cpp). */
    bool operator==(SonicteamUSA::System::Collision::CollisionResult *other) const {
        return node == other;
    }

    bool operator!=(SonicteamUSA::System::Collision::CollisionResult *other) const {
        return node != other;
    }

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

/* The list returned by fn_80021FE4. Its class name comes from the type name
 * boost::detail::sp_counted_base_impl<SonicteamUSA::System::Collision::CollisionResultList *,
 * boost::checked_deleter<SonicteamUSA::System::Collision::CollisionResultList>> (0x804B6C90),
 * which the type info at 0x805E4E20 references. That type info heads the vtable at 0x80522F00,
 * which the count constructor at 0x800CFF5C installs; the counter's dispose function (0x800D1150)
 * deletes the list through 0x800CFF34, which calls this class's destructor (0x80026FB4). */
class CollisionResultList {
  public:
    /* Takes a block from UnkResultListPool's pool, or from fn_80049B90 when the pool has none
     * left, the same way as UnkProbeHit_8001E9BC's (0x8001FADC). */
    static inline void *operator new(unsigned long size);
    /* Delete unlinks the block and returns it to that pool or the heap (0x80027054). */
    static void operator delete(void *block);
    /* Makes a list containing just its end marker (0x800270CC). The allocation must succeed.
     * The insertions below take a live, unlinked node, unchecked. */
    CollisionResultList();
    /* Inserts before it unless its node is null (iterator reference inferred, 0x80026B20). */
    void fn_80026B20(const UnkProbeIterator_80027374 &it, CollisionResult *node);
    /* Appends before the end marker (0x80026B64). */
    void fn_80026B64(CollisionResult *node);
    /* Prepends a result (0x80026BB4). On a nonempty list it also changes the back link
     * of the old head's successor. */
    void fn_80026BB4(CollisionResult *node);
    /* Inserts before a node with no hit or one with an equal or greater distance (the float
     * at byte 0x18 of the hit, 0x80026D8C). The new node must have a hit for the comparison. */
    void fn_80026D8C(CollisionResult *node);
    /* Two more insertions, which fn_8001EE0C uses for its later hits (behaviour from their
     * bodies). Both keep the nodes ordered by their hit's field_0x44: the new node goes before
     * the first node whose hit has a value at least as large (fn_80026EA0 also stops at a node
     * with no hit), or before the end marker, linking through the nodes' words at 0x18 and 0x1C,
     * becoming first when nothing precedes it and adding 1 to the count at 0x4 (USA (GUPE8P)
     * 0x80026C4C-0x80026C8C, 0x80026F00-0x80026F38). When it goes before an existing node,
     * fn_80026BF4 (used while the sphere moves) then removes, from that node on, every node whose
     * value is more than 0.001 above the new one; fn_80026EA0 (used once it rests) removes
     * nothing. The new node's hit must not be null, and fn_80026BF4 reads every
     * node's hit the same way (unchecked). */
    void fn_80026BF4(SonicteamUSA::System::Collision::CollisionResult *node);
    void fn_80026EA0(SonicteamUSA::System::Collision::CollisionResult *node);
    /* Destroys the nodes (behaviour inferred); delete also frees the list. */
    ~CollisionResultList();
    /* Unlinks the iterator's node, deletes it and decrements the count; does nothing when
     * the node is null (0x80026AAC; behaviour from its body). The iterator is left on the deleted
     * node, so the caller must have moved past it first. */
    void fn_80026AAC(const UnkProbeIterator_80027374 &iterator);
    /* The first node and the end marker, which iteration compares against (behaviour inferred). */
    SonicteamUSA::System::Collision::CollisionResult *fn_8001EE04();
    CollisionResult *fn_8001EDEC() {
        return end;
    }

    /* Returns first unless bit 0x2 of its flags is set, in which case it returns null.
     * The original does not test first for null. Behaviour and member spelling inferred. */
    SonicteamUSA::System::Collision::CollisionResult *fn_8002735C();
    /* The result count (name and const inferred). The append at USA (GUPE8P) 0x80026B98
     * compares the stored count as unsigned. fn_8026EF38 tests it as signed at 0x8026EF58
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

/* Instance() is kept in Game/fn_8001E858.cpp's object (USA (GUPE8P) 0x8001FB68, the pool at
 * 0x80570C80). */
typedef Sonicteam::System::Singleton<UnkResultListPool_80026964,
                                     Sonicteam::System::CreateStatic<UnkResultListPool_80026964> >
    UnkResultListPool;

/* Instance() and Create() are kept in Game/fn_8001E858.cpp's object (USA (GUPE8P) 0x80020D40 and
 * 0x80020D74), the first file in the link that calls them; the copies the other callers compile are
 * discarded by the linker. */
typedef Sonicteam::System::Singleton<UnkWorld_80020D40,
                                     Sonicteam::System::CreateStatic<UnkWorld_80020D40> >
    ProbeWorldSingleton;

extern "C" {
/* Collects the objects along the segment; flags and the three further arguments are passed on to
 * the world's collision tests (behaviour inferred). */
SonicteamUSA::System::Collision::CollisionResultList *
fn_80021FE4(UnkWorld_80020D40 *world, const UnkSegment_80020A20 *segment, int flags, int arg3,
            UnkProbePredicate predicate, void *context);
/* Tests the segment like fn_80021FE4 but keeps only one newly allocated node: each hit replaces
 * the previous one and shortens the segment to its point, so the result is the hit nearest to the
 * segment's start, or null (behaviour inferred from its body). */
SonicteamUSA::System::Collision::CollisionResult *
fn_80021E24(UnkWorld_80020D40 *world, const UnkSegment_80020A20 *segment, int flags, int arg3,
            UnkProbePredicate predicate, void *context);

/* Collects sphere hits; negativeHits optionally receives negative-distance hits (inferred). */
SonicteamUSA::System::Collision::CollisionResultList *
fn_80021CA4(UnkWorld_80020D40 *world, const UnkSphere_80021C04 *sphere, int flags, int arg3,
            UnkProbePredicate predicate, void *context,
            SonicteamUSA::System::Collision::CollisionResultList *negativeHits);
/* Collects the hits of the sphere moved along motion (behaviour inferred): bits 0 and 1 of flags
 * select its two tests. Bit 0 runs a loop over 0xA8 entries that passes arg5 and !arg8 to
 * fn_80021480; bit 1 calls fn_800C4DE0 with arg4 and, when arg8 is set, arg5 (otherwise 0). The
 * meanings of arg4, arg5 and arg8 are unknown. arg5 is a list: fn_8026F204 calls this function in
 * a loop, passes the list that the previous call returned (null the first time) and deletes
 * that list after the call. */
SonicteamUSA::System::Collision::CollisionResultList *
fn_80021934(UnkWorld_80020D40 *world, const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
            int flags, int arg4, SonicteamUSA::System::Collision::CollisionResultList *arg5,
            UnkProbePredicate predicate, void *context, bool arg8);
Fn8040Vector3 *fn_8001E9C4(UnkProbeHit_8001E9BC *hit);
int fn_8001E9F0(UnkProbeHit_8001E9BC *hit);
void fn_8001E9F8(SonicteamUSA::System::Collision::CollisionResultList *hits);
/* Clears all nodes from a CollisionResultList (USA (GUPE8P) 0x80026A40). */
void fn_80026A40(SonicteamUSA::System::Collision::CollisionResultList *hits);
u32 fn_80026588(SonicteamUSA::System::Collision::CollisionResult *node);
/* A plane that the two triangle tests check a triangle against (placeholder names; layout from
 * fn_80024AC8, which reads the point at 0x8 and the normal at 0x14 of each list node, after the
 * node's two links). */
struct UnkProbePlane_80023AF0 {
    /* 0x0 */ Fn8040Vector3 point;
    /* 0xC */ Fn8040Vector3 normal;
};

/* The list that the two triangle tests walk. The out-of-line copies of its end, begin and
 * postfix increment follow fn_800221A8, which first uses them (USA (GUPE8P) 0x80023AA0-0x80023B24:
 * end calls the sentinel accessor at 0x80023AD4, which returns the list's address plus 4). It is
 * not a CollisionResultList, whose nodes link at 0x1C. */
typedef std::list<UnkProbePlane_80023AF0> UnkProbeList_80023AF0;

/* Solves inPlane = e1 * t1 + e2 * t2 for a point in the plane with normal n (defined in
 * fn_8001E858.cpp; behaviour from its body). */
extern "C" void fn_80020F48(const Fn8040Vector3 *e1, const Fn8040Vector3 *e2,
                            const Fn8040Vector3 *inPlane, const Fn8040Vector3 *normal, float *t1,
                            float *t2);

/* The two triangle tests of fn_8001EE0C (signatures inferred from its calls and from how the
 * callees read their arguments; the meanings of list and of the trailing arguments, which come
 * from fn_8001EE0C's caller, are unknown). list may be null: fn_800221A8 tests it before walking
 * it (fn_80023AF0, USA (GUPE8P) 0x800224F8), and fn_80024AC8 walks it the same way (0x80024BE8).
 * fn_8001EE0C calls fn_800221A8 while the sphere moves and fn_80024AC8, with the motion it
 * started with, once it rests. Both return whether the sphere meets the triangle with corners
 * corners[0..2] and fill contact, distance, kind (1 or 2 for the cases fn_8001EE0C builds a
 * direction for) and index (which fn_8001EE0C sets to -1 first). */
bool fn_800221A8(RwSphere *sphere, RwV3d *motion, RwV3d **corners, RwV3d *contact, float *distance,
                 int *kind, int *index, UnkProbeList_80023AF0 *list, float radius,
                 SonicteamUSA::System::Collision::CollisionResultList *arg9, bool arg10);
bool fn_80024AC8(RwSphere *sphere, RwV3d **corners, RwV3d *contact, float *distance, int *kind,
                 int *index, UnkProbeList_80023AF0 *list,
                 SonicteamUSA::System::Collision::CollisionResultList *arg7, float radius,
                 RwV3d *motion, bool arg9, bool arg10);
Fn8040Vector3 fn_8001E858(UnkWorld_80020D40 *world, UnkProbeHit_8001E9BC *hit,
                          const Fn8040Vector3 *center, float radius);

/* Moves the iterator to the next pointer of its node (behaviour inferred). */
void fn_80027398(UnkProbeIterator_80027374 *iterator);
/* The postfix form of the same step: returns the iterator's previous value (behaviour inferred
 * from the stores in its body; arg1 is the dummy int of a postfix operator). */
UnkProbeIterator_80027374 fn_80027374(UnkProbeIterator_80027374 *iterator, int arg1);
/* The vector stored at 0xC of the hit (behaviour inferred). */
Fn8040Vector3 *fn_8001E9BC(UnkProbeHit_8001E9BC *hit);
/* The vector stored at 0x20 of the hit (behaviour inferred). */
Fn8040Vector3 *fn_800266D4(UnkProbeHit_8001E9BC *hit);
/* The float at 0x10 of the part at 0xC of a hit. */
float fn_8001E9E8(UnkProbeHitPart_8001E9E8 *part);
/* The word at 0x40 of the hit. */
int fn_80099080(UnkProbeHit_8001E9BC *hit);
/* The float at 0x18 of the hit (0x80097D0C). fn_800979E8 and fn_801BFDD0 return it as the hit's
 * distance when it is positive and -1.0f otherwise (name and meaning inferred). */
float fn_80097D0C(UnkProbeHit_8001E9BC *hit);
/* A weak pointer to the object a node refers to, built from the weak pointer at the node's start
 * (behaviour inferred). */
boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800587A0(const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> *source);
}

namespace SonicteamUSA {
namespace System {
namespace Collision {

inline CollisionResult::CollisionResult(SonicteamUSA::System::Range::RangeBase *range,
                                        UnkProbeHit_8001E9BC *hit, Range::RangeBase *arg2)
    : field_0x8(arg2), field_0xC(range), field_0x10(0), hit(hit) {}

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

inline UnkProbeHitPart_8001E9E8::UnkProbeHitPart_8001E9E8(const Fn8040Vector3 &point,
                                                          const Fn8040Vector3 &normal, int arg2,
                                                          int arg3, int arg4,
                                                          const Fn8040Vector3 &arg5, float arg6,
                                                          float arg7)
    : field_0x0(point), field_0xC(arg6), field_0x10(arg7), field_0x14(normal), field_0x20(arg5),
      field_0x2C(arg2), field_0x30(arg3), field_0x34(arg4) {}

inline UnkProbeHitPart_8001E9E8::UnkProbeHitPart_8001E9E8()
    : field_0x2C(0), field_0x30(-1), field_0x34(1) {}

#endif
