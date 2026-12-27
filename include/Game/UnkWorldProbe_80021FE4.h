#ifndef GAME_UNKWORLDPROBE_80021FE4_H
#define GAME_UNKWORLDPROBE_80021FE4_H

#include "Game/CullingGroup.h"
#include "Game/DebugDisp.h"
#include "Game/RangeBase.h"
#include "Game/Singleton.h"
#include "Game/UnkPool_8001FD6C.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include <cstdint>
#include <dolphin/types.h>
#include <list>
#include "layout_check.h"

/* Include Game/CollisionResultPool.h to allocate probe hits or result lists, or to
 * access the pools. Queries that only inspect results need just this header. */

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA
struct UnkSphere_80021C04;
struct RpCollisionTriangle;
struct RpIntersection;
struct RpWorld;
struct RpWorldSector;

/* The record supplied to probe predicates (names inferred from its producers). */
struct UnkProbeFilterRecord {
    /* 0x00 */ RwV3d **vertices;
    /* The range about to be tested: CharaColliBody's tests store their range here before they
     * call the predicate, while fn_8001EE0C, which supplies the vertices, leaves it null (its
     * record template at 0x804AA848 is zero). */
    /* 0x04 */ SonicteamUSA::System::Range::RangeBase *field_0x4;
    /* 0x08 */ SonicteamUSA::System::CharaColli::CharaColliBase *target;
    /* 0x0C */ u32 flags;
    /* 0x10 */ std::intptr_t context;
};
CHECK_SIZEOF(UnkProbeFilterRecord, 0x14);
typedef bool (*UnkProbePredicate)(const UnkProbeFilterRecord *record);

/* What a collision test hit (type and value names inferred from what the tests store). An
 * enumeration: the PS2 release (SLUS-21261) keeps it in one byte, the size of a small enumeration
 * there (stored at 0x29DEA0 by RangeCylinder::fn_80033960 and at 0x2BF1F4 by fn_80024AC8, for
 * example). */
enum UnkProbeHitKind_8001E9E8 {
    PROBE_HIT_FACE = 0,
    PROBE_HIT_EDGE = 1,
    PROBE_HIT_CORNER = 2,
    /* The start of the segment or the centre of the sphere lies inside the shape. */
    PROBE_HIT_INSIDE = 3,
    /* The centre of the sphere lies on the shape's own centre or axis, or on the triangle itself,
     * so no direction leads from one to the other. */
    PROBE_HIT_COINCIDENT = 4
};

/* The record that a collision test fills for one hit (placeholder name; the original type name is
 * unknown, and the member names are inferred from what the tests store). The callers of the
 * collision objects' tests construct it (0x8001FF00) and pass its address; a hit copies one into
 * its 0xC (0x800267F8 copies the 0x38 bytes member by member). */
struct UnkProbeHitPart_8001E9E8 {
    UnkProbeHitPart_8001E9E8();
    /* 0x8001FF1C. */
    UnkProbeHitPart_8001E9E8(const Vector3 &point, const Vector3 &normal,
                             UnkProbeHitKind_8001E9E8 kind, int index, int arg4,
                             const Vector3 &faceNormal, float distance, float separation);

    /* The original keeps out-of-line copies of the three vector setters, of GetDistance (USA
     * (GUPE8P) 0x8002B24C-0x8002B2BC, in RangeBox's object) and of GetSeparation (0x8001E9E8). It
     * calls GetDistance only in the statements that set the separation. This compiler does so for
     * a getter in the argument of an inline call, not for one in a plain assignment, so
     * SetSeparation is inferred. The remaining getters are those that UnkProbeHit_8001E9BC's
     * accessors forward to. The members without a setter are stored directly. */
    const Vector3 &GetPoint() const {
        return m_point;
    }
    void SetPoint(const Vector3 &point) {
        m_point = point;
    }
    float GetDistance() const {
        return m_distance;
    }
    float GetSeparation() const {
        return m_separation;
    }
    void SetSeparation(float separation) {
        m_separation = separation;
    }
    void SetNormal(const Vector3 &normal) {
        m_normal = normal;
    }
    /* The normal of the face that was hit, or of one that meets at the edge or corner. */
    const Vector3 &GetFaceNormal() const {
        if (m_kind == PROBE_HIT_EDGE || m_kind == PROBE_HIT_CORNER) {
            return m_faceNormal;
        }
        return m_normal;
    }
    void SetFaceNormal(const Vector3 &normal) {
        m_faceNormal = normal;
    }
    UnkProbeHitKind_8001E9E8 GetKind() const {
        return m_kind;
    }
    int GetIndex() const {
        return m_index;
    }
    int GetField0x34() const {
        return field_0x34;
    }

