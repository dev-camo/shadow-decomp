#ifndef GAME_RANGEBASE_H
#define GAME_RANGEBASE_H

/* Nothing in this header uses ToRwV3d.h, but the range classes do. The include is inferred: in the
 * files that keep their whole .rodata, the zero templates of ToRwV3d.h stand directly in front of
 * the type names of CharaColliBaseCharInfo.h, which includes this header (USA (GUPE8P) 0x804B6728
 * in Game/FleetHolder.cpp). */
#include "Game/RotateOrder.h"
#include "Game/ToRwV3d.h"
#include "Game/Geometry.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
namespace Collision {
class CollisionHitInfo;
} // namespace Collision

namespace Range {

/* RangeBase (class name from RTTI, with no bases): the base of the range classes that RTTI names
 * (RangeSphere, RangeBox, RangeCapsule, RangeCylinder, RangePlane and RangeTriangle). Its
 * constructor (0x800292C4) stores the vtable (0x8051CA78), its first argument at 0x14, copies its
 * second (a vector) into 0x4, stores its third and fourth at 0x1C and 0x20, sets the byte at 0x19
 * to 1 and copies its fifth, a weak pointer, into 0x24. The collision objects hold the ranges that
 * CharaColliBase's factory (0x80037668) creates, and a CollisionResult refers to the one that was
 * hit.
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
    RangeBase(s32 arg0, const Vector3 &vector, u32 flags, u32 arg3,
              boost::weak_ptr<CharaColli::CharaColliBase> owner);

    /* The range's rotation as three angles, returned by value: RangeBox's takes them from its
     * world matrix (0x80029378) and RangeTriangle's returns the zero rotation at 0x805E07B8
     * (0x80035D84). */
    virtual Angle3 UnkSlot0() = 0;
    /* Returns a vector by value: CharaColliBody's UnkSlot31 adds its length to the float at 0x10,
     * and the base implementation of slot 21 compares its components with 0.0f. */
    virtual Vector3 UnkSlot1() = 0;
    /* The range's rotation angles: RangeBox returns its box's rotation (0x80029520) and passes it
     * to RotateMatrix as a rotation (0x8002B710), and RangeTriangle returns the zero rotation at
     * 0x805E07B8 (0x80035DCC). The base implementation of slot 21 tests each angle. */
    virtual const Angle3 *UnkSlot2() = 0;
    /* The order of slot 2's angles (name inferred): RangeBox returns its box's. ROTATE_ORDER_XYZ in
     * this class (0x80028C94). */
    virtual RotateOrder GetRotateOrder();
    /* CharaColliBase::UnkSlot5 passes its three pointers on and does not use a result. RangeBox
     * stores its half sizes through the pointers that are not null (0x8002B394). */
    virtual void UnkSlot4(float *out0, float *out1, float *out2) = 0;
    /* Sets the centre: RangeBox converts the vector into its box (0x80029530); RangeTriangle's
     * is empty (0x80035DDC). */
    virtual void UnkSlot5(const Vector3 *center) = 0;
    /* Sets the rotation angles: RangeBox copies them into its box (0x8002961C); RangeTriangle's
     * is empty (0x80035DE0). */
    virtual void UnkSlot6(const Angle3 *rotation) = 0;
    /* CharaColliBody's UnkSlot15 passes its vector on. RangeBox multiplies its centre and half
     * sizes by it component by component (0x8002B40C). */
    virtual void UnkSlot7(const Vector3 *vector) = 0;
    /* Sets the half sizes: RangeBox passes the three floats to its box (0x8002B2FC);
     * RangeTriangle's is empty (0x80035DE8). */
    virtual void UnkSlot8(float x, float y, float z) = 0;
    virtual ~RangeBase() = 0;
    /* The tests that CharaColliBody's UnkSlot22, UnkSlot23, UnkSlot24 and UnkSlot25 make, one each
     * in that order, after their own checks. Each passes on the info it was given and treats a true
     * result as a hit. */
    virtual bool UnkSlot10(const Sonicteam::System::Geometry::Line *segment,
                           Collision::CollisionHitInfo *info) = 0;
    virtual bool UnkSlot11(const Sonicteam::System::Geometry::Line *segment,
                           Collision::CollisionHitInfo *info) = 0;
    /* The sphere is passed by const reference (inferred). UnkSlot17 in RangeBox, RangeCapsule,
     * RangeCylinder and RangeSphere passes a temporary sphere directly. info can be null, as in
     * RangeCapsule::TestBox. */
    virtual bool UnkSlot12(const Sonicteam::System::Geometry::Sphere &sphere,
                           Collision::CollisionHitInfo *info) = 0;
    /* Tests the sphere moving by motion: RangeBox zeroes motion when the sphere already touches
     * the box and scales it down to the hit when the sweep hits (0x8002B830), so motion is not
     * const. */
    virtual bool UnkSlot13(const Sonicteam::System::Geometry::Sphere *sphere, Vector3 *motion,
                           Collision::CollisionHitInfo *info) = 0;
    /* Called by CharaColliBase's DrawDebug and its slot 27. Both functions are empty here
     * (0x80028C9C and 0x80028CA0), and so is every range class's own DrawDebug, also in the E3 2005
     * prototype (G9SJ8P) and the RC1 prototype (disc ID GUPP8P) (name inferred). */
    virtual void DrawDebug();
    virtual void UnkSlot15();
    /* The two tests of one range against another in CharaColliBody's UnkSlot30: slot 17 when the
     * info is wanted for either side (each pointer may be null), slot 16 otherwise. */
    virtual bool UnkSlot16(RangeBase *other) = 0;
    virtual bool UnkSlot17(RangeBase *other, Collision::CollisionHitInfo *info,
                           Collision::CollisionHitInfo *otherInfo) = 0;
    /* CharaColliBody passes its position, its rotation and its rotate order; RangeSphere's
     * constructor passes its position, g_zeroRotation and ROTATE_ORDER_XYZ. */
    virtual void UnkSlot18(const Vector3 *position, const Angle3 *rotation, RotateOrder order) = 0;
    /* RangeBox rebuilds its world matrix from matrix and its box (0x8002B608). */
    virtual void UnkSlot19(const Matrix34 *matrix) = 0;
    virtual void UnkSlot20() = 0;
    /* Sets the byte at 0x18 from slot 1's vector and slot 2's angles (0x80029178; slot 2 must
     * return a non-null pointer, unchecked). */
    virtual void UnkSlot21();

