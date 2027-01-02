#ifndef GAME_COMMON_TARGET_H
#define GAME_COMMON_TARGET_H

#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
class TargetManager;

/* Target (class name from the RTTI record at 0x805E8D78, with no bases): the 0x38-byte object that
 * Create makes. Gadgets keep it in a shared_ptr and move it with their position. Its constructors
 * (0x801E7490, 0x801E752C) set the vtable at 0x8053DBA8 and initialise the position, m_direction,
 * m_range, m_facingLimit, the character pointer and the flag word. */
class Target {
  public:
    /* Bits of m_flags. Vacuum is an original name: the North American Xbox release prints
     * "Status::Vacuum must not be set on a Target without CharInfo", in Japanese (0x26D760 and
     * 0x273310). That Status belongs to Target is inferred, and the other names come from the code
     * that tests the bits. */
    struct Status {
        enum {
            Enabled = 0x1,     /* TargetManager::CreateSearchList takes no others */
            Directional = 0x2, /* usable only from the side of m_direction (KeepFacing) */
            LightDash = 0x8,   /* rings: the light dash */
            ItemBox = 0x10,    /* item boxes: NPCs run to them as to rings (NpcSonicType) */
            PickUp = 0x20,     /* the player can pick the object up */
            TurnOver = 0x40,   /* the player can turn the object over */
            Vacuum = 0x80,     /* the vacuum weapons (USA (GUPE8P) 0x80239604) */
            Magnet = 0x100,    /* the magnet barrier */
            Homing = 0x400,    /* the homing attack */
            Weapon = 0x800,    /* all weapons that aim */
            Lockon = 0x1000,   /* only the lock-on weapons */
            /* The player looks at the target. The constructors set it with LightDash, Homing,
             * Weapon or Lockon. */
            LookAt = 0x2000,
            /* The side that the target is on, after the groups of the enemies. The player and the
             * NPCs except Doom's Eye and the Egg Monitor have GroupGun as well. The constructors
             * set GroupNone when no other side is given. */
            GroupNone = 0x8000,
            GroupGun = 0x10000,
            GroupBk = 0x20000,
            GroupEgg = 0x40000,
            GroupPlayer = 0x80000,
            GroupMask = 0xF8000,
            /* Places where the NPCs of the Hero or the Dark mission go. */
            HeroMission = 0x200000,
            DarkMission = 0x400000,
            Registered = 0x800000 /* in the target manager's list */
        };
    };

    /* Creates a target with these flags, enters it in the target manager and returns it. The second
     * form keeps the character info in m_info. The names of Create, Release and IsEnabled are
     * inferred; the North American Xbox release calls them without an object (0x5F920, 0x5F9F0,
     * 0x182400, 0x5FAD0). */
    static boost::shared_ptr<Target> Create(int flags);
    static boost::shared_ptr<Target> Create(const boost::weak_ptr<CharInfo> &info, int flags);
    /* Resets the shared pointer; many gadgets call it from their destructors. */
    static void Release(boost::shared_ptr<Target> &target);
    /* Whether the target exists and has Status::Enabled. An existing target is used without a null
     * test. */
    static bool IsEnabled(const boost::weak_ptr<Target> &target);
    /* The deleter of the shared pointers that Create returns: deletes the target and removes it
     * from the target manager (name inferred). */
    static void Delete(Target *target);

    Target(int flags);
    Target(const boost::weak_ptr<CharInfo> &info, int flags);
    /* The vtable slots in their original order: 0x801E73EC, then the destructor 0x801E7434.
     * GetClosestPoint returns the point of the target that is closest to the given one (name
     * inferred). A Target is a point, so its body returns a copy of the position and does not use
     * the argument; LineTarget's override (0x801E2C4C) passes it on to GetClosestPointOnSegment.
     * The callers pass their own position, as Weapon::Bullet::Homing::AdvanceMotion does with the
     * bullet's (0x800575A0). The pointer form and the const are inferred. */
    virtual Vector3 GetClosestPoint(const Vector3 *point);
    virtual ~Target();

