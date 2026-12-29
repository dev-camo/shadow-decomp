#ifndef GAME_COLLISIONRESULT_H
#define GAME_COLLISIONRESULT_H

#include "Game/CollisionDetail.h"
#include "Game/RangeBase.h"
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
     * RunAttackCallbacks copies it into m_attackerRange or m_defenderRange of the callbacks'
     * parameter. */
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

inline CollisionResult::CollisionResult(SonicteamUSA::System::Range::RangeBase *range,
                                        UnkProbeHit_8001E9BC *hit, Range::RangeBase *arg2)
    : field_0x8(arg2), field_0xC(range), field_0x10(0), hit(hit) {}

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

#endif