    /* Calls the owner's UnkSlot29 when the collision object at 0x24 still exists (0x80028CA4,
     * called from 0x803330D0; placeholder name). */
    void fn_80028CA4();
    /* The owner's rotate order, or ROTATE_ORDER_XYZ when the collision object at 0x24 no longer
     * exists (0x80028ECC, called from 0x80333118; name inferred). */
    RotateOrder GetOwnerRotateOrder();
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
    static bool fn_80028F64(const Vector3 *point, const Sonicteam::System::Geometry::Line *segment,
                            float radius, Vector3 *closest, float *distanceSq);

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

    /* Read by CollisionResult::IsLandHit (inferred inline member with a placeholder name): that
     * function's callers call its copy, as this compiler does with an inline function that calls
     * another one. */
    s32 GetField0x14() const {
        return field_0x14;
    }

    /* 0x04 */ Vector3 field_0x4;
    /* 0x10 */ float field_0x10; /* not initialised by the constructor */
    /* The constructor's first argument (RangeSphere passes 0). CharaColliBody's UnkSlot30 compares
     * two ranges' words as signed values; CollisionResult's destructor and IsLandHit compare it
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

/* Returns the angles of the matrix's rotation for the given order (GetRotXYZ, GetRotYXZ or
 * GetRotZXY), and zero angles for any other value (name inferred). The range files call it out of
 * line: the copy is kept in RangeBox's object (USA (GUPE8P) 0x80029418) and RangeCapsule
 * (0x8002DCF0) and the range after it (0x80030B44) call it too. matrix must be non-null,
 * unchecked. */
inline Angle3 MatrixToRotation(const Matrix34 *matrix, RotateOrder order) {
    Angle3 angles;
    switch (order) {
    case ROTATE_ORDER_XYZ:
        GetRotXYZ(&angles, matrix);
        break;
    case ROTATE_ORDER_YXZ:
        GetRotYXZ(&angles, matrix);
        break;
    case ROTATE_ORDER_ZXY:
        GetRotZXY(&angles, matrix);
        break;
    }
    return angles;
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* The sweeps that RangeBox's UnkSlot13 hands an edge and a corner to (USA (GUPE8P) 0x8002DFB4 and
 * 0x80034C1C; placeholder names and C linkage). The edge sweep is defined in RangeCapsule's file,
 * which calls both, and the corner sweep in a later range file. Each takes the moving sphere, its
 * motion (shortened to the hit when it hits, as UnkSlot13 does), the info and a radius around the
 * edge or corner (0.0f from the box), and returns whether the sphere hits; the edge sweep also gets
 * the edge's half length. The capsule's sweep passes its midpoint straight to the corner sweep as a
 * temporary, so the corner sweep takes its point by reference. */
extern "C" bool fn_8002DFB4(const Sonicteam::System::Geometry::Line *edge,
                            const Sonicteam::System::Geometry::Sphere *sphere, Vector3 *motion,
                            SonicteamUSA::System::Collision::CollisionHitInfo *info, float radius,
                            float halfLength);
extern "C" bool fn_80034C1C(const Vector3 &point, const Sonicteam::System::Geometry::Sphere *sphere,
                            Vector3 *motion,
                            SonicteamUSA::System::Collision::CollisionHitInfo *info, float radius);
/* Tests sphere against the sphere of the given centre and radius (USA (GUPE8P) 0x80035010,
 * defined in a later range file; placeholder name and C linkage). info may be null. RangeCapsule's
 * tests pass a temporary midpoint and a temporary sphere straight to it, so both are references. */
extern "C" bool fn_80035010(const Vector3 &center,
                            const Sonicteam::System::Geometry::Sphere &sphere,
                            SonicteamUSA::System::Collision::CollisionHitInfo *info, float radius);
/* Test segment against the sphere of the given centre and radius (USA (GUPE8P) 0x800356A4 and
 * 0x80035840, defined in a later range file; placeholder names and C linkage). RangeCapsule's
 * UnkSlot10 and UnkSlot11 hand a capsule of almost no length to them. info may be null. The
 * centre is taken by reference by analogy with fn_80035010 (the callers pass an lvalue, so the
 * bytes do not tell a reference from a pointer). */
extern "C" bool fn_800356A4(const Vector3 &center, const Sonicteam::System::Geometry::Line *segment,
                            SonicteamUSA::System::Collision::CollisionHitInfo *info, float radius);
extern "C" bool fn_80035840(const Vector3 &center, const Sonicteam::System::Geometry::Line *segment,
                            SonicteamUSA::System::Collision::CollisionHitInfo *info, float radius);

#endif
