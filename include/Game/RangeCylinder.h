#ifndef GAME_RANGECYLINDER_H
#define GAME_RANGECYLINDER_H

#include "Game/RangeBase.h"
#include "Game/UnkCylinder_80034854.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

struct UnkRangeDesc_80037668;

namespace SonicteamUSA {
namespace System {
namespace Range {

/* RangeCylinder (class name from RTTI, with RangeBase as its base): the cylinder range that
 * CharaColliBase's factory creates for kind 3 (USA (GUPE8P) 0x800377D4, 0xD4 bytes). It keeps a
 * copy of its description's cylinder, the cylinder's world matrix and that matrix's inverse, and
 * its axis in world space as a segment and a direction. The virtual functions are declared in the
 * order of the vtable at 0x8051CBE4, with RangeBase's placeholder names. */
class RangeCylinder : public RangeBase {
  public:
    /* Passes 3 (the cylinder kind), position, the description's two words and owner to RangeBase,
     * copies the cylinder that desc.shape.data points to, then calls UnkSlot21, UnkSlot18
     * (position, rotation, order) and UnkSlot20 (0x80034730; parameter names inferred).
     * desc.shape.data must point to a UnkCylinder_80034854, unchecked. */
    RangeCylinder(const UnkRangeDesc_80037668 &desc, const Fn8040Vector3 *position,
                  const UnkRotation3 *rotation, int order,
                  boost::weak_ptr<CharaColli::CharaColliBase> owner);

    /* The world matrix's rotation angles, in the owner's order (its UnkSlot7) after calling
     * the owner's UnkSlot29, or in the cylinder's own order when the owner no longer exists. */
    virtual UnkRotation3 UnkSlot0();
    /* The cylinder's centre as a vector. */
    virtual Fn8040Vector3 UnkSlot1();
    /* The cylinder's rotation. */
    virtual const UnkRotation3 *UnkSlot2();
    /* The cylinder's rotation order (the word at 0x20 of the cylinder). */
    virtual int UnkSlot3();
    /* Stores the radius through out0 and the half length through out2, each when not null; out1
     * is not used. */
    virtual void UnkSlot4(float *out0, float *out1, float *out2);
    /* Converts center into the cylinder, calls UnkSlot21 and, when the owner still exists,
     * UnkSlot18 with the owner's position, rotation and order. center must be non-null,
     * unchecked. */
    virtual void UnkSlot5(const Fn8040Vector3 *center);
    /* Copies rotation into the cylinder, calls UnkSlot21 and, when the owner still exists,
     * UnkSlot18 with the owner's position, rotation and order. rotation must be non-null,
     * unchecked. */
    virtual void UnkSlot6(const UnkRotation3 *rotation);
    /* Multiplies the centre by vector component by component (through UnkSlot5), updates the
     * world placement, then scales the radius by vector's x and the half length by its z
     * (through UnkSlot8). vector must be non-null, unchecked. */
    virtual void UnkSlot7(const Fn8040Vector3 *vector);
    /* Sets the radius to x and the half length to z (y is not used), then calls UnkSlot20. */
    virtual void UnkSlot8(float x, float y, float z);
    virtual ~RangeCylinder();
    virtual bool UnkSlot10(const Sonicteam::System::Geometry::Line *segment,
                           UnkProbeHitPart_8001E9E8 *info);
    virtual bool UnkSlot11(const Sonicteam::System::Geometry::Line *segment,
                           UnkProbeHitPart_8001E9E8 *info);
    virtual bool UnkSlot12(const UnkSphere_80021C04 &sphere, UnkProbeHitPart_8001E9E8 *info);
    virtual bool UnkSlot13(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                           UnkProbeHitPart_8001E9E8 *info);
    /* Empty in this class. */
    virtual void UnkSlot14();
    /* Runs the test for other's kind (RangeBase's word at 0x14) from the table at 0x8051CBC8:
     * sphere (0), box (1), capsule (2) or cylinder (3). other must be one of those kinds,
     * unchecked. */
    virtual bool UnkSlot16(RangeBase *other);
    /* For a sphere (kind 0) and a non-null otherInfo, tests the sphere of other's centre and
     * radius (its UnkSlot4) against the cylinder through UnkSlot12, storing the hit in otherInfo;
     * false for the other kinds. info is not used. */
    virtual bool UnkSlot17(RangeBase *other, UnkProbeHitPart_8001E9E8 *info,
                           UnkProbeHitPart_8001E9E8 *otherInfo);
    /* Rebuilds the world matrix from the cylinder's centre and rotation placed at position and
     * rotation in the given order, stores its translation in RangeBase's vector at 0x4 and its
     * inverse at 0x80, then updates the axis (fn_8003286C). */
    virtual void UnkSlot18(const Fn8040Vector3 *position, const UnkRotation3 *rotation, int arg2);
    /* As UnkSlot18, with matrix in place of the position and rotation. matrix must be non-null,
     * unchecked. */
    virtual void UnkSlot19(const Fn8040Matrix34 *matrix);
    /* Sets RangeBase's float at 0x10 to the length of the vector of the half length and the
     * radius (the radius of the cylinder's bounding sphere). */
    virtual void UnkSlot20();

