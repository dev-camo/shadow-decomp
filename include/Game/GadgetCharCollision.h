#ifndef GAME_GADGETCHARCOLLISION_H
#define GAME_GADGETCHARCOLLISION_H

/* Matching workaround: <vector> comes before boost/function.hpp. In Game/GadgetCharCollision.cpp
 * the original emits function1's call operator (USA (GUPE8P) 0x8015CB14) after the vector code it
 * instantiates; with boost/function.hpp first the call operator comes before the vector's insert,
 * as it does in no matched unit that reaches <vector> first (WeaponLockonBase). Revisit if the
 * original include order of these headers is found. */
#include <utility>
#include <vector>
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
class GadgetModelInfo;
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
namespace Collision {
class CollisionResultList;
} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

/* What a collision callback receives (class name from RTTI; GadgetColliDetectArgs derives from it
 * at offset 0). */
class ColliDetectArgs {
  public:
    /* Inline: the constructions at 0x80112AFC-0x80112B20, in GadgetColliDetectArgs's constructor
     * (0x8015C0A4), in the Door gadget's IsTouched and in the NOBI_KUSA gadget's UpdateBody
     * (0x8014C108) store the vtable and clear both members in place. */
    ColliDetectArgs() : m_hits(0), field_0x4(0) {}

    /* 0x00 */ SonicteamUSA::System::Collision::CollisionResultList *m_hits;
    /* GadgetModelInfo::fn_80162FB0 stores its own address here (0x80163064); fn_8015BE9C and the
     * other known constructions leave it 0. */
    /* 0x04 */ GadgetModelInfo *field_0x4;
    /* 0x08: vtable */
    /* Inline: GadgetColliDetectArgs's destructor (0x8015C048), the Door gadget's IsTouched and
     * the NOBI_KUSA gadget's UpdateBody (at the end of the scope) restore the vtable in place;
     * 0x80112C74 is an out-of-line copy. */
    virtual ~ColliDetectArgs() {}
};
CHECK_OFFSETOF(ColliDetectArgs, m_hits, 0x0);
CHECK_OFFSETOF(ColliDetectArgs, field_0x4, 0x4);
CHECK_SIZEOF(ColliDetectArgs, 0xC);

/* GadgetModelInfo's collision callbacks (fn_80162FB0 calls them with a ColliDetectArgs it builds
 * on its stack). */
typedef boost::function1<void, ColliDetectArgs &> ColliDetectCallback;
CHECK_SIZEOF(ColliDetectCallback, 0xC);

/* The class of GadgetModelInfo's three collision callback members (placeholder name after its
 * assignment, 0x800D0B64, USA (GUPE8P): the binary does not name it). The same pattern as
 * UnkCallbackSlot_800F5980 below: its constructor (0x80163F38) only runs function1's default
 * constructor, and its destructor (0x80163A28) only destroys the function1 at offset 0, passing -1
 * as for a member, so the function1 is its one member. Game/GadgetModelInfo.cpp keeps those two
 * copies right after the GadgetModelInfo destructor and constructors, their first users, and the
 * two calls below after its update, their only user. */
class UnkCallbackSlot_800D0B64 {
  public:
    UnkCallbackSlot_800D0B64() {}
    ~UnkCallbackSlot_800D0B64() {}

    /* Assigns callback to the member and returns the slot (0x800D0B64, which calls function1's own
     * assignment at 0x800D0B94 with the slot as this; behaviour inferred). The gadgets assign a
     * temporary function1 they build from a boost::bind expression. Out of line in the original:
     * Game/FleetHolder.cpp keeps the copy, followed by function1's assignment. */
    UnkCallbackSlot_800D0B64 &operator=(const ColliDetectCallback &callback) {
        m_callback = callback;
        return *this;
    }

    /* True when no callback is set (0x801633CC; name inferred). */
    bool IsEmpty() const {
        return m_callback.empty();
    }
    /* Calls the callback with args when one is set (0x801633A0; name inferred). The update tests
     * IsEmpty first, so the test here is repeated there. */
    void Call(ColliDetectArgs &args) {
        if (!m_callback.empty()) {
            m_callback(args);
        }
    }

    /* 0x00 */ ColliDetectCallback m_callback;
};
CHECK_SIZEOF(UnkCallbackSlot_800D0B64, 0xC);

/* What the handle target passes to its callbacks (class name from RTTI, whose base list names
 * ColliDetectArgs at offset 0). fn_8015BE9C builds one on its stack: the constructor (0x8015C0A4)
 * stores the base's vtable, clears both members and stores the class's own vtable (0x8052AF0C),
 * and 0x8015C048 is the virtual destructor. Neither touches a byte past the base, so no member of
 * its own is assumed (inferred). */
class GadgetColliDetectArgs : public ColliDetectArgs {
  public:
    virtual ~GadgetColliDetectArgs() {}
};
CHECK_SIZEOF(GadgetColliDetectArgs, 0xC);

