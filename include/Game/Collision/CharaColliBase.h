#ifndef GAME_COLLISION_CHARACOLLIBASE_H
#define GAME_COLLISION_CHARACOLLIBASE_H

#include "Game/Collision/CollisionFilter.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/Math/RotateOrder.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
struct ColorARGB;

namespace SonicteamUSA {
namespace System {
namespace Range {
struct RangeDesc;
} // namespace Range

namespace CharaColli {

class CharaColliAttack;

/* CharaColliBase (class name from RTTI, with no bases): the collision object that CharaColliManager
 * creates and that the results of its tests refer to. Its constructor (0x8003797C) stores the
 * vtable at 0x0 and its two halfword arguments at 0x4 and 0x6, constructs the hit list at 0xC, sets
 * m_transformChanged, m_rangesChanged and m_enabled and clears m_wantsHitInfo; the derived classes'
 * own members start at 0x30.
 *
 * The 32 virtual functions are declared in the order of the 0x88-byte vtable at 0x8051CDF0. The
 * slots that the vtable leaves null are pure. Their names are inferred from what the
 * implementations do; UnkSlot27 has none, because the function of the ranges that it calls has none
 * either. The parameter and return types follow the implementations and the callers.
 *
 * A selector picks a range by its id (u32); -2 stands for the first range and -1 for all of them.
 * The selector type u32 is inferred: this class compares selectors with -2 as unsigned words (addis
 * and cmplwi, for example at USA (GUPE8P) 0x8003736C) and CharaColliGeneral compares them with -1
 * the same way (0x800C3360), while CharaColliGeneral's SetRangeFlags compares its int index with -1
 * as a signed word (cmpwi, 0x800C3468). An int compared with an unsigned constant would also give
 * the unsigned compare. */
class CharaColliBase {
  public:
    /* group (CullingGroup) is unsigned: the creator functions zero-extend it (clrlwi) right before
     * they call the constructors of CharaColliBody, CharaColliBodyCharInfo, CharaColliGeneral,
     * CharaColliGeneralCharInfo and CharaColliGeneralBone (0x800C8720, 0x800C8258, 0x800C87FC,
     * 0x800C8328 and 0x800C7FDC in USA (GUPE8P)), and every function between those calls and this
     * constructor passes it on unchanged. It is stored at 0x4 with a halfword store. id is also
     * unsigned: both forms of CharaColliManager::Create pass their u16 parameter on without sign
     * extension (mr), while an s16 parameter emits extsh there. */
    CharaColliBase(u16 group, u16 id);