    /* Tests range, a cylinder, against other, a box (0x80031EEC; placeholder name, from the
     * kinds it tests). Both inputs are read-only (const inferred). The cylinder's table uses it for
     * kind 1. RangePlane's test against a cylinder also calls it (0x8003490C). Both inputs
     * must be non-null and of the stated kinds, unchecked. */
    static bool TestBox(const RangeBase *range, const RangeBase *other);
    /* The world matrix (0x800314FC; placeholder name, const inferred). The cylinder test
     * calls it for the other cylinder. */
    const Fn8040Matrix34 *fn_800314FC() const;
    /* The half length (0x80032914; placeholder name). */
    float fn_80032914();
    /* Stores the axis in world space: the segment from the centre minus to the centre plus the
     * half length along the world matrix's third axis, and that axis's direction (0x8003286C;
     * placeholder name). */
    void fn_8003286C();
    /* Tests segment against the cylinder, for UnkSlot10 and UnkSlot11 after their bounding tests
     * (0x800342C4; placeholder name). info may be null. */
    bool fn_800342C4(const Sonicteam::System::Geometry::Line *segment,
                     UnkProbeHitPart_8001E9E8 *info);
    /* Tests segment against the cylinder's side (0x80033960; placeholder name). info may be
     * null. */
    bool fn_80033960(const Sonicteam::System::Geometry::Line *segment,
                     UnkProbeHitPart_8001E9E8 *info);
    /* The parts of UnkSlot13, the test of a sphere at sphere moving by motion. start, end and delta
     * are the sphere's centre before and after the move and the move itself, in the cylinder's
     * space. Each returns whether the sphere hits; on a hit it scales motion to the move up to the
     * contact and, when info is not null, stores the contact in it. The sphere is not tested
     * against the side, which UnkSlot13 does itself. fn_80032B54 tests the caps and their rims
     * (0x80032B54), fn_80033258 and fn_800333D8 the flat part of the cap at minus and plus the half
     * length when the sphere moves towards it (0x80033258 and 0x800333D8), and fn_80033548 the rim
     * of the cap at capZ (0x80033548). All placeholder names. The pointers other than info must be
     * non-null, unchecked. */
    bool fn_80032B54(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                     const Fn8040Vector3 *start, const Fn8040Vector3 *end,
                     const Fn8040Vector3 *delta, UnkProbeHitPart_8001E9E8 *info);
    bool fn_80033258(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                     const Fn8040Vector3 *start, const Fn8040Vector3 *end,
                     const Fn8040Vector3 *delta, UnkProbeHitPart_8001E9E8 *info);
    bool fn_800333D8(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                     const Fn8040Vector3 *start, const Fn8040Vector3 *end,
                     const Fn8040Vector3 *delta, UnkProbeHitPart_8001E9E8 *info);
    bool fn_80033548(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                     const Fn8040Vector3 *start, const Fn8040Vector3 *delta,
                     UnkProbeHitPart_8001E9E8 *info, float capZ);

    /* 0x2C */ UnkCylinder_80034854 m_cylinder;
    /* 0x50 */ Fn8040Matrix34 m_world;
    /* 0x80 */ Fn8040Matrix34 m_inverseWorld;
    /* 0xB0 */ Sonicteam::System::Geometry::Line m_axis;
    /* 0xC8 */ Fn8040Vector3 m_direction;
};
CHECK_OFFSETOF(RangeCylinder, m_cylinder, 0x2C);
CHECK_OFFSETOF(RangeCylinder, m_world, 0x50);
CHECK_OFFSETOF(RangeCylinder, m_inverseWorld, 0x80);
CHECK_OFFSETOF(RangeCylinder, m_axis, 0xB0);
CHECK_OFFSETOF(RangeCylinder, m_direction, 0xC8);
CHECK_SIZEOF(RangeCylinder, 0xD4);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* Stores the sine and cosine of the angle of the vector (x, y) through sine and cosine (USA (GUPE8P)
 * 0x80031504; placeholder name and C linkage). sine and cosine must be non-null, unchecked. */
extern "C" void fn_80031504(float *sine, float *cosine, float x, float y);
/* The squared distance from the origin to the nearest point of the segment from point to point plus
 * direction (USA (GUPE8P) 0x80033840; placeholder name and C linkage).
 * Both must be non-null, unchecked. */
extern "C" float fn_80033840(const Fn8040Vector2 *point, const Fn8040Vector2 *direction);

#endif
