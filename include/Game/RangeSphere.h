#ifndef GAME_RANGESPHERE_H
#define GAME_RANGESPHERE_H

#include "Game/RangeBase.h"
#include "Game/RotateOrder.h"
#include "Game/UnkSphere_80035CEC.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct UnkRangeDesc_80037668;

namespace SonicteamUSA {
namespace System {
namespace Range {

/* RangeSphere (class name from RTTI, with RangeBase as its base): the sphere range that
 * CharaColliBase's factory creates for kind 0 (USA (GUPE8P) 0x800376BC, 0x3C bytes). It keeps a
 * copy of its description's sphere and has no rotation: slots 0 and 2 return the zero rotation
 * at 0x805E07B8 and slot 6 ignores its argument. The virtual functions are declared in the order
 * of the vtable at 0x8051CCF4, with RangeBase's placeholder names; slots 22 and 23 are its own. */
class RangeSphere : public RangeBase {
  public:
    /* Passes 0 (the sphere kind), position, the description's two words and owner to RangeBase,
     * copies the sphere that desc.shape.data points to, then calls UnkSlot21, UnkSlot18
     * (position, the zero rotation, 0) and UnkSlot20 (0x80035C08; parameter names as in
     * RangeBox). desc.shape.data must point to a UnkSphere_80035CEC, unchecked. */
    RangeSphere(const UnkRangeDesc_80037668 &desc, const Vector3 *position,
                boost::weak_ptr<CharaColli::CharaColliBase> owner);

    /* The zero rotation at 0x805E07B8, by value. */
    virtual UnkRotation3 UnkSlot0();
    /* The sphere's centre as a vector. */
    virtual Vector3 UnkSlot1();
    /* The zero rotation at 0x805E07B8. */
    virtual const UnkRotation3 *UnkSlot2();
    /* Stores the radius through out0, which must be non-null (unchecked); out1 and out2 are not
     * used. */
    virtual void UnkSlot4(float *out0, float *out1, float *out2);
    /* Converts center into the sphere, calls UnkSlot21 and, when the owner still exists,
     * UnkSlot18 with the owner's position, the zero rotation and 0. center must be non-null,
     * unchecked. */
    virtual void UnkSlot5(const Vector3 *center);
    /* Empty: the sphere has no rotation. */
    virtual void UnkSlot6(const UnkRotation3 *rotation);
    /* Multiplies the centre by vector component by component (through UnkSlot5) and the radius
     * by its x (through UnkSlot8). vector must be non-null, unchecked. */
    virtual void UnkSlot7(const Vector3 *vector);
    /* Sets the radius to x through UnkSlot23 (y and z are not used), then calls UnkSlot20. */
    virtual void UnkSlot8(float x, float y, float z);
    virtual ~RangeSphere();
    /* Segment tests against the sphere around the vector at 0x4 (fn_800356A4 and fn_80035840). */
    virtual bool UnkSlot10(const Sonicteam::System::Geometry::Line *segment,
                           UnkProbeHitPart_8001E9E8 *info);
    virtual bool UnkSlot11(const Sonicteam::System::Geometry::Line *segment,
                           UnkProbeHitPart_8001E9E8 *info);
    /* Sphere tests against the sphere around the vector at 0x4 (fn_80035010 and fn_80034C1C). */
    virtual bool UnkSlot12(const UnkSphere_80021C04 &sphere, UnkProbeHitPart_8001E9E8 *info);
    virtual bool UnkSlot13(const UnkSphere_80021C04 *sphere, Vector3 *motion,
                           UnkProbeHitPart_8001E9E8 *info);
    /* Empty in this class. */
    virtual void UnkSlot14();
    /* Runs the test for other's kind (RangeBase's word at 0x14) from the table at 0x805E36F0,
     * which holds only the sphere test (kind 0). other must be a sphere, unchecked. */
    virtual bool UnkSlot16(RangeBase *other);
    /* For a sphere other (kind 0; false for any other kind), tests each side's sphere against the
     * other side through UnkSlot12 for each hit record that is not null, and returns the last
     * result (false when both records are null). */
    virtual bool UnkSlot17(RangeBase *other, UnkProbeHitPart_8001E9E8 *info,
                           UnkProbeHitPart_8001E9E8 *otherInfo);
    /* Places the centre at position, rotated by rotation in the given order when bit 0 of the
     * byte at 0x18 is set and rotation is not zero, and stores it in RangeBase's vector at 0x4. */
    virtual void UnkSlot18(const Vector3 *position, const UnkRotation3 *rotation,
                           RotateOrder order);
    /* Stores the centre transformed by matrix in RangeBase's vector at 0x4. matrix must be
     * non-null, unchecked. */
    virtual void UnkSlot19(const Matrix34 *matrix);
    /* Sets RangeBase's float at 0x10 to the radius. */
    virtual void UnkSlot20();

    /* The sphere's radius (slot 22, const inferred). RangeBox's sphere test calls it virtually,
     * and the copy RangeSphere's vtable uses (0x8002A6FC) is the one kept in RangeBox's object,
     * after that test. */
    virtual float UnkSlot22() const {
        return field_0x2C.m_radius;
    }
    /* Sets the sphere's radius (slot 23, 0x80034B30). */
    virtual void UnkSlot23(float radius);

    /* 0x2C */ UnkSphere_80035CEC field_0x2C;
};
CHECK_SIZEOF(RangeSphere, 0x3C);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* An empty shared pointer, defined in RangeSphere's file (USA (GUPE8P) 0x805EE0A0; name
 * inferred). CharaColliBase's factory (0x800376D0) and RangeTriangle's constructor (0x80036058)
 * build the weak owner of their ranges from it, so those ranges have no owner. */
extern boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> g_emptyOwner;

#endif
