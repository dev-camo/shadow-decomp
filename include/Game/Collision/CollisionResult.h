#ifndef GAME_COLLISION_COLLISIONRESULT_H
#define GAME_COLLISION_COLLISIONRESULT_H

#include "Game/Collision/CollisionDetail.h"
#include "Game/Collision/RangeBase.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace SonicteamUSA {
namespace System {
namespace Collision {

/* A result of a collision query: one node of a CollisionResultList (class name from the type name
 * boost::detail::sp_counted_base_impl<SonicteamUSA::System::Collision::CollisionResult *,
 * boost::checked_deleter<SonicteamUSA::System::Collision::CollisionResult>> at 0x804CEB10 in USA
 * (GUPE8P), which the type info at 0x805E86C4 references; that type info heads the counter vtable
 * at 0x8053C0E4, whose dispose slot (0x801C4BE4) deletes through this class's destructor). The
 * names of its members are inferred. */
class CollisionResult {
  public:
    enum Flag {
        /* The node came from the heap, not from the pool. */
        FROM_HEAP = 1,
        /* The node is the end marker of a list and owns neither a range nor a hit. Only the list's
         * constructor sets this flag (USA (GUPE8P) 0x8002710C). */
        END_MARKER = 2
    };

    /* Takes a node from CollisionResultPool, or uses the heap when only the reserve node remains.
     * The heap allocation must succeed. It writes the links and m_detail without a null check (USA
     * (GUPE8P) 0x80026518). Delete unlinks the node and returns it according to FROM_HEAP
     * (0x80026430). */
    static void *operator new(size_t size);
    static void operator delete(void *block);

    /* Pool storage and end markers. An inline function: its copy (USA (GUPE8P) 0x80027134) stands
     * behind its first caller in the file, the list's constructor, and in the PS2 release
     * (SLUS-21261 0x2C1090) behind the pool's constructor, while the list's has it expanded there.
     * Only m_targetPointer, m_detail and the weak pointer are cleared in the original. The node
     * allocator supplies the links and flags for individual allocations. */
    CollisionResult() : m_targetPointer(0), m_detail(0) {
#ifndef SHADOW_MATCHING
        /* See CollisionResultPool's constructor in CollisionResultList.cpp. Leave the
         * allocator's heap bit intact for end markers. */
        m_range = 0;
#endif
    }
    /* The result for a triangle of the land, for which the callers pass 0 as ownRange
     * (0x8001FBD8). */
    CollisionResult(Range::RangeBase *range, CollisionDetail *detail, Range::RangeBase *ownRange);
    /* The result for a collision object (out-of-line copy at USA (GUPE8P) 0x800C53F0): it keeps a
     * non-owning pointer to target when the object still exists. */
    CollisionResult(boost::weak_ptr<CharaColli::CharaColliBase> target, Range::RangeBase *range,
                    CollisionDetail *detail, Range::RangeBase *ownRange)
        : m_target(target) {
        m_ownRange = ownRange;
        m_range = range;
        m_detail = detail;
        if (!target.expired()) {
            m_targetPointer = target.lock().get();
        } else {
            m_targetPointer = 0;
        }
    }
    /* Releases the owned range and detail under the conditions below, then resets the weak pointer
     * (0x800265A4). */
    ~CollisionResult();

    /* Whether this node is the end marker of a list (name inferred).
     * Matching workaround: an inferred function that no release has a copy of. The list's GetFirst
     * shifts the flag down before it tests it (USA (GUPE8P) 0x80027364), and the North American
     * Xbox release does that in the destructor, too (0x35D63 and 0x35D8C). A direct test of the
     * flag, a bool variable and a function that returns a comparison with 0 all test the bit in its
     * place. Revisit when a copy is found. */
    bool IsEndMarker() const {
        return (m_flags & END_MARKER) ? true : false;
    }
    /* The details of the hit, or 0 when they were not asked for (name inferred from the class). The
     * GameCube releases expand this function everywhere; the PS2 release calls it at SLUS-21261
     * 0x2E1150, among others in GadgetCrash3D.cpp. */
    CollisionDetail *GetDetail() const {
        return m_detail;
    }
    /* The object that was hit (name inferred; USA (GUPE8P) 0x800587A0). */
    boost::weak_ptr<CharaColli::CharaColliBase> GetTarget() const {
        return m_target;
    }
    /* The flags of the range that was hit, or 0 without a range (name inferred; USA (GUPE8P)
     * 0x80026588). */
    u32 GetRangeFlags() const;
    /* The two parts of the range's flags: the low 28 bits and the number in the high 4 bits, the
     * kind of the surface (names inferred; the readers call them attr and kind).
     * Matching workaround: two inferred functions that no release has a copy of. Every function
     * that reads both parts calls GetRangeFlags twice in a row, and SweepSphere in
     * VehicleCharaColli.cpp copies each part through a temporary, as the result of an inline
     * function. With the two expressions in the assignments it has 1,952 bytes instead of 1,960;
     * with a local variable for each it compiles the same as with these functions. Revisit when a
     * copy is found. */
    u32 GetRangeAttr() const {
        return GetRangeFlags() & 0x0FFFFFFF;
    }
    u32 GetSurfaceKind() const {
        return GetRangeFlags() >> 28;
    }

    /* Whether the land was hit, that is whether the range is a triangle (name inferred; the copy at
     * USA (GUPE8P) 0x800F8E88 serves its three callers, ContainerBehavior::ProbeGround among
     * them). */
    bool IsLandHit() {
        return m_range->GetType() == RANGE_TRIANGLE;
    }

    /* 0x00 */ boost::weak_ptr<CharaColli::CharaColliBase> m_target;
    /* When two collision objects meet: the range of the object that has this result. 0 in the
     * results of the queries. */
    /* 0x08 */ Range::RangeBase *m_ownRange;
    /* The range that was hit. The destructor deletes it when the result is no end marker and the
     * range is a triangle of the land (m_targetPointer is 0 and the kind is -1). */
    /* 0x0C */ Range::RangeBase *m_range;
    /* The object of m_target when the result was made, or 0. */
    /* 0x10 */ CharaColli::CharaColliBase *m_targetPointer;
    /* 0x14 */ CollisionDetail *m_detail;
    /* 0x18 */ CollisionResult *m_prev;
    /* 0x1C */ CollisionResult *m_next;
    /* Flag bits */
    /* 0x20 */ u32 m_flags;

  private:
    // Reconstruction safeguard: the destructor destroys the detail of every node but an end marker
    // (USA (GUPE8P) 0x80026628), so a memberwise copy would share the detail and both nodes would
    // destroy it.
    CollisionResult(const CollisionResult &);
    CollisionResult &operator=(const CollisionResult &);
};
/* Both producers allocate 0x24 bytes per node (0x80021890, 0x800C5C3C). */
CHECK_OFFSETOF(CollisionResult, m_prev, 0x18);
CHECK_OFFSETOF(CollisionResult, m_next, 0x1C);
CHECK_OFFSETOF(CollisionResult, m_flags, 0x20);
CHECK_SIZEOF(CollisionResult, 0x24);

inline CollisionResult::CollisionResult(Range::RangeBase *range, CollisionDetail *detail,
                                        Range::RangeBase *ownRange)
    : m_ownRange(ownRange), m_range(range), m_targetPointer(0), m_detail(detail) {}

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

#endif
