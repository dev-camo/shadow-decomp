#ifndef GAME_RANGECAPSULE_H
#define GAME_RANGECAPSULE_H

#include "Game/RangeBase.h"
#include "Game/UnkCapsule_80030A5C.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

struct UnkRangeDesc_80037668;

/* Moves point along motion and stores in result where it meets the line through the origin along
 * axis, returning whether it does (USA (GUPE8P) 0x800259C0; placeholder name, parameter roles
 * inferred from RangeCapsule's sweep, its only caller). */
extern "C" bool fn_800259C0(const Fn8040Vector3 *point, const Fn8040Vector3 *motion,
                            const Fn8040Vector3 *axis, Fn8040Vector3 *result);

namespace SonicteamUSA {
namespace System {
namespace Range {

/* RangeCapsule (class name from RTTI, with RangeBase as its base): the capsule range that
 * CharaColliBase's factory creates for kind 2 (USA (GUPE8P) 0x80037770, 0xD4 bytes). It keeps a
 * copy of its description's capsule, the capsule's world matrix and that matrix's inverse, and its
 * axis in world space as a segment and a direction. The virtual functions are declared in the
 * order of the vtable at 0x8051CB68, with RangeBase's placeholder names. */
class RangeCapsule : public RangeBase {
  public:
    /* Passes 2 (the capsule kind), position, the description's two words and owner to RangeBase,
     * copies the capsule that desc.shape.data points to, then calls UnkSlot21, UnkSlot18
     * (position, rotation, order) and UnkSlot20 (0x80030938; parameter names inferred).
     * desc.shape.data must point to a UnkCapsule_80030A5C, unchecked. */
    RangeCapsule(const UnkRangeDesc_80037668 &desc, const Fn8040Vector3 *position,
                 const UnkRotation3 *rotation, int order,
                 boost::weak_ptr<CharaColli::CharaColliBase> owner);

    /* The world matrix's rotation angles, in the owner's order (its UnkSlot7) after calling
     * the owner's UnkSlot29, or in the capsule's own order when the owner no longer exists. */
    virtual UnkRotation3 UnkSlot0();
    /* The capsule's centre as a vector. */
    virtual Fn8040Vector3 UnkSlot1();
    /* The capsule's rotation. */
    virtual const UnkRotation3 *UnkSlot2();
    /* The capsule's rotation order (the word at 0x20 of the capsule). */
    virtual int UnkSlot3();
    /* Stores the radius through out0 and the half length through out2, each when not null; out1
     * is not used. */
    virtual void UnkSlot4(float *out0, float *out1, float *out2);
    /* Converts center into the capsule, calls UnkSlot21 and, when the owner still exists,
     * UnkSlot18 with the owner's position, rotation and order. center must be non-null,
     * unchecked. */
    virtual void UnkSlot5(const Fn8040Vector3 *center);
    /* Copies rotation into the capsule, calls UnkSlot21 and, when the owner still exists,
     * UnkSlot18 with the owner's position, rotation and order. rotation must be non-null,
     * unchecked. */
    virtual void UnkSlot6(const UnkRotation3 *rotation);
    /* Multiplies the centre by vector component by component (through UnkSlot5), updates the
     * world placement, then scales the radius by vector's x and the half length by its z
     * (through UnkSlot8). vector must be non-null, unchecked. */
    virtual void UnkSlot7(const Fn8040Vector3 *vector);
    /* Sets the radius to x and the half length to z (y is not used), then calls UnkSlot20. */
    virtual void UnkSlot8(float x, float y, float z);
    virtual ~RangeCapsule();
    /* Tests segment against the capsule: a sphere test (fn_800356A4) when the half length is
     * below 1e-4, false when the segment passes beyond the bounding sphere, true when it starts
     * inside a cap, else the caps (fn_8003022C) and the cylinder (fn_8002FF34) in the order
     * that the segment's ends lie along the axis. info may be null. */
    virtual bool UnkSlot10(const Sonicteam::System::Geometry::Line *segment,
                           UnkProbeHitPart_8001E9E8 *info);
    /* As UnkSlot10, with RangeBase::fn_80028F64 for the bounding test, fn_80035840 for the
     * sphere test and fn_8002F97C for the caps. info may be null. */
    virtual bool UnkSlot11(const Sonicteam::System::Geometry::Line *segment,
                           UnkProbeHitPart_8001E9E8 *info);
    /* Tests sphere against the capsule (through fn_8002E4F4). info may be null. */
    virtual bool UnkSlot12(const UnkSphere_80021C04 &sphere, UnkProbeHitPart_8001E9E8 *info);
    /* Tests the sphere moving by motion against the capsule: false when the swept sphere stays
     * beyond the capsule's bounding sphere, else the result of fn_8002DFB4. */
    virtual bool UnkSlot13(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                           UnkProbeHitPart_8001E9E8 *info);
    /* Empty in this class. */
    virtual void UnkSlot14();
    /* Runs the test for other's kind (RangeBase's word at 0x14) from the table at 0x8051CB50:
     * sphere (0), box (1) or capsule (2). other must be one of those kinds, unchecked. */
    virtual bool UnkSlot16(RangeBase *other);
    /* For a sphere (kind 0) and a non-null otherInfo, tests the sphere of other's centre and
     * radius (its UnkSlot4) against the capsule through UnkSlot12, storing the hit in otherInfo;
     * false for the other kinds. info is not used. */
    virtual bool UnkSlot17(RangeBase *other, UnkProbeHitPart_8001E9E8 *info,
                           UnkProbeHitPart_8001E9E8 *otherInfo);
    /* Rebuilds the world matrix from the capsule's centre and rotation placed at position and
     * rotation in the given order, stores its translation in RangeBase's vector at 0x4 and its
     * inverse at 0x80, then updates the axis (fn_8002F5BC). */
    virtual void UnkSlot18(const Fn8040Vector3 *position, const UnkRotation3 *rotation, int arg2);
    /* As UnkSlot18, with matrix in place of the position and rotation. matrix must be non-null,
     * unchecked. */
    virtual void UnkSlot19(const Fn8040Matrix34 *matrix);
    /* Sets RangeBase's float at 0x10 to the half length plus the radius (the radius of the
     * capsule's bounding sphere). */
    virtual void UnkSlot20();

