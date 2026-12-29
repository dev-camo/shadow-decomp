#ifndef GAME_CHARACOLLIBASE_H
#define GAME_CHARACOLLIBASE_H

#include "Game/CollisionFilter.h"
#include "Game/CollisionResultList.h"
#include "Game/RotateOrder.h"
#include "Game/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The 0x10-byte description of one range that CharaColliBase's factory reads (placeholder name;
 * the factory selects the range class by the word at 0x0, and RangeSphere's constructor reads the
 * words at 0x4, 0x8 and 0xC). CharaColliGeneral's constructor passes each entry of an array that
 * ends with an entry whose word at 0x4 is null. */
struct UnkRangeDesc_80037668;
struct ColorARGB;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliBase (class name from RTTI, with no bases): the collision object that CharaColliManager
 * creates and that the results of its tests refer to. Its constructor (0x8003797C) stores the
 * vtable at 0x0 and its two halfword arguments at 0x4 and 0x6, constructs the hit list at 0xC, sets
 * the bytes at 0x28, 0x29 and 0x2A to 1 and clears the byte at 0x2C; the derived classes' own
 * members start at 0x30.
 *
 * The 32 virtual functions are declared in the order of the 0x88-byte vtable at 0x8051CDF0. The
 * slots that the vtable leaves null are pure. Slot names are inferred where a comment says so; the
 * UnkSlot placeholders are not understood. The parameter and return types of the non-pure slots and
 * of slots 8 and 9 follow their base or derived implementations and callers; the other pure slots'
 * signatures are not known unless a comment gives them.
 *
 * A selector picks a range by its field_0x20 (u32); -2 stands for the first range and -1 for all of
 * them. The selector type u32 is inferred: this class compares selectors with -2 as unsigned words
 * (addis and cmplwi, for example at USA (GUPE8P) 0x8003736C) and CharaColliGeneral compares them
 * with -1 the same way (0x800C3360), while CharaColliGeneral's UnkSlot20 compares its int arg1 with
 * -1 as a signed word (cmpwi, 0x800C3468). An int compared with an unsigned constant would also
 * give the unsigned compare. */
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

    /* The number of ranges the probe holds (type inferred): CharaColliGeneral returns its halfword
     * at 0x5C (0x800C18BC) and CharaColliBody returns 1 (0x800C07C8); the caller at 0x800C2434 uses
     * the low 16 bits as the bound of a loop over slot 8. */
    virtual u16 UnkSlot0() = 0;
    /* When the byte at 0x2A is clear, sets it and the byte at 0x28 and clears the byte at 0x2B
     * (0x800378FC, which ignores selector). CharaColliGeneral's implementation (0x800C334C) does
     * the same for a selector of -1. For another selector it takes the range that slot 9 returns;
     * when that range's word at 0x20 equals selector and its byte at 0x19 is clear, it clears the
     * byte at 0x2B, sets the range's byte at 0x19 and calls slot 31. */
    virtual void UnkSlot1(u32 selector);
    /* Copies the byte at 0x2A to 0x2B and clears 0x2A (0x800378E8, which ignores selector).
     * CharaColliGeneral's implementation (0x800C32B0) does the same for a selector of -1. For
     * another selector it takes the range that slot 9 returns; when that range's word at 0x20
     * equals selector and its byte at 0x19 is set, it clears the byte at 0x2B and the range's byte
     * at 0x19 and calls slot 31. */
    virtual void UnkSlot2(u32 selector);
    /* A pointer to the probe's position (name and behaviour inferred from the CityLaser gadget,
     * which subtracts the nearest point of a segment from the vector it points to). */
    virtual const Vector3 *GetPosition() = 0;
    /* CharaColliBody returns its rotation, the vector that its SetRotation stores (0x800C07D8). */
    virtual const Angle3 *UnkSlot4() = 0;
    /* Passes out0, out1 and out2 unchanged to the range that slot 8 (for a selector of -2) or
     * slot 9 returns (its vtable offset 0x18) and returns the range's word at 0x14, or -1 when
     * there is no such range (0x800375AC). The ranges store a float through each non-null pointer
     * (RangeBox at 0x8002B394; RangeSphere at 0x800352D8 through the first). */
    virtual int UnkSlot5(float *out0, float *out1, float *out2, u32 selector);
    /* Returns the vector that the selected range's function at vtable offset 0xC returns, or the
     * vector at 0x805E07A0 when there is no such range (0x80037418). */
    virtual Vector3 UnkSlot6(u32 selector);
    /* The order of slot 4's rotation (name inferred); ROTATE_ORDER_XYZ in this class and in
     * CharaColliBaseCharInfo. Defined in the class: its kept copy (0x80028F5C) follows
     * RangeBase::GetOwnerRotateOrder, the first function in the link that calls it, which is where
     * this compiler places the copy of an inline function that a function refers to. */
    virtual RotateOrder GetRotateOrder() {
        return ROTATE_ORDER_XYZ;
    }
    /* The range with the given index (the loop at 0x800C2188 passes indices below slot 0's count;
     * 0x800C20B8 selects that element of its list). The base implementation passes 0 for the
     * selector -2. Derived implementations (for example 0x800C07E8) return a range they hold.
     * Slots 8 to 11 are const (inferred): CharaColliGeneral's implementations (0x800C20B8,
     * 0x800C2010, 0x800C1F6C and 0x800C1D38) walk its range list with a second, separate set of
     * out-of-line list and iterator functions, which fit the list's begin() const and end()
     * const, where its other slots use the ones of the non-const begin() and end(). */
    virtual Range::RangeBase *UnkSlot8(int index) const = 0;
    /* The range for selector, or 0 when there is none. */
    virtual Range::RangeBase *UnkSlot9(u32 selector) const = 0;
    /* Returns the word that UnkSlot20 stores (0x800C0808 returns the word at 0x1C of the object
     * at 0x5C, where 0x800C0890 stores UnkSlot20's arg0). The Door gadgets pass 0 and hand the
     * result back to UnkSlot20 with bit 0x100 set or cleared; FootingMovable passes each range
     * index below slot 0's count (at most 16) and hands the result back with bit 0x100 set. The
     * signature is inferred from those calls. */
    virtual int UnkSlot10(int arg0) const = 0;
    /* CharaColliBody returns its range's flags when the range's word at 0x20 equals selector,
     * otherwise 0 (0x800C0814). */
    virtual int UnkSlot11(u32 selector) const = 0;
    /* Returns the float at 0x8 (0x80037358). */
    virtual float UnkSlot12();
    /* Moves the probe to position (behaviour inferred). The reference is inferred from
     * DevilDoomCtrlUnit_Bit's Update, which loads and tests the probe pointer at USA (GUPE8P)
     * 0x80326ABC, builds the position with GetTranslation at 0x80326AD0 and calls through the same
     * register at 0x80326AE8. A named vector adds a copy, and a named reference reloads the pointer
     * after the call (both measured). */
    virtual void SetPosition(const Vector3 &position) = 0;
    /* Sets the probe's rotation (name inferred from RainEffect, which passes its rotation).
     * FallRoad passes the address of an Angle3 built in the call; the bytes do not distinguish a
     * pointer from a reference, and the reference spelling is inferred because it reproduces both
     * callers (named-local pointer forms differ by 8-9 words in ResetFromOwner). */
    virtual void SetRotation(const Angle3 &rotation) = 0;
    /* CharaColliBody (0x800C13EC) and CharaColliGeneral (0x800C31F8) pass vector to their
     * range or ranges (vtable offset 0x24), then call slot 31 and set the byte at 0x29.
     * CityGadget passes its scale parameters (meaning inferred; the pointer spelling and const
     * are inferred). */
    virtual void UnkSlot15(const Vector3 *vector) = 0;
    /* Sets the probe's size (name inferred): TornadoCollision passes its radius as x and 0.0f as
     * y and z, GravityChangeCollision the three half extents of its box. Both pass -2 as the
     * selector (0x800374D0). */
    virtual void SetSize(float x, u32 selector, float y, float z);
    /* The base implementation (0x80037360) passes vector to the object that slot 8 (for a
     * selector of -2) or slot 9 (otherwise, given the selector) returns, then calls slot 31 and
     * sets the byte at 0x29 to 1 (behaviour inferred; the meaning of vector and selector is not
     * understood). */
    virtual void UnkSlot17(const Vector3 *vector, u32 selector);
    /* Returns no value (return type inferred): CharaColliGeneral's implementation (0x800C1CB8)
     * reads each of its ranges, uses none of them and sets no return value, and LightColli, which
     * passes color (USA (GUPE8P) 0x801EF258), uses no result. CharaColliBody's (0x800C0A20)
     * calls slot 8 for index 0 and ignores color. */
    virtual void UnkSlot18(const ColorARGB &color) = 0;
    /* CharaColliManager::Create passes a weak pointer made from the new object's own shared pointer
     * (0x800C8290-0x800C82A8, 0x800C875C-0x800C8774), and CharaColliBody and CharaColliGeneral hand
     * it to their ranges (name of the parameter inferred). */
    virtual void UnkSlot19(boost::weak_ptr<CharaColliBase> owner) = 0;
    /* The ElecBarrier gadget calls it with 0x30302 or 0x30301 (by barrier type) and -1,
     * GravityChangeZone with 0x140100 and -1 on its zone model's probe, ElecCircuitColli with 0x202
     * or 0x40000 and -1, and BombServer with 0x10302 or 0x50100 and -1. ElecCircuitColli and
     * BombServer create their probes with the flags 0x40000 and 0x50100, so it may re-apply a flags
     * word (inferred; purpose unknown). The Door gadgets pass the word that UnkSlot10(0) returned,
     * with bit 0x100 set or cleared, and -1; FootingMovable passes a range index as arg1 and, as
     * arg0, the word that UnkSlot10 returned for that index, first with bit 0x100 set and later
     * unchanged. */
    virtual void UnkSlot20(int arg0, int arg1) = 0;
    /* CharaColliBody stores arg0 as its range's flags when the range's word at 0x20 equals
     * selector (0x800C089C). */
    virtual void UnkSlot21(int arg0, u32 selector) = 0;
    /* Tests against a segment (slots 22 and 23), a sphere (24) and a sphere moved along motion
     * (25). CharaColliBody's implementations (0x800C11B8, 0x800C1044, 0x800C0ECC, 0x800C0D20)
     * return null when a non-null filter rejects the filter record built for their range or when
     * the target lies farther away than their float at 0x8, plus the sphere's radius for slot 24
     * and twice that radius for slot 25; otherwise they return slot 8's range for index 0 if the
     * range's own test (its slot 10, 11, 12 or 13), which receives info, reports a hit, and null if
     * not. The queries of CharaColliManager (IsHit and the Find functions) pass as info the address
     * of one that they constructed (0x8001FF00), a pointer they were given or null, and may pass
     * null as filter and context; none of them calls slot 23. */
    virtual Range::RangeBase *UnkSlot22(const Sonicteam::System::Geometry::Line *segment,
                                        Collision::CollisionHitInfo *info,
                                        Collision::CollisionFilter filter,
                                        std::intptr_t context) = 0;
    virtual Range::RangeBase *UnkSlot23(const Sonicteam::System::Geometry::Line *segment,
                                        Collision::CollisionHitInfo *info,
                                        Collision::CollisionFilter filter,
                                        std::intptr_t context) = 0;
    virtual Range::RangeBase *UnkSlot24(const Sonicteam::System::Geometry::Sphere *sphere,
                                        Collision::CollisionHitInfo *info,
                                        Collision::CollisionFilter filter,
                                        std::intptr_t context) = 0;
    virtual Range::RangeBase *UnkSlot25(const Sonicteam::System::Geometry::Sphere *sphere,
                                        Vector3 *motion, Collision::CollisionHitInfo *info,
                                        Collision::CollisionFilter filter,
                                        std::intptr_t context) = 0;
    /* Calls slot 29 and then DrawDebug of each range. The name is inferred from slot 27, which does
     * the same with the ranges' slot 15 and then draws the bounding sphere, and from the gadgets
     * that call it next to DrawDebugLine. */
    virtual void DrawDebug() = 0;
    virtual void UnkSlot27() = 0;
    /* At 0x80037920 in the base class. */
    virtual ~CharaColliBase();
    virtual void UnkSlot29() = 0;
    /* Tests the probe's range against each of other's ranges (CharaColliBody, 0x800C0A50). For each
     * pair it compares the two ranges' signed words at 0x14 (0x800C0AB4-0x800C0AC8): the range with
     * the higher value receives the virtual test, this probe's range when they are equal. On the
     * first hit it stores this probe's range through range and other's through otherRange,
     * whichever range received the test, and returns true. A side asks for the detail when its byte
     * at 0x2C is set and its range's word at 0x14 is 0: detail then receives a new CollisionDetail
     * made from the info filled for this probe if it asked, and otherDetail one for other if it
     * asked; each receives null when its allocation fails (0x800C0BE0-0x800C0BFC and the three like
     * it). The slot of a side that did not ask is not written. When neither side asked, each of
     * detail and otherDetail that is not null receives null. CharaColliManager::Update passes four
     * zeroed slots. */
    virtual bool UnkSlot30(CharaColliBase *other, Range::RangeBase **range,
                           Range::RangeBase **otherRange, Collision::CollisionDetail **detail,
                           Collision::CollisionDetail **otherDetail) = 0;
    virtual void UnkSlot31() = 0;

    /* Creates the range that desc describes at position and rotation (behaviour inferred; name not
     * recovered): a RangeSphere, RangeBox, RangeCapsule, RangeCylinder or RangePlane for the values
     * 0 to 4 of desc's word at 0x0, null for another value. For a supported value it skips the
     * construction and returns null when the allocation fails (0x800376C0-0x800376C8 for the
     * sphere, the same test for the other four). This object is passed but not used. CharaColliBody
     * passes ROTATE_ORDER_XYZ and CharaColliGeneral the order that its constructor gets. The bytes
     * do not distinguish pointer from reference parameters. */
    Range::RangeBase *fn_80037668(const UnkRangeDesc_80037668 *desc, const Vector3 &position,
                                  const Angle3 &rotation, RotateOrder order);

    /* The list of the objects the probe touched (name inferred). */
    Collision::CollisionResultList *GetHits() {
        return &hits;
    }
    /* Stores value in the byte at 0x2C (name inferred).
     * Matching workaround: this inline member stands for an unknown original accessor. Called
     * through a smart pointer as a statement, an inline member leaves the smart pointer's
     * operator-> out of line, as the original does where the Helicopter gadget's constructor and
     * the code at USA (GUPE8P) 0x80078024 store this byte right after creating a probe (both call
     * the copy of operator-> at 0x800783F0); a plain member store expands the operator in place
     * (the Helicopter constructor is then 2 words shorter). Revisit when the original accessor is
     * identified. */
    void SetField0x2C(u8 value) {
        field_0x2C = value;
    }

    /* Returns the byte at 0x2A, set while the collision is active (see UnkSlot1 and UnkSlot2).
     * Matching workaround: this inline member stands for an unknown original accessor. The
     * Torch's collision update (USA (GUPE8P) 0x8023E8B4) calls the smart pointer's operator-> out
     * of line before reading the byte, which a direct member read does not do. Revisit when the
     * original accessor is found. */
    u8 GetField0x2A() const {
        return field_0x2A;
    }

    /* The culling group (name inferred). The compiler keeps a copy for the light dash (USA (GUPE8P)
     * 0x800898C8), which goes through enemies and bosses. In the PS2 release (SLUS-21261) the copy
     * at 0x3919C0 is called there and by EggCannonBullet, which passes the group of its own probe
     * to its sweep. */
    u16 GetGroup() const {
        return m_group;
    }

    /* The culling group (CullingGroup). Unsigned: the filter of the Parachute task (IsGround) reads
     * it with a zero-extending load (USA (GUPE8P) 0x802937F0). */
    /* 0x04 */ u16 m_group;
    /* 0x06 */ u16 m_id;        /* the id that the creator passes; not read */
    /* 0x08 */ float field_0x8; /* not initialised by the constructor; slot 12 returns it */
    /* 0x0C */ Collision::CollisionResultList hits;
    /* 0x28 */ u8 field_0x28;
    /* 0x29 */ u8 field_0x29;
    /* 0x2A */ u8 field_0x2A;
    /* 0x2B */ u8 field_0x2B; /* not initialised by the constructor */
    /* 0x2C */ u8 field_0x2C;
};
CHECK_OFFSETOF(CharaColliBase, m_group, 0x4);
CHECK_OFFSETOF(CharaColliBase, hits, 0xC);
CHECK_OFFSETOF(CharaColliBase, field_0x28, 0x28);
CHECK_OFFSETOF(CharaColliBase, field_0x2C, 0x2C);
CHECK_SIZEOF(CharaColliBase, 0x30);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* The bit of a probe's flags word (CharaColliBase::UnkSlot10, UnkSlot20) that the Door gadgets
 * and the FootingMovable gadget set while they are transparent; Door clears it again (meaning
 * unknown). A const object: their set branches load 0x100 from their own .sdata2 and Door's clear
 * branch folds it into an rlwinm, while a literal is folded into an ori. */
static const int s_transparentFlag = 0x100;

#endif