/* The handle target's callbacks, a separate instantiation from ColliDetectCallback: the original
 * has two copies of function1's members (the call operator at 0x801656F0 and 0x8015CB14, the
 * destructor at 0x800D0CEC and 0x800F5B08) and of the list1 subscript of the bound calls
 * (0x800D05D0 and 0x800F5238). GadgetModelInfo and the gadgets that set its callbacks use the
 * first copies, the handle target and the gadgets that set its callbacks the second, and
 * fn_8015BE9C, which calls the handle target's callbacks, passes them a GadgetColliDetectArgs. */
typedef boost::function1<void, GadgetColliDetectArgs &> GadgetColliDetectCallback;
CHECK_SIZEOF(GadgetColliDetectCallback, 0xC);

/* The class of GadgetCharCollision's callback members (placeholder name: the binary does not name
 * it). Its constructor (0x8015C378) only runs function1's default constructor, and its destructor
 * (0x8015C16C) only destroys the function1 at offset 0, passing -1 as for a member: the function1
 * is its one member. Both are inline: Game/GadgetCharCollision.cpp keeps their copies right after
 * the GadgetCharCollision constructor and destructor, their first users. */
class UnkCallbackSlot_800F5980 {
  public:
    UnkCallbackSlot_800F5980() {}
    ~UnkCallbackSlot_800F5980() {}

    /* True when no callback is set (0x8015C030; name inferred). */
    bool IsEmpty() const {
        return m_callback.empty();
    }
    /* Calls the callback with args when one is set (0x8015C004; name inferred). fn_8015BE9C tests
     * IsEmpty first, so the test here is repeated there. */
    void Call(GadgetColliDetectArgs &args) {
        if (!m_callback.empty()) {
            m_callback(args);
        }
    }

    /* Assigns callback to the member and returns the slot (0x800F5980; behaviour inferred).
     * Game/CatchStick.cpp keeps the copy after its constructor, the first caller. */
    UnkCallbackSlot_800F5980 &operator=(const GadgetColliDetectCallback &callback) {
        m_callback = callback;
        return *this;
    }

    /* 0x00 */ GadgetColliDetectCallback m_callback;
};
CHECK_SIZEOF(UnkCallbackSlot_800F5980, 0xC);

/* The 0x40-byte object that fn_8015B8C4 creates and returns in a shared pointer; many gadgets call
 * fn_8015B8C4, the entrance among them. The class name comes from the RTTI of that pointer's
 * counter, boost::detail::sp_counted_base_impl<GadgetCharCollision *,
 * boost::checked_deleter<GadgetCharCollision>> (string at USA (GUPE8P) 0x804C2458, vtable at
 * 0x8052AF24), whose dispose deletes the object through this class's destructor. Each frame,
 * fn_8015BE9C passes the probe's hits to the callbacks (behaviour inferred): while the probe has
 * hits of a character type that is not ignored it calls field_0xC once (setting bit 2 of the
 * flags) and field_0x0 every time, and once the hits are gone it calls field_0x18 and clears
 * bit 2. */
class GadgetCharCollision {
  public:
    /* Constructs the members, stores probe and clears the flags and the timer (0x8015C228). */
    GadgetCharCollision(boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe);
    /* Clears the ignored types and, when there is a probe, passes it to fn_800C78B0 with the world
     * object of WorldSingleton before the members are destroyed (0x8015C0CC). */
    ~GadgetCharCollision();

    /* Matching workaround: as in Effect::System::EffectElement::ClearFlags, calling this inline
     * keeps the smart pointer's operator-> out of line, as in the original. The original accessor is
     * unknown. Revisit when it is identified.
     *
     * Clears the bits of mask in the flags word (name inferred). */
    void ClearFlags(u32 mask) {
        m_flags &= ~mask;
    }

    /* Sets the bits of mask in the flags word (name inferred). Called through this inline, the
     * smart pointer's operator-> stays out of line, as in the original. */
    void SetFlags(u32 mask) {
        m_flags |= mask;
    }

    /* Suspends the processing of the probe for time (name inferred). While bit 0 or bit 1 of the
     * flags is set, fn_8015BE9C skips the probe's hits; while bit 0 is set it counts the float at
     * 0x30 down by its dt and clears bit 0 when it runs out. The Coaster gadget passes 0.4. */
    void SuspendProbe(float time) {
        m_flags |= 1;
        field_0x30 = time;
    }

    /* 0x00 */ UnkCallbackSlot_800F5980 field_0x0;
    /* 0x0C */ UnkCallbackSlot_800F5980 field_0xC;
    /* 0x18 */ UnkCallbackSlot_800F5980 field_0x18;
    /* 0x24 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* 0x2C */ u32 m_flags;
    /* 0x30 */ float field_0x30; /* the time left of the suspension (inferred) */
    /* The character types whose hits are ignored: each pair holds the values of a character
     * info's words at 0x5C and 0x50 (fn_8015BDC4 adds one; fn_8015BB28 tests the hits). */
    /* 0x34 */ std::vector<std::pair<s32, s32> > field_0x34;
};
CHECK_OFFSETOF(GadgetCharCollision, field_0x18, 0x18);
CHECK_OFFSETOF(GadgetCharCollision, m_probe, 0x24);
CHECK_OFFSETOF(GadgetCharCollision, m_flags, 0x2C);
CHECK_OFFSETOF(GadgetCharCollision, field_0x34, 0x34);
CHECK_SIZEOF(GadgetCharCollision, 0x40);