    /* 0x00 */ Vector3 m_point;
    /* From the start of the segment, or from the centre of the sphere, to the point. */
    /* 0x0C */ float m_distance;
    /* The distance between the surfaces: m_distance less the sphere's radius, so it is negative
     * when they overlap. For a segment it equals m_distance. */
    /* 0x10 */ float m_separation;
    /* From the point towards the start of the segment or the centre of the sphere. */
    /* 0x14 */ Vector3 m_normal;
    /* Set for edges and corners only; see GetFaceNormal. */
    /* 0x20 */ Vector3 m_faceNormal;
    /* 0x2C */ UnkProbeHitKind_8001E9E8 m_kind;
    /* The number of the edge or corner (for some faces, of the face), or -1. */
    /* 0x30 */ int m_index;
    /* 0 when the sphere only touches the shape (its separation is 0), else 1. */
    /* 0x34 */ int field_0x34;
};
CHECK_OFFSETOF(UnkProbeHitPart_8001E9E8, m_separation, 0x10);
CHECK_OFFSETOF(UnkProbeHitPart_8001E9E8, m_kind, 0x2C);
CHECK_SIZEOF(UnkProbeHitPart_8001E9E8, 0x38);

/* The unit vector along y (USA (GUPE8P) 0x80570C00), defined in Game/fn_8001E858.cpp. The range
 * tests store it as the hit's vector at 0x14 when the two centres coincide. */
extern Vector3 lbl_80570C00;

/* What a node's pointer at 0x14 refers to: one hit of a collision test (placeholder name; the
 * class is not identified). CharaColliBody's UnkSlot30 creates hits of 0x48 bytes. */
struct UnkProbeHit_8001E9BC {
    /* Takes a block from UnkProbeHitPool's pool, or, when Take() returns 0, from AllocateMemory (an
     * unchecked null from it is then written through); sets m_poolHeap to whether the block came
     * from the heap, clears the links and returns it (behaviour from its body, 0x8001FC88). */
    static inline void *operator new(size_t size);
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
     * fn_8001FD38's object when its byte at 0x8 is 0 and passes it to FreeMemory otherwise
     * (behaviour inferred from its body, 0x80026718). */
    static void operator delete(void *block);

    /* Accessors of the record (names inferred). The original calls all of them out of line, also
     * where a plain getter would be expanded; the reason is that each calls one of the record's
     * getters. Their copies follow the first function in link order that uses them (USA (GUPE8P)
     * 0x8001E9BC, 0x8001E9C4, 0x8001E9F0 and 0x8001EDF4 in Game/fn_8001E858.cpp; 0x80097D0C and
     * 0x80099080 in Game/PlayerCharaColli.cpp). GetNormal is defined in
     * Game/UnkProbeHit_8001E9BC.cpp (0x800266D4). */
    const Vector3 &GetPoint() const {
        return m_info.GetPoint();
    }
    const Vector3 &GetNormal() const;
    const Vector3 &GetFaceNormal() const {
        return m_info.GetFaceNormal();
    }
    float GetDistance() const {
        return m_info.GetDistance();
    }
    UnkProbeHitKind_8001E9E8 GetKind() const {
        return m_info.GetKind();
    }
    int GetIndex() const {
        return m_info.GetIndex();
    }
    int fn_80099080() const {
        return m_info.GetField0x34();
    }

    /* The pool's free-list links and whether the block came from the heap (names inferred from
     * UnkPool_8001FD6C and the operators). Only the default constructor clears the links; the
     * other two constructors leave all three to operator new. */
    /* 0x00 */ UnkProbeHit_8001E9BC *m_poolPrev;
    /* 0x04 */ UnkProbeHit_8001E9BC *m_poolNext;
    /* 0x08 */ bool m_poolHeap;
    /* 0x0C */ UnkProbeHitPart_8001E9E8 m_info;
    /* 0x44 */ float field_0x44;

