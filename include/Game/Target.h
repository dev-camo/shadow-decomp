#ifndef GAME_TARGET_H
#define GAME_TARGET_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
class UnkTargetManager_80060058;

/* Target (class name from the RTTI record at 0x805E8D78, with no bases): the 0x38-byte object that
 * fn_801E72DC creates. Gadgets keep it in a shared_ptr and move it with their position. Its
 * constructors (0x801E7490, 0x801E752C) set the vtable at 0x8053DBA8 and initialise the position,
 * m_direction, m_range, m_facingLimit, the character pointer and the flag word. */
class Target {
  public:
    /* Bits of m_flags. A vacuum weapon finds its targets by this one (USA (GUPE8P) 0x80239604), and
     * the North American Xbox release prints there "Status::Vacuum must not be set on a Target
     * without CharInfo", in Japanese (0x26D760 and 0x273310). That Status belongs to Target is
     * inferred. */
    struct Status {
        enum { Vacuum = 0x80 };
    };

    Target(int flags);
    Target(const boost::weak_ptr<CharInfo> &info, int flags);
    /* The vtable slots in their original order: 0x801E73EC, then the destructor 0x801E7434.
     * fn_801E73EC returns a copy of the position (behaviour inferred from its body; name unknown).
     * Target's body does not use the point; LineTarget's override (0x801E2C4C) passes it on to
     * GetClosestPointOnSegment as the point to compare with its segment, and fn_8005751C forwards
     * the bullet's motion position to this slot (0x800575A0). The pointer form and the const are
     * inferred. */
    virtual Vector3 fn_801E73EC(const Vector3 *point);
    virtual ~Target();

    /* Matching workaround: these inline members stand for an unknown original accessor. Called as
     * a statement, an inline member leaves the smart pointer's operator-> out of line, as the
     * original does (its copy is at 0x8006092C; most of its callers read the word at 0x30 through
     * it); a plain field access expands the operator in place. TestFlags is the same stand-in for
     * a test used as the whole condition of an if. Other callers in the game set, clear and test
     * several bits of this word (inferred), so the members take a mask. Revisit when the original
     * accessor is identified. Names inferred from what they do. */
    void SetFlags(u32 mask) {
        m_flags |= mask;
    }
    void ClearFlags(u32 mask) {
        m_flags &= ~mask;
    }
    bool TestFlags(u32 mask) const {
        return (m_flags & mask) != 0;
    }
    /* Returns the flag word (name inferred). EggPierrot calls it out of line (its weak copy is
     * USA (GUPE8P) 0x8028A380) to set 0x800 on the first target. */
    u32 GetFlags() const {
        return m_flags;
    }
    /* Matching workaround: the same kind of stand-in for m_range, which SuctionPillar's
     * constructor and the code at 0x80104E20 store through an out-of-line operator->; a direct
     * store to the member expands the operator in place and changes SuctionPillar's constructor.
     * Revisit with the accessors above. Name inferred from what it does. */
    void SetRange(float value) {
        m_range = value;
    }
    /* Matching workaround: SlotSwitch sets the limit through an out-of-line operator->
     * (USA 0x8032F848). In IsNotFacing (0x801E9014), reading the field directly makes MWCC
     * compare before releasing the target. With the getter it saves both floats across the
     * release. Both names are inferred. Revisit when the original accessors are known. */
    void SetFacingLimit(float value) {
        m_facingLimit = value;
    }
    float GetFacingLimit() const {
        return m_facingLimit;
    }
    /* Matching workaround: the same kind of stand-in for a store of the whole flag word, which the
     * RING gadget makes through an out-of-line operator-> (0x801125B8, 0x80112774, 0x80112BD8); a
     * direct store to the member expands the operator in place. Revisit with the accessors above.
     * Name inferred from what it does. */
    void SetFlagWord(u32 flags) {
        m_flags = flags;
    }