    /* The number of ranges the object holds (type inferred): CharaColliGeneral returns its halfword
     * at 0x5C (0x800C18BC) and CharaColliBody returns 1 (0x800C07C8); the caller at 0x800C2434 uses
     * the low 16 bits as the bound of a loop over GetRange. */
    virtual u16 GetRangeCount() = 0;
    /* When the object is disabled, sets m_enabled and m_transformChanged and clears m_wasEnabled
     * (0x800378FC, which ignores selector). CharaColliGeneral's implementation (0x800C334C) does
     * the same for a selector of -1. For another selector it enables the range with that id if it
     * is disabled, clears m_wasEnabled and calls UpdateBoundingRadius. */
    virtual void Enable(u32 selector);
    /* Copies m_enabled to m_wasEnabled and clears m_enabled (0x800378E8, which ignores selector).
     * CharaColliGeneral's implementation (0x800C32B0) does the same for a selector of -1. For
     * another selector it disables the range with that id if it is enabled, clears m_wasEnabled and
     * calls UpdateBoundingRadius. */
    virtual void Disable(u32 selector);
    /* A pointer to the object's position (name and behaviour inferred from the CityLaser gadget,
     * which subtracts the nearest point of a segment from the vector it points to). */
    virtual const Vector3 *GetPosition() = 0;
    /* CharaColliBody returns its rotation, the vector that its SetRotation stores (0x800C07D8). */
    virtual const Angle3 *GetRotation() = 0;
    /* Passes x, y and z to GetSize of the selected range and returns the range's type (RangeType),
     * or -1 when there is no such range (0x800375AC). */
    virtual int GetSize(float *x, float *y, float *z, u32 selector);
    /* Returns the selected range's GetCenter, or the zero vector when there is no such range
     * (0x80037418). */
    virtual Vector3 GetRangeCenter(u32 selector);
    /* The order of GetRotation's angles (name inferred); ROTATE_ORDER_XYZ in this class and in
     * CharaColliBaseCharInfo. Defined in the class: its kept copy (0x80028F5C) follows
     * RangeBase::GetOwnerRotateOrder, the first function in the link that calls it, which is where
     * this compiler places the copy of an inline function that a function refers to. */
    virtual RotateOrder GetRotateOrder() {
        return ROTATE_ORDER_XYZ;
    }
    /* The range with the given index (the loop at 0x800C2188 passes indices below GetRangeCount's
     * result; 0x800C20B8 selects that element of its list). The base implementation passes 0 for
     * the selector -2. Derived implementations (for example 0x800C07E8) return a range they hold.
     * This function and the next three are const (inferred): CharaColliGeneral's implementations
     * (0x800C20B8, 0x800C2010, 0x800C1F6C and 0x800C1D38) walk its range list with a second,
     * separate set of out-of-line list and iterator functions, which fit the list's begin() const
     * and end() const, where its other slots use the ones of the non-const begin() and end(). */
    virtual Range::RangeBase *GetRange(int index) const = 0;
    /* The range with the id selector, or 0 when there is none. */
    virtual Range::RangeBase *GetRangeById(u32 selector) const = 0;
    /* The flags of the range with the given index. The Door gadgets pass 0 and hand the result back
     * to SetRangeFlags with bit 0x100 set or cleared; FootingMovable passes each index below
     * GetRangeCount's result (at most 16) and hands the result back with bit 0x100 set. The
     * signature is inferred from those calls. */
    virtual int GetRangeFlags(int index) const = 0;
    /* CharaColliBody returns its range's flags when the range's id equals selector, otherwise 0
     * (0x800C0814). */
    virtual int GetRangeFlagsById(u32 selector) const = 0;
    /* Returns m_boundingRadius (0x80037358). */
    virtual float GetBoundingRadius();
    /* Moves the object to position (behaviour inferred). The reference is inferred from
     * DevilDoomCtrlUnit_Bit's Update, which loads and tests its pointer to the object at USA
     * (GUPE8P) 0x80326ABC, builds the position with GetTranslation at 0x80326AD0 and calls through
     * the same register at 0x80326AE8. A named vector adds a copy, and a named reference reloads
     * the pointer after the call (both measured). */
    virtual void SetPosition(const Vector3 &position) = 0;
    /* Sets the object's rotation (name inferred from RainEffect, which passes its rotation).
     * FallRoad passes the address of an Angle3 built in the call; the bytes do not distinguish a
     * pointer from a reference, and the reference spelling is inferred because it reproduces both
     * callers (named-local pointer forms differ by 8-9 words in ResetFromOwner). */
    virtual void SetRotation(const Angle3 &rotation) = 0;
    /* CharaColliBody (0x800C13EC) and CharaColliGeneral (0x800C31F8) scale their range or ranges
     * (RangeBase::Scale), then call UpdateBoundingRadius and set m_rangesChanged. CityGadget passes
     * its scale parameters (the pointer spelling and const are inferred). */
    virtual void Scale(const Vector3 *scale) = 0;
    /* Sets the object's size (name inferred): TornadoCollision passes its radius as x and 0.0f as y
     * and z, GravityChangeCollision the three half extents of its box. Both pass -2 as the selector
     * (0x800374D0), which is the last parameter in the North American Xbox release (0x366C0). */
    virtual void SetSize(float x, float y, float z, u32 selector);
    /* Passes center to SetCenter of the selected range, then calls UpdateBoundingRadius and sets
     * m_rangesChanged (0x80037360). */
    virtual void SetRangeCenter(const Vector3 *center, u32 selector);
    /* The name is inferred from LightColli, which passes its s_debugColor; no implementation uses
     * the colour. Returns no value (return type inferred): CharaColliGeneral's implementation
     * (0x800C1CB8) reads each of its ranges, uses none of them and sets no return value, and
     * LightColli, which passes color (USA (GUPE8P) 0x801EF258), uses no result. CharaColliBody's
     * (0x800C0A20) calls GetRange for index 0 and ignores color. */
    virtual void SetDebugColor(const ColorARGB &color) = 0;
    /* CharaColliManager::Create passes a weak pointer made from the new object's own shared pointer
     * (0x800C8290-0x800C82A8, 0x800C875C-0x800C8774), and CharaColliBody and CharaColliGeneral hand
     * it to their ranges (name of the parameter inferred). */
    virtual void SetRangeOwner(boost::weak_ptr<CharaColliBase> owner) = 0;
    /* Sets the flags of the range with the given index, or of all ranges for -1. The ElecBarrier
     * gadget passes 0x30302 or 0x30301 (by barrier type) and -1, GravityChangeZone 0x140100 and -1
     * to its zone model's collision object, ElecCircuitColli 0x202 or 0x40000 and -1, and
     * BombServer 0x10302 or 0x50100 and -1. ElecCircuitColli and BombServer create their collision
     * objects with the flags 0x40000 and 0x50100, so they may set the same flags again. The Door
     * gadgets pass the flags that GetRangeFlags(0) returned, with bit 0x100 set or cleared, and -1;
     * FootingMovable passes the flags of each range back with its index, first with bit 0x100 set
     * and later unchanged. */
    virtual void SetRangeFlags(int flags, int index) = 0;
    /* Sets the flags of the range with the id selector (CharaColliBody 0x800C089C,
     * CharaColliGeneral). */
    virtual void SetRangeFlagsById(int flags, u32 selector) = 0;
    /* Tests against a segment (TestLine and TestVerticalLine), a sphere and a sphere moved along
     * motion. CharaColliBody's implementations (0x800C11B8, 0x800C1044, 0x800C0ECC, 0x800C0D20)
     * return null when a non-null filter rejects the filter record built for their range or when
     * the target lies farther away than m_boundingRadius, plus the sphere's radius for TestSphere
     * and twice that radius for SweepSphere; otherwise they return their range if the range's own
     * test of the same name, which receives info, reports a hit, and null if not. The queries of
     * CharaColliManager (IsHit and the Find functions) pass as info the address of one that they
     * constructed (0x8001FF00), a pointer they were given or null, and may pass null as filter and
     * context; none of them calls TestVerticalLine. */
    virtual Range::RangeBase *TestLine(const Sonicteam::System::Geometry::Line *segment,
                                       Collision::CollisionHitInfo *info,
                                       Collision::CollisionFilter filter,
                                       std::intptr_t context) = 0;
    virtual Range::RangeBase *TestVerticalLine(const Sonicteam::System::Geometry::Line *segment,
                                               Collision::CollisionHitInfo *info,
                                               Collision::CollisionFilter filter,
                                               std::intptr_t context) = 0;
    virtual Range::RangeBase *TestSphere(const Sonicteam::System::Geometry::Sphere *sphere,
                                         Collision::CollisionHitInfo *info,
                                         Collision::CollisionFilter filter,
                                         std::intptr_t context) = 0;
    virtual Range::RangeBase *SweepSphere(const Sonicteam::System::Geometry::Sphere *sphere,
                                          Vector3 *motion, Collision::CollisionHitInfo *info,
                                          Collision::CollisionFilter filter,
                                          std::intptr_t context) = 0;
    /* Calls UpdateTransform and then DrawDebug of each range. The name is inferred from UnkSlot27,
     * which does the same with the ranges' UnkSlot15 and then draws the bounding sphere, and from
     * the gadgets that call it next to DrawDebugLine. */
    virtual void DrawDebug() = 0;
    virtual void UnkSlot27() = 0;
    /* At 0x80037920 in the base class. */
    virtual ~CharaColliBase();
    /* Brings the object up to date: FollowOwner takes over the place of the owner,
     * UpdateRangeTransforms places the ranges anew if something changed. The four tests call these
     * two themselves and place the ranges only when the target is near enough. */
    virtual void UpdateTransform() = 0;
    /* Tests this object's range against each of other's ranges (CharaColliBody, 0x800C0A50). For
     * each pair it compares the two ranges' types (0x800C0AB4-0x800C0AC8): the range with the
     * higher type receives the test (DetectIntersectionByMyMethods), this object's range when they
     * are equal. On the first hit it stores this object's range through range and other's through
     * otherRange, whichever range received the test, and returns true. A side asks for the detail
     * when its m_wantsHitInfo is set and its range is a sphere: detail then receives a new
     * CollisionDetail made from the info filled for this object if it asked, and otherDetail one
     * for other if it asked; each receives null when its allocation fails (0x800C0BE0-0x800C0BFC
     * and the three like it). The slot of a side that did not ask is not written. When neither side
     * asked, each of detail and otherDetail that is not null receives null.
     * CharaColliManager::Update passes four zeroed slots. */
    virtual bool DetectIntersection(CharaColliBase *other, Range::RangeBase **range,
                                    Range::RangeBase **otherRange,
                                    Collision::CollisionDetail **detail,
                                    Collision::CollisionDetail **otherDetail) = 0;
    /* Sets m_boundingRadius to the largest distance that an enabled range reaches from the object:
     * the distance of its center plus its own bounding radius. The first range counts even when it
     * is disabled. */
    virtual void UpdateBoundingRadius() = 0;