    /* Returns a copy of m_position (name inferred). This and SetDirection are members in the North
     * American Xbox release (0x5F610, 0x5F650). */
    Vector3 GetPosition() const;
    /* Stores direction and sets Status::Directional (name inferred). The reference is inferred (the
     * bytes pass an address). Observed: DevilDoomCtrlUnit_AdjustEye's motion callback
     * (0x8030A04C-0x8030A07C) builds the vector after reading the target from its list, as for a
     * temporary passed by reference; a named vector built before the call reads them the other way
     * round. */
    void SetDirection(const Vector3 &direction);
    /* Name inferred. The function belongs in the header: the only copy in the image (USA (GUPE8P)
     * 0x800CCE38) stands in the first file that calls it, FleetHolder.cpp, and the North
     * American Xbox release writes it out where it is called (as at 0x1C207C). The reference is
     * inferred (the code is that of a pointer parameter). */
    void SetPosition(const Vector3 &position) {
        m_position = position;
    }

    /* Matching workaround: inferred inline members (names inferred). Called as a statement, or as
     * the whole condition of an if, they leave the smart pointer's operator-> a call, as the
     * original does (its copy is at USA (GUPE8P) 0x8006092C; most of its callers read the word at
     * 0x30 through it); a plain access to the member expands the operator in place. The PS2 release
     * (SLUS-21261) has the same calls, for example in the Heavy Dog's rocket launcher (0x51C6DC to
     * 0x51C740). Other callers in the game set, clear and test several bits of this word
     * (inferred), so the members take a mask. Revisit when a release with a copy turns up. */
    void SetFlags(u32 mask) {
        m_flags |= mask;
    }
    void ClearFlags(u32 mask) {
        m_flags &= ~mask;
    }
    bool TestFlags(u32 mask) const {
        return (m_flags & mask) != 0;
    }
    /* Whether Status::Enabled is set. Matching workaround: that this is a function of its own is
     * inferred, too. The PS2 release makes a bool of this test before it branches on it (0x51C6EC),
     * but not of the tests for other flags (0x3925D8 in LightDash::CanInitialize, for example). Its
     * compiler does that for a conditional expression and not for a comparison with 0. Revisit with
     * the functions above. */
    bool IsEnabled() const {
        return (m_flags & Status::Enabled) ? true : false;
    }
    /* Returns the character info (name inferred). The PS2 release (SLUS-21261) has a copy
     * (0x4474E0), which it calls where the result is the argument of another inline function, as in
     * the turn over's CanInitialize (0x44A17C). */
    const boost::weak_ptr<CharInfo> &GetInfo() const {
        return m_info;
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
    /* 0x04 */ float m_distanceSquared; /* set by TargetSearchList::KeepInRange */
    /* 0x08 */ Vector3 m_position;
    /* 0x14 */ Vector3 m_direction; /* (0, 0, -1) from ctors; set by SetDirection */
    /* The distance within which the player can use the target; no limit when it is negative. */
    /* 0x20 */ float m_range;                    /* -1.0f from the constructors */
    /* 0x24 */ float m_facingLimit;              /* minimum dot product with Status::Directional */
    /* 0x28 */ boost::weak_ptr<CharInfo> m_info; /* Set by 0x801E7490 (name inferred). */
    /* 0x30 */ u32 m_flags;                      /* bits of Status (name inferred) */
    /* 0x34 */ u8 field_0x34[0x38 - 0x34];       /* Unrecovered. */
};
CHECK_SIZEOF_GC(Target, 0x38);
CHECK_SIZEOF_PS2(Target, 0x50);
CHECK_OFFSETOF_GC(Target, m_position, 0x8);
CHECK_OFFSETOF_GC(Target, m_direction, 0x14);
CHECK_OFFSETOF_GC(Target, m_range, 0x20);
CHECK_OFFSETOF_GC(Target, m_facingLimit, 0x24);
CHECK_OFFSETOF_GC(Target, m_info, 0x28);
CHECK_OFFSETOF_GC(Target, m_flags, 0x30);

#endif