/* What the walks below that take a callback call for each character info they take from the hits
 * (name inferred). context is the pointer the caller passed to the walk, forwarded unchanged
 * without being read; each callback interprets it as its caller intends, or ignores it. */
typedef void (*ColliHitCallback)(boost::shared_ptr<CharInfo> hit, void *context);

extern "C" {
/* Calls callback with the character infos taken from the hits of args whose fn_80078B4C (vtable
 * offset 0x28) returns true, passing context through (behaviour inferred). Only hits whose
 * collision object and character info still lock are tested, and callback runs only when it is
 * not null. */
void fn_8015AA84(ColliDetectArgs *args, ColliHitCallback callback, void *context);
/* Calls callback with each character info taken from the hits of args whose fn_80078B44 reports
 * true, passing context through (behaviour inferred; fn_8015AA84 makes the same walk, with the
 * same lock and null-callback conditions, with fn_80078B4C). */
void fn_8015AE44(ColliDetectArgs *args, ColliHitCallback callback, void *context);
/* Wraps a probe in a new GadgetCharCollision (behaviour inferred). */
boost::shared_ptr<GadgetCharCollision>
fn_8015B8C4(boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe);
/* Calls the probe's slot 26 when target has a probe (behaviour from its body). */
void fn_8015BE64(GadgetCharCollision *target);
/* True when every hit in hits whose collision object and character info still lock belongs to one
 * of target's ignored types (behaviour from its body); hits must not be null. */
bool fn_8015BB28(GadgetCharCollision *target,
                 SonicteamUSA::System::Collision::CollisionResultList *hits);
/* The per-frame update described at GadgetCharCollision (behaviour inferred). While bits 0 and 1
 * of the flags are clear the probe is read without a null check; the null test in the body is on
 * the probe's hit list, which a live probe always has. */
void fn_8015BE9C(GadgetCharCollision *target, float dt);
/* Adds the character type (arg0, arg1) to target's ignored types (behaviour from its body; the Fan
 * gadget passes 1 and 2, the WatchCamera 2 and 1). */
void fn_8015BDC4(GadgetCharCollision *target, int arg0, int arg1);
/* True when one of the hits of args whose collision object and character info still lock belongs
 * to a character info whose fn_80078B4C reports true (behaviour inferred; the counterpart of
 * fn_8015D2EC in UnkWorld_80021B08.h for the next virtual function, taking the collision
 * callback's arguments). */
bool fn_8015AC84(ColliDetectArgs &args);
/* The same as fn_8015AC84 except for the filter: true when one of the hits belongs to a character
 * info whose fn_80078B2C (vtable offset 0x18) reports true (behaviour inferred). */
bool fn_8015B1C4(ColliDetectArgs &args);
/* The same as fn_8015AA84 except for the filter: callback runs only for the character infos whose
 * fn_80078B2C (vtable offset 0x18) returns true, where fn_8015AA84 tests fn_80078B4C (0x28); what
 * that function reports is not recovered (behaviour inferred; the CircusBall, DashPanel, DashRing,
 * JumpBoard, LongSpring and Spring gadgets pass their hit callbacks to it). */
void fn_8015B004(ColliDetectArgs *args, ColliHitCallback callback, void *context);
/* The same as fn_8015B004 except for the filter: callback runs only for the hits whose collision
 * object and character info still lock and whose character info's fn_80073634 (vtable offset
 * 0x2C) returns true, and only when callback is not null (behaviour inferred from its body; the
 * HEALING_UNIT gadget's blast passes its hit callback to it). */
void fn_8015B384(ColliDetectArgs *args, ColliHitCallback callback, void *context);
/* True when one of the hits of args whose collision object and character info still lock belongs
 * to a character info whose word at 0x5C equals arg1 and whose word at 0x50 equals arg2; no
 * virtual filter function is tested (behaviour inferred from its body). The reference and the s32
 * arguments are inferred. */
bool fn_8015B544(ColliDetectArgs &args, s32 arg1, s32 arg2);
/* For each hit of args whose collision object and character info still lock, calls callback
 * (when it is not null) with that character info and context if the character info's word at
 * 0x5C equals value; no virtual filter function is tested (behaviour inferred from its body; the
 * CAGE gadget passes 4, and the CAPTURE_CAGE gadget passes 3 (call at 0x800F3570)). The void
 * return and the s32 value are inferred. */
void fn_8015B70C(ColliDetectArgs *args, ColliHitCallback callback, void *context, s32 value);
}

#endif