    /* The target monitor of the E3 2005 prototype (G9SJ8P, 0x80242744) prints the members from 0x08
     * to 0x24 as "Pos", "Dir", "Range" and "DirRang" and m_flags as "Status"; the names m_direction
     * and m_range are inferred from these labels. */
    /* 0x04 */ float field_0x4;     /* Squared distance (see TargetSearchList) */
    /* 0x08 */ Vector3 m_position;  /* fn_800CCE38 sets it (name inferred) */
    /* 0x14 */ Vector3 m_direction; /* (0, 0, -1) from ctors; set by fn_801E73B0 */
    /* The distance within which the player can use the target; no limit when it is negative. */
    /* 0x20 */ float m_range;                    /* -1.0f from the constructors */
    /* 0x24 */ float m_facingLimit;              /* Minimum dot product when bit 1 is set */
    /* 0x28 */ boost::weak_ptr<CharInfo> m_info; /* Set by 0x801E7490 (name inferred). */
    /* 0x30 */ u32 m_flags;                      /* Bit flags (name inferred). */
    /* 0x34 */ u8 field_0x34[0x38 - 0x34];       /* Unrecovered. */
};
CHECK_SIZEOF(Target, 0x38);
CHECK_OFFSETOF(Target, m_position, 0x8);
CHECK_OFFSETOF(Target, m_direction, 0x14);
CHECK_OFFSETOF(Target, m_range, 0x20);
CHECK_OFFSETOF(Target, m_facingLimit, 0x24);
CHECK_OFFSETOF(Target, m_info, 0x28);
CHECK_OFFSETOF(Target, m_flags, 0x30);

/* Target-manager registration and cleanup helpers (USA 0x801E7AF4 and 0x801E7A20; C++ linkage
 * avoids regional placeholder-name collisions in GUPJ8P/GUPP8P). */
void fn_801E7AF4(UnkTargetManager_80060058 *manager, boost::shared_ptr<Target> target);
void fn_801E7A20(UnkTargetManager_80060058 *manager);

extern "C" {
/* True when weak is not expired and bit 0 of the locked target's m_flags is set (behaviour from
 * its body). Requires a non-expired weak pointer to lock to a non-null Target (the live path
 * dereferences weak.lock() unconditionally). */
bool fn_801E7094(const boost::weak_ptr<Target> &weak);
/* Returns a copy of target->m_position (requires non-null target). */
Vector3 fn_801E7410(const Target *target);
/* Creates the object (the meaning of the argument is unknown; the Chao and Cream gadgets pass
 * 0x2000, CircusBall and Spring 0x400 and PowerDeviceNaked 0x2800). */
boost::shared_ptr<Target> fn_801E72DC(int arg0);
/* Copies position into the object's position at 0x8 (behaviour inferred from its body). The
 * reference is inferred (the code is that of a pointer parameter). Observed: the ESCAPE_PLANE
 * gadget passes a vector built from a frame's position that sits at r1+0x8, below its named
 * locals (0x8025592C). That placement fits a temporary passed by reference, but a named vector
 * passed by pointer compiles the same, so the temporary is inferred as well. */
void fn_800CCE38(Target *object, const Vector3 &position);
/* Resets the shared pointer (its body only calls shared_ptr<Target>::reset; CircusBall and Spring
 * call it from their destructors). */
void fn_801E7108(boost::shared_ptr<Target> &object);
/* Creates an object for the character info (the number is not understood; Coaster passes 0x2000,
 * ArkCannon 0xA400 and 0x8800, and BombingWall 0xA000). */
boost::shared_ptr<Target> fn_801E7128(const boost::weak_ptr<CharInfo> &info, int arg1);
/* Copies vector to the object's 0x14 (with the vector's assignment operator, 0x800091D0) and sets
 * bit 1 of m_flags to enable the facing test. The reference is inferred (the bytes pass
 * an address). Observed: DevilDoomCtrlUnit_AdjustEye's motion callback
 * (0x8030A04C-0x8030A07C) builds the vector after reading the target from its list, as for a
 * temporary passed by reference; a named vector built before the call reads them the other
 * way round. */
void fn_801E73B0(Target *object, const Vector3 &vector);
}

#endif