  private:
    /* Reconstruction safeguard: a memberwise copy would duplicate the allocator's links at 0x0
     * and 0x4 and its byte at 0x8; the native copy and assignment are not recovered. */
    UnkProbeHit_8001E9BC(const UnkProbeHit_8001E9BC &);
    UnkProbeHit_8001E9BC &operator=(const UnkProbeHit_8001E9BC &);
};
CHECK_OFFSETOF(UnkProbeHit_8001E9BC, m_info, 0xC);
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
    static void *operator new(size_t size);
    static void operator delete(void *block);

    /* Pool storage and end markers. An inline function: its copy (USA (GUPE8P) 0x80027134) stands
     * behind its first caller in the file, the list's constructor, and in the PS2 release
     * (SLUS-21261 0x2C1090) behind the pool's constructor, while the list's has it expanded there.
     * Only the object pointer at 0x10, hit and the weak pointer are cleared in the original. The
     * node allocator supplies the links and flags for individual allocations. */
    CollisionResult() : field_0x10(0), hit(0) {
#ifndef SHADOW_MATCHING
        /* See UnkResultPool_80027284's constructor in Game/CollisionResultList.cpp. Leave the
         * allocator's heap bit intact for end markers. */
        field_0xC = 0;
#endif
    }
    /* The node for a query result (0x8001FBD8). */
    CollisionResult(SonicteamUSA::System::Range::RangeBase *range, UnkProbeHit_8001E9BC *hit,
                    SonicteamUSA::System::Range::RangeBase *arg2);
    /* The node for a probe that the tests of CharaColliManager hit (out-of-line copy at USA
     * (GUPE8P) 0x800C53F0): it keeps a non-owning pointer to the probe while the probe still
     * exists. */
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

    /* The point of contact, or 0 (name inferred). The GameCube releases expand this function
     * everywhere; the PS2 release calls it at SLUS-21261 0x2E1150, among others in
     * Game/GadgetCrash3D.cpp. */
    UnkProbeHit_8001E9BC *GetHit() const {
        return hit;
    }
    /* The object that was hit (name inferred; USA (GUPE8P) 0x800587A0). */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> GetTarget() const {
        return target;
    }
    /* The flags of the range that was hit, or 0 without a range (name inferred; USA (GUPE8P)
     * 0x80026588). */
    u32 GetRangeFlags() const;
    /* The two parts of the range's flags: the low 28 bits and the number in the high 4 bits (names
     * inferred; the readers call them attr and kind).
     * Matching workaround: two inferred functions that no release has a copy of. Every function that
     * reads both parts calls GetRangeFlags twice in a row, and SweepSphere in
     * Game/VehicleCharaColli.cpp
     * copies each part through a temporary, as the result of an inline function. With the two
     * expressions in the assignments it has 1,952 bytes instead of 1,960; with a local variable for
     * each it compiles the same as with these functions. Revisit when a copy is found. */
    u32 GetRangeAttr() const {
        return GetRangeFlags() & 0x0FFFFFFF;
    }
    u32 GetRangeKind() const {
        return GetRangeFlags() >> 28;
    }

    /* Whether the word at 0x14 of the range that was hit is -1 (placeholder name; the copy at USA
     * (GUPE8P) 0x800F8E88 serves its three callers, ContainerBehavior::ProbeGround among them). */
    bool fn_800F8E88() {
        return field_0xC->GetField0x14() == -1;
    }

    /* 0x00 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> target;
    /* The constructor's last argument (0x8001FBD8); every known caller passes 0. A range pointer:
     * RunAttackCallbacks copies it into the attack callback parameter's range slots at 0x10 and
     * 0x14. */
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
     * CollisionResultList::End() (inferred from Game/fn_801C72B8.cpp). */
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

/* The list returned by fn_80021FE4. Its class name comes from the type name
 * boost::detail::sp_counted_base_impl<SonicteamUSA::System::Collision::CollisionResultList *,
 * boost::checked_deleter<SonicteamUSA::System::Collision::CollisionResultList>> (0x804B6C90),
 * which the type info at 0x805E4E20 references. That type info heads the vtable at 0x80522F00,
 * which the count constructor at 0x800CFF5C installs; the counter's dispose function (0x800D1150)
 * deletes the list through 0x800CFF34, which calls this class's destructor (0x80026FB4). The names
 * of its functions are inferred from their bodies. */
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