    /* Creates the range that desc describes at position and rotation (behaviour inferred; name not
     * recovered): a RangeSphere, RangeBox, RangeCapsule, RangeCylinder or RangePlane for the values
     * 0 to 4 of desc's word at 0x0, null for another value. For a supported value it skips the
     * construction and returns null when the allocation fails (0x800376C0-0x800376C8 for the
     * sphere, the same test for the other four). This object is passed but not used. CharaColliBody
     * passes ROTATE_ORDER_XYZ and CharaColliGeneral the order that its constructor gets. The bytes
     * do not distinguish pointer from reference parameters. */
    Range::RangeBase *CreateRange(const Range::RangeDesc *desc, const Vector3 &position,
                                  const Angle3 &rotation, RotateOrder order);

    /* The list of the objects that this one touched (name inferred). */
    Collision::CollisionResultList *GetHits() {
        return &m_hits;
    }
    /* Asks for the details of the hits (see DetectIntersection; name inferred).
     * Matching workaround: this inline member stands for an unknown original accessor. Called
     * through a smart pointer as a statement, an inline member leaves the smart pointer's
     * operator-> out of line, as the original does where the Helicopter gadget's constructor and
     * the code at USA (GUPE8P) 0x80078024 store this byte right after creating an object (both call
     * the copy of operator-> at 0x800783F0); a plain member store expands the operator in place
     * (the Helicopter constructor is then 2 words shorter). Revisit when the original accessor is
     * identified. */
    void SetWantsHitInfo(bool value) {
        m_wantsHitInfo = value;
    }

