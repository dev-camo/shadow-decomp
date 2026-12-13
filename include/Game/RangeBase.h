#ifndef GAME_RANGEBASE_H
#define GAME_RANGEBASE_H

#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkProbeHitPart_8001E9E8;
struct UnkSphere_80021C04;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli

namespace Range {

/* RangeBase (class name from RTTI, with no bases): the base of the range classes that RTTI names
 * (RangeSphere, RangeBox, RangeCapsule, RangeCylinder, RangePlane and RangeTriangle). Its
 * constructor (0x800292C4) stores the vtable (0x8051CA78), its first argument at 0x14, copies its
 * second (a vector) into 0x4, stores its third and fourth at 0x1C and 0x20, sets the byte at 0x19
 * to 1 and copies its fifth, a weak pointer, into 0x24. The collision objects hold the ranges that
 * CharaColliBase's factory (0x80037668) creates, and the probe nodes refer to one at 0xC.
 *
 * The 22 virtual functions are declared in the order of the vtable; the slots it leaves null are
 * pure, the destructor (0x80029268) included. The UnkSlot placeholders are not understood. The
 * parameter and return types are those of the calls in CharaColliBody.cpp and of the base
 * implementations where a comment gives them; the other pure slots' signatures are not known. */
class RangeBase {
  public:
    /* The constructor that the derived ranges call (0x800292C4; parameter names inferred). It
     * leaves the float at 0x10 and the byte at 0x18 alone. owner is taken by value: RangeBox's
     * and RangeCapsule's constructors copy their owner into a temporary for the call and destroy
     * it afterwards (0x8002DAD0-0x8002DAFC, 0x80030960-0x8003098C). */
    RangeBase(s32 arg0, const Fn8040Vector3 &vector, u32 flags, u32 arg3,
              boost::weak_ptr<CharaColli::CharaColliBase> owner);

    virtual void UnkSlot0() = 0;
    /* Returns a vector by value: CharaColliBody's UnkSlot31 adds its length to the float at 0x10,
     * and the base implementation of slot 21 compares its components with 0.0f. */
    virtual Fn8040Vector3 UnkSlot1() = 0;
    /* The base implementation of slot 21 reads three floats through the returned pointer and
     * compares each with 0.0f (pointer type inferred). */
    virtual const Fn8040Vector3 *UnkSlot2() = 0;
    /* Returns 0 (0x80028C94; the return type is not known). */
    virtual int UnkSlot3();
    /* CharaColliBase::UnkSlot5 passes its three pointers on and does not use a result. */
    virtual void UnkSlot4(float *out0, float *out1, float *out2) = 0;
    virtual void UnkSlot5() = 0;
    virtual void UnkSlot6() = 0;
    /* CharaColliBody's UnkSlot15 passes its vector on. */
    virtual void UnkSlot7(const Fn8040Vector3 *vector) = 0;
    virtual void UnkSlot8() = 0;
    virtual ~RangeBase() = 0;
    /* The tests that CharaColliBody's UnkSlot22, UnkSlot23, UnkSlot24 and UnkSlot25 make, one
     * each in that order, after their own checks. Each passes on the hit record it was given and
     * treats a true result as a hit. */
    virtual bool UnkSlot10(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) = 0;
    virtual bool UnkSlot11(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) = 0;
    virtual bool UnkSlot12(const UnkSphere_80021C04 *sphere, UnkProbeHitPart_8001E9E8 *info) = 0;
    virtual bool UnkSlot13(const UnkSphere_80021C04 *sphere, const Fn8040Vector3 *motion,
                           UnkProbeHitPart_8001E9E8 *info) = 0;
    /* Empty in this class (0x80028C9C and 0x80028CA0). */
    virtual void UnkSlot14();
    virtual void UnkSlot15();
    /* The two tests of one range against another in CharaColliBody's UnkSlot30: slot 17 when a hit
     * record is wanted for either side (each pointer may be null), slot 16 otherwise. */
    virtual bool UnkSlot16(RangeBase *other) = 0;
    virtual bool UnkSlot17(RangeBase *other, UnkProbeHitPart_8001E9E8 *info,
                           UnkProbeHitPart_8001E9E8 *otherInfo) = 0;
    /* CharaColliBody passes its position, its rotation and its word at 0x58; RangeSphere's
     * constructor passes its position, the .bss vector lbl_805E07B8 and 0. */
    virtual void UnkSlot18(const Fn8040Vector3 *position, const UnkRotation3 *rotation,
                           int arg2) = 0;
    virtual void UnkSlot19() = 0;
    virtual void UnkSlot20() = 0;
    /* Sets the byte at 0x18 from slot 1's vector and slot 2's components (0x80029178; slot 2
     * must return a non-null pointer, unchecked). */
    virtual void UnkSlot21();