/* Instance() is kept in Game/fn_8001E858.cpp's object (USA (GUPE8P) 0x8001FB68, the pool at
 * 0x80570C80). */
typedef Sonicteam::System::Singleton<UnkResultListPool_80026964,
                                     Sonicteam::System::CreateStatic<UnkResultListPool_80026964> >
    UnkResultListPool;

/* A plane that the two triangle tests check a triangle against (placeholder names; layout from
 * fn_80024AC8, which reads the point at 0x8 and the normal at 0x14 of each list node, after the
 * node's two links). */
struct UnkProbePlane_80023AF0 {
    /* 0x0 */ Vector3 point;
    /* 0xC */ Vector3 normal;
};

/* The list that the two triangle tests walk. The out-of-line copies of its end, begin and
 * postfix increment follow fn_800221A8, which first uses them (USA (GUPE8P) 0x80023AA0-0x80023B24:
 * end calls the sentinel accessor at 0x80023AD4, which returns the list's address plus 4). It is
 * not a CollisionResultList, whose nodes link at 0x1C. */
typedef std::list<UnkProbePlane_80023AF0> UnkProbeList_80023AF0;

/* The stage's collision world (placeholder name): it searches the stage's blocks and the probes of
 * CharaColliManager. It has no members that the code reads: its creating function (USA (GUPE8P)
 * 0x80020D74) constructs nothing and registers the destructor (0x80022150), which is defined out of
 * line in Game/fn_8001E858.cpp. The empty inline constructor is inferred: without a constructor the
 * compiler expands the creating function into the accessor, while the original keeps it as a
 * function of its own. The functions are members: the Xbox version takes the world in ecx for each
 * of them, and they remove only their other arguments from the stack. */
class UnkWorld_80020D40 {
  public:
    UnkWorld_80020D40() {}
    ~UnkWorld_80020D40();

    /* The three queries below return a new list that the caller deletes, or 0 when they hit
     * nothing. Bit 0 of flags selects the blocks and bit 1 the probes of the groups that meet group
     * (CullingGroup). predicate, unless it is 0, is asked before each test, with context in its
     * record. */
    /* Collects the hits along segment, ordered by their distance. */
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_80021FE4(const Sonicteam::System::Geometry::Line *segment, int flags, int group,
                UnkProbePredicate predicate, std::intptr_t context);
    /* Collects the hits of sphere; negativeHits, unless it is 0, receives those with a negative
     * distance (inferred). */
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_80021CA4(const UnkSphere_80021C04 *sphere, int flags, int group, UnkProbePredicate predicate,
                std::intptr_t context,
                SonicteamUSA::System::Collision::CollisionResultList *negativeHits);
    /* Collects the hits of sphere moved along motion. previous is the list that the previous call
     * of a loop returned, or 0; the caller deletes it (SlideSphereThroughCollision). The meaning
     * of arg8 is unknown: the blocks' test receives its negation, and the probes' test receives
     * previous only when it is set. */
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_80021934(const UnkSphere_80021C04 *sphere, Vector3 *motion, int flags, int group,
                SonicteamUSA::System::Collision::CollisionResultList *previous,
                UnkProbePredicate predicate, std::intptr_t context, bool arg8);
    /* The hit along segment that is nearest to its start, as a new result that the caller deletes,
     * or 0. */
    SonicteamUSA::System::Collision::CollisionResult *
    fn_80021E24(const Sonicteam::System::Geometry::Line *segment, int flags, int group,
                UnkProbePredicate predicate, std::intptr_t context);
    /* The movement along the hit's face normal that takes a sphere of the given radius at center
     * out of the surface it touches (behaviour inferred from its body). */
    Vector3 fn_8001E858(UnkProbeHit_8001E9BC *hit, const Vector3 *center, float radius);