    /* Whether the object takes part in the tests (see Enable and Disable; name inferred).
     * Matching workaround: this inline member stands for an unknown original accessor. The Torch's
     * collision update (USA (GUPE8P) 0x8023E8B4) calls the smart pointer's operator-> out of line
     * before reading the byte, which a direct member read does not do. Revisit when the original
     * accessor is found. */
    bool IsEnabled() const {
        return m_enabled;
    }

    /* The culling group (name inferred). The compiler keeps a copy for the light dash (USA (GUPE8P)
     * 0x800898C8), which goes through enemies and bosses. In the PS2 release (SLUS-21261) the copy
     * at 0x3919C0 is called there and by EggCannonBullet, which passes the group of its own
     * collision object to its sweep. */
    u16 GetGroup() const {
        return m_group;
    }

    /* The culling group (CullingGroup). Unsigned: the filter of the Parachute task (IsGround) reads
     * it with a zero-extending load (USA (GUPE8P) 0x802937F0). */
    /* 0x04 */ u16 m_group;
    /* 0x06 */ u16 m_id;               /* the id that the creator passes; not read */
    /* 0x08 */ float m_boundingRadius; /* not initialised here; see UpdateBoundingRadius */
    /* 0x0C */ Collision::CollisionResultList m_hits;
    /* 0x28 */ bool m_transformChanged; /* the ranges have to be placed anew */
    /* 0x29 */ bool m_rangesChanged;    /* the ranges have a new place or size */
    /* 0x2A */ bool m_enabled;
    /* What m_enabled was at the end of the manager's last update or before the last Disable(-1);
     * the manager's next update still handles an object that has been disabled since. Enabling the
     * object, or enabling or disabling one range, clears it. Not initialised here. */
    /* 0x2B */ bool m_wasEnabled;
    /* 0x2C */ bool m_wantsHitInfo;
};
CHECK_OFFSETOF(CharaColliBase, m_group, 0x4);
CHECK_OFFSETOF(CharaColliBase, m_hits, 0xC);
CHECK_OFFSETOF(CharaColliBase, m_transformChanged, 0x28);
CHECK_OFFSETOF(CharaColliBase, m_wantsHitInfo, 0x2C);
CHECK_SIZEOF(CharaColliBase, 0x30);

/* CharaColliBaseCharInfo (class name from RTTI, with CharaColliBase as its only base): the base of
 * CharaColliBody and CharaColliGeneral, named by RTTI. Its constructor (0x800C0720) passes group
 * and id to CharaColliBase's, stores the vtable at 0x80522694 and constructs the two members; its
 * destructor (0x800C06A0) passes the object to CharaColliManager::Remove, then destroys the members
 * and the base. The next derived constructor (0x800C15A8) starts its own members at 0x40. */
class CharaColliBaseCharInfo : public CharaColliBase {
  public:
    /* owner is passed by value: both callers (0x800C1578, 0x800C370C) copy their weak pointer into
     * a temporary for the call. group and id are passed on unchanged to CharaColliBase's
     * constructor, whose comment covers their types. */
    CharaColliBaseCharInfo(u16 group, u16 id, boost::weak_ptr<CharInfo> owner);
    virtual ~CharaColliBaseCharInfo();
    /* FollowOwner takes over the position, the rotation and the rotate order of the owner in the
     * classes that have one and does nothing in the others. UpdateRangeTransforms places the ranges
     * there when m_transformChanged is set. The names are inferred from that. Both are null in this
     * class's vtable (0x80522694) and implemented by CharaColliBody (0x800C08B4, 0x800C132C) and
     * CharaColliGeneral (0x800C1938, 0x800C30F0). 0x800C13B8-0x800C13D4 and 0x800C31C4-0x800C31E0
     * call them one after the other without arguments and use no result; the implementations return
     * no value on every path. */
    virtual void FollowOwner() = 0;
    virtual void UpdateRangeTransforms() = 0;