    /* Calls the owner's UnkSlot29 when the collision object at 0x24 still exists (0x80028CA4,
     * called from 0x803330D0; placeholder name). */
    void fn_80028CA4();
    /* Returns the owner's UnkSlot7, or 0 when the collision object at 0x24 no longer exists
     * (0x80028ECC, called from 0x80333118; placeholder name). */
    int fn_80028ECC();
    /* Whether this range's sphere and other's overlap: each is centred on the vector at 0x4 with
     * the float at 0x10 as its radius, and the sum of the radii is widened by 0.001f (0x80029118;
     * other must be non-null; placeholder name). */
    bool fn_80029118(const RangeBase *other) const;
    /* Tests point against segment, which it takes to be vertical: false when point is farther
     * than radius from the segment's start in x and z alone. Otherwise it finds the point of the
     * segment nearest to point, stores it in closest and the squared distance in distanceSq (both
     * may be null; point and segment must not be) and returns whether that squared distance is
     * within radius * radius (always true for a point beside the segment, where it stores the
     * squared x-z distance). All three callers (0x8002D754, 0x8002F9C0 and 0x8002FB30) pass a
     * radius they have already squared, which this function squares again (0x80028F64;
     * placeholder name, parameter order inferred). */
    static bool fn_80028F64(const Fn8040Vector3 *point, const UnkSegment_80020A20 *segment,
                            float radius, Fn8040Vector3 *closest, float *distanceSq);

    /* Stores owner at 0x24 (name inferred).
     * Matching workaround: an inferred inline member. The original has one copy of this code, at
     * 0x800C14A4 in USA (GUPE8P), directly after CharaColliBody's UnkSlot19, the first function in
     * the link that calls it, and CharaColliGeneral's UnkSlot19 calls that copy too (0x800C3558),
     * which is how this compiler places the out-of-line copy of an inline function that is not
     * expanded: its body calls the weak pointer's assignment, itself called out of line. Revisit
     * when the original declaration is found. */
    void SetOwner(boost::weak_ptr<CharaColli::CharaColliBase> owner) {
        field_0x24 = owner;
    }

    /* 0x04 */ Fn8040Vector3 field_0x4;
    /* 0x10 */ float field_0x10; /* not initialised by the constructor */
    /* The constructor's first argument (RangeSphere passes 0). CharaColliBody's UnkSlot30 compares
     * two ranges' words as signed values; the probe node's destructor and fn_800F8E88 compare it
     * with -1, and the code at 0x801B9E60 with 1. */
    /* 0x14 */ s32 field_0x14;
    /* 0x18 */ u8 field_0x18;
    /* 0x19 */ u8 field_0x19;
    /* A flags word: the constructor's third argument, which RangeSphere takes from the word at 0x8
     * of its description record. CharaColliBody's UnkSlot10 and UnkSlot11 return it, its UnkSlot20
     * and UnkSlot21 store it, its tests copy it into their filter record, and Meteors tests it with
     * the same bits as a record's flags. */
    /* 0x1C */ u32 flags;
    /* The constructor's fourth argument, which RangeSphere takes from the word at 0xC of its
     * description record. CharaColliBody's slots 9, 11 and 21 compare their selector with it
     * (unsigned compare). */
    /* 0x20 */ u32 field_0x20;
    /* 0x24 */ boost::weak_ptr<CharaColli::CharaColliBase> field_0x24;

  private:
    /* Reconstruction safeguard: a range belongs to the collision object that created it
     * (CharaColliBody's destructor deletes its range, 0x800C14C8) and refers back to it at 0x24;
     * the native copy and assignment are not recovered. */
    RangeBase(const RangeBase &);
    RangeBase &operator=(const RangeBase &);
};
CHECK_OFFSETOF(RangeBase, field_0x4, 0x4);
CHECK_OFFSETOF(RangeBase, field_0x14, 0x14);
CHECK_OFFSETOF(RangeBase, flags, 0x1C);
CHECK_OFFSETOF(RangeBase, field_0x24, 0x24);
CHECK_SIZEOF(RangeBase, 0x2C);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

#endif