    /* The tests of one block's world, which the queries above call for each block (see their
     * definitions). */
    SonicteamUSA::System::Collision::CollisionResult *
    fn_80021678(RpWorld *rpWorld, const Sonicteam::System::Geometry::Line *segment,
                UnkProbePredicate predicate, std::intptr_t context, float *distance, float length);
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_800215C0(RpWorld *rpWorld, const UnkSphere_80021C04 *sphere, UnkProbePredicate predicate,
                std::intptr_t context, SonicteamUSA::System::Collision::CollisionResultList *hits,
                SonicteamUSA::System::Collision::CollisionResultList *negativeHits);
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_80021480(RpWorld *rpWorld, const UnkSphere_80021C04 *sphere, Vector3 *motion,
                SonicteamUSA::System::Collision::CollisionResultList *previous,
                UnkProbePredicate predicate, std::intptr_t context,
                SonicteamUSA::System::Collision::CollisionResultList *hits, bool arg8);
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_8001EE0C(RpWorld *rpWorld, RwSphere *sphere, RwV3d *motion, UnkProbeList_80023AF0 *arg4,
                SonicteamUSA::System::Collision::CollisionResultList *previous,
                UnkProbePredicate predicate, std::intptr_t context,
                SonicteamUSA::System::Collision::CollisionResultList *hits, bool arg9,
                float radius);
    /* Called by the triangle callback of fn_800215C0. */
    void fn_800201D4(RpIntersection *intersection, RpWorldSector *sector,
                     RpCollisionTriangle *triangle, float distance);
};

/* Instance() and Create() are kept in Game/fn_8001E858.cpp's object (USA (GUPE8P) 0x80020D40 and
 * 0x80020D74), the first file in the link that calls them; the copies the other callers compile are
 * discarded by the linker. */
typedef Sonicteam::System::Singleton<UnkWorld_80020D40,
                                     Sonicteam::System::CreateStatic<UnkWorld_80020D40> >
    ProbeWorldSingleton;

extern "C" {
void fn_8001E9F8(SonicteamUSA::System::Collision::CollisionResultList *hits);
/* Solves inPlane = e1 * t1 + e2 * t2 for a point in the plane with normal n (defined in
 * fn_8001E858.cpp; behaviour from its body). */
extern "C" void fn_80020F48(const Vector3 *e1, const Vector3 *e2, const Vector3 *inPlane,
                            const Vector3 *normal, float *t1, float *t2);

/* The two triangle tests of fn_8001EE0C (signatures inferred from its calls and from how the
 * callees read their arguments; the meanings of list and of the trailing arguments, which come
 * from fn_8001EE0C's caller, are unknown). list may be null: fn_800221A8 tests it before walking
 * it (fn_80023AF0, USA (GUPE8P) 0x800224F8), and fn_80024AC8 walks it the same way (0x80024BE8).
 * fn_8001EE0C calls fn_800221A8 while the sphere moves and fn_80024AC8, with the motion it
 * started with, once it rests. Both return whether the sphere meets the triangle with corners
 * corners[0..2] and fill contact, distance, kind (an edge or a corner for the cases that
 * fn_8001EE0C builds a direction for) and index (which fn_8001EE0C sets to -1 first). sphere points
 * to const: both read the centre ahead of stores to their local vectors (0x80024B34-0x80024B48
 * before 0x80024B54), which the compiler does only for a parameter that points to const. */
bool fn_800221A8(const RwSphere *sphere, RwV3d *motion, RwV3d **corners, RwV3d *contact,
                 float *distance, UnkProbeHitKind_8001E9E8 *kind, int *index,
                 UnkProbeList_80023AF0 *list, float radius,
                 SonicteamUSA::System::Collision::CollisionResultList *arg9, bool arg10);
bool fn_80024AC8(const RwSphere *sphere, RwV3d **corners, RwV3d *contact, float *distance,
                 UnkProbeHitKind_8001E9E8 *kind, int *index, UnkProbeList_80023AF0 *list,
                 SonicteamUSA::System::Collision::CollisionResultList *arg7, float radius,
                 RwV3d *motion, bool arg9, bool arg10);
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

inline UnkProbeHitPart_8001E9E8::UnkProbeHitPart_8001E9E8(const Vector3 &point,
                                                          const Vector3 &normal,
                                                          UnkProbeHitKind_8001E9E8 kind, int index,
                                                          int arg4, const Vector3 &faceNormal,
                                                          float distance, float separation)
    : m_point(point), m_distance(distance), m_separation(separation), m_normal(normal),
      m_faceNormal(faceNormal), m_kind(kind), m_index(index), field_0x34(arg4) {}

inline UnkProbeHitPart_8001E9E8::UnkProbeHitPart_8001E9E8()
    : m_kind(PROBE_HIT_FACE), m_index(-1), field_0x34(1) {}

#endif