    /* A copy of m_owner (0x800586EC; name inferred). */
    boost::weak_ptr<CharInfo> GetOwner() const {
        return m_owner;
    }
    /* A weak pointer to the attack object (0x8005AFC0; name inferred). */
    boost::weak_ptr<CharaColliAttack> GetAttack() const {
        return boost::weak_ptr<CharaColliAttack>(m_attack);
    }

    /* 0x30 */ boost::weak_ptr<CharInfo> m_owner; /* name inferred from the constructor argument */
    /* 0x38 */ boost::shared_ptr<CharaColliAttack> m_attack;
};
CHECK_OFFSETOF(CharaColliBaseCharInfo, m_owner, 0x30);
CHECK_OFFSETOF(CharaColliBaseCharInfo, m_attack, 0x38);
CHECK_SIZEOF(CharaColliBaseCharInfo, 0x40);

/* Matching workaround: this never-called inline function stands for an unknown one. The linker
 * keeps the whole .data or .rodata of 147 of the game's C++ files, and in PAL (GUPP8P) of
 * PalSel.cpp as well. The 101 of them that include this header have the data that the cast needs,
 * and the others do not: an RTTI base list that names CharaColliBase as the only base, at offset 0,
 * and the type names of CharaColliBaseCharInfo and CharaColliBase, in this order. The compiler
 * makes such data when it reads a dynamic_cast, even in an inline function that nothing calls.
 * CharaColliBaseCharInfo is the only class in the game's RTTI records with exactly that base list.
 * The casts that the game executes use their results in different ways, so none of them shows what
 * the function does. Revisit when a build with a copy or a call of it turns up. */
inline CharaColliBaseCharInfo *CastToCharaColliBaseCharInfo(CharaColliBase *colli) {
    return dynamic_cast<CharaColliBaseCharInfo *>(colli);
}

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* Always empty: the attack of a collision that has none, which the functions of CharaColliManager
 * take and return (name inferred). It stands next to g_noOwner (CharInfo.h). */
extern const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> g_noAttack;

/* The bit of a collision object's flags word (CharaColliBase::GetRangeFlags, SetRangeFlags) that
 * the Door gadgets and the FootingMovable gadget set while they are transparent; Door clears it
 * again (meaning unknown). A const object: their set branches load 0x100 from their own .sdata2 and
 * Door's clear branch folds it into an rlwinm, while a literal is folded into an ori. */
static const int s_transparentFlag = 0x100;

#endif