    /* Tests range, a capsule, against other, a box (0x8002EC10; placeholder name, from the kinds
     * it tests). The capsule's table uses it for kind 1, and RangePlane's test against a capsule
     * calls it too (0x80034938), so it is not local to this file. Both must be non-null and of
     * those kinds, unchecked. */
    static bool TestBox(RangeBase *range, RangeBase *other);
    /* The world matrix (0x80031EE4; placeholder name, const inferred). Only the cylinder's
     * test against a capsule calls it. It follows that test in Game/RangeCylinder.cpp. */
    const Fn8040Matrix34 *fn_80031EE4() const;
    /* The half length (0x8002F2C0; placeholder name). */
    float fn_8002F2C0();
    /* Stores the axis in world space: the segment from the centre minus to the centre plus the
     * half length along the world matrix's third axis, and that axis's direction (0x8002F5BC;
     * placeholder name). */
    void fn_8002F5BC();
    /* Tests segment against the cap of centre center facing direction (only the half where
     * the hit point lies at or beyond the centre along direction counts), for UnkSlot10
     * (0x8003022C; placeholder name). info may be null. */
    bool fn_8003022C(const Fn8040Vector3 &center, const Fn8040Vector3 &direction,
                     const Sonicteam::System::Geometry::Line *segment,
                     UnkProbeHitPart_8001E9E8 *info);
    /* Tests segment against the cylinder between the caps, in the capsule's own space; sets
     * *inside when the segment starts within the cylinder's radius but beyond its length
     * (0x8002FF34; placeholder name). info may be null. */
    bool fn_8002FF34(const Sonicteam::System::Geometry::Line *segment, bool *inside,
                     UnkProbeHitPart_8001E9E8 *info);
    /* As fn_8003022C for UnkSlot11, but with RangeBase::fn_80028F64's nearest point and squared
     * distance, and backing off from the nearest point along y only (0x8002F97C; placeholder
     * name). info may be null. */
    bool fn_8002F97C(const Fn8040Vector3 &center, const Fn8040Vector3 &direction,
                     const Sonicteam::System::Geometry::Line *segment,
                     UnkProbeHitPart_8001E9E8 *info);

    /* 0x2C */ UnkCapsule_80030A5C m_capsule;
    /* 0x50 */ Fn8040Matrix34 m_world;
    /* 0x80 */ Fn8040Matrix34 m_inverseWorld;
    /* 0xB0 */ Sonicteam::System::Geometry::Line m_axis;
    /* 0xC8 */ Fn8040Vector3 m_direction;
};
CHECK_OFFSETOF(RangeCapsule, m_capsule, 0x2C);
CHECK_OFFSETOF(RangeCapsule, m_world, 0x50);
CHECK_OFFSETOF(RangeCapsule, m_inverseWorld, 0x80);
CHECK_OFFSETOF(RangeCapsule, m_axis, 0xB0);
CHECK_OFFSETOF(RangeCapsule, m_direction, 0xC8);
CHECK_SIZEOF(RangeCapsule, 0xD4);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* Tests sphere against the capsule of axis segment, radius and half length: a sphere test around
 * the segment's midpoint when the half length is below 1e-4, else against the point of the
 * segment nearest the sphere's centre (0x8002E4F4; placeholder name and C linkage). info may be
 * null. */
extern "C" bool fn_8002E4F4(const Sonicteam::System::Geometry::Line *segment,
                            const UnkSphere_80021C04 *sphere, UnkProbeHitPart_8001E9E8 *info,
                            float radius, float halfLength);

#endif
