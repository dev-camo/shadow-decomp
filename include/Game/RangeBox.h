#ifndef GAME_RANGEBOX_H
#define GAME_RANGEBOX_H

#include "Game/RangeBase.h"
#include "Game/UnkBox_8002DBC8.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

struct UnkRangeDesc_80037668;

namespace SonicteamUSA {
namespace System {
namespace Range {

/* RangeBox (class name from RTTI, with RangeBase as its base): the box range that
 * CharaColliBase's factory creates for kind 1 (USA (GUPE8P) 0x80037714, 0xB4 bytes), and the base
 * of RangePlane. It keeps a copy of its description's box and the box's world matrix and that
 * matrix's inverse. The virtual functions are declared in the order of the vtable at 0x8051CAE4,
 * with RangeBase's placeholder names; slots 22 and 23 are its own. */
class RangeBox : public RangeBase {
  public:
    /* Passes 1 (the box kind), position, the description's two words and owner to RangeBase,
     * copies the box that desc.shape.data points to, then calls UnkSlot21, UnkSlot18 (position,
     * rotation, order) and UnkSlot20 (0x8002DAA4; parameter names inferred). desc.shape.data
     * must point to a UnkBox_8002DBC8, unchecked. */
    RangeBox(const UnkRangeDesc_80037668 &desc, const Fn8040Vector3 *position,
             const UnkRotation3 *rotation, int order,
             boost::weak_ptr<CharaColli::CharaColliBase> owner);

    /* The world matrix's rotation angles, in the owner's order (its UnkSlot7) after calling
     * the owner's UnkSlot29, or in the box's own order when the owner no longer exists. */
    virtual UnkRotation3 UnkSlot0();
    /* The box's centre as a vector. */
    virtual Fn8040Vector3 UnkSlot1();
    /* The box's rotation. */
    virtual const UnkRotation3 *UnkSlot2();
    /* The box's rotation order (the word at 0x24 of the box). */
    virtual int UnkSlot3();
    virtual void UnkSlot4(float *out0, float *out1, float *out2);
    /* Converts center into the box, calls UnkSlot21 and, when the owner still exists, UnkSlot18
     * with the owner's position, rotation and order. center must be non-null, unchecked. */
    virtual void UnkSlot5(const Fn8040Vector3 *center);
    /* Copies rotation into the box, calls UnkSlot21 and, when the owner still exists, UnkSlot18
     * with the owner's position, rotation and order. rotation must be non-null, unchecked. */
    virtual void UnkSlot6(const UnkRotation3 *rotation);
    /* Multiplies the centre and then the half sizes by vector component by component (through
     * UnkSlot5 and UnkSlot8; vector must be non-null, unchecked). */
    virtual void UnkSlot7(const Fn8040Vector3 *vector);
    /* Sets the half sizes, then calls UnkSlot20. */
    virtual void UnkSlot8(float x, float y, float z);
    virtual ~RangeBox();
    virtual bool UnkSlot10(const Sonicteam::System::Geometry::Line *segment,
                           UnkProbeHitPart_8001E9E8 *info);
    virtual bool UnkSlot11(const Sonicteam::System::Geometry::Line *segment,
                           UnkProbeHitPart_8001E9E8 *info);
    virtual bool UnkSlot12(const UnkSphere_80021C04 &sphere, UnkProbeHitPart_8001E9E8 *info);
    virtual bool UnkSlot13(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                           UnkProbeHitPart_8001E9E8 *info);
    /* Empty in this class. */
    virtual void UnkSlot14();
    /* Runs the test for other's kind (RangeBase's word at 0x14) from the table at 0x805E36A0:
     * sphere (0) or box (1). other must be one of those kinds, unchecked. */
    virtual bool UnkSlot16(RangeBase *other);
    virtual bool UnkSlot17(RangeBase *other, UnkProbeHitPart_8001E9E8 *info,
                           UnkProbeHitPart_8001E9E8 *otherInfo);
    /* Rebuilds the world matrix from the box's centre and rotation placed at position and rotation
     * in the given order, stores its translation in RangeBase's vector at 0x4 and its inverse at
     * 0x84. */
    virtual void UnkSlot18(const Fn8040Vector3 *position, const UnkRotation3 *rotation, int arg2);
    /* As UnkSlot18, with matrix in place of the position and rotation. matrix must be non-null,
     * unchecked. */
    virtual void UnkSlot19(const Fn8040Matrix34 *matrix);
    /* Sets RangeBase's float at 0x10 to the length of the half-size vector (the radius of the
     * box's bounding sphere). */
    virtual void UnkSlot20();
    /* Edge index (0 to 11) of the box in world space: 0 to 3 run along the third axis, 4 to 7
     * along the second and 8 to 11 along the first; the low two bits of the index within its group
     * of four pick the signs of the other two half sizes (index outside 0 to 7 counts as the third
     * group). */
    virtual Sonicteam::System::Geometry::Line UnkSlot22(int index);
    /* Corner of the box in world space: bits 0, 1 and 2 of corner pick the positive half size
     * along the first, second and third axis (else the negative one). */
    virtual Fn8040Vector3 UnkSlot23(int corner);

    /* Tests range, a box, against other, a sphere (0x8002A67C; placeholder name, from the kinds it
     * tests). The box's table uses it for kind 0, and RangePlane's table calls it for kind 0 too
     * (0x80034978), so it is not local to this file. Both must be non-null and of those kinds,
     * unchecked. */
    static bool TestSphere(RangeBase *range, RangeBase *other);
    /* Tests range, a box, against other, a box (0x80029ED0; placeholder name, from the kinds it
     * tests). The box's table uses it for kind 1, and RangePlane's table calls it for kinds 1 and 4
     * (0x80034958, 0x800348E0), so it is not local to this file. Both must be non-null and of box
     * kinds, unchecked. */
    static bool TestBox(RangeBase *range, RangeBase *other);
    /* The world matrix (0x8002A674; placeholder name). RangeCapsule and RangeCylinder call
     * it too. The const qualifiers of these two getters are inferred from the read-only box
     * in RangeCylinder::TestBox. */
    const Fn8040Matrix34 *fn_8002A674() const;
    /* The box's half sizes as a vector (0x8002988C; placeholder name). RangeCapsule and
     * RangeCylinder call it too. */
    Fn8040Vector3 fn_8002988C() const;
    /* Converts halfSize into the box (0x8002B34C; placeholder name). */
    void fn_8002B34C(const Fn8040Vector3 *halfSize) {
        m_box.m_halfSize = fn_8001DFE8(*halfSize);
    }
    /* Clamps value to -limit..limit and stores in region whether it lay below (0), inside (1) or
     * above (2) that range (0x8002B2BC; placeholder name, parameter order inferred). */
    float fn_8002B2BC(float value, float limit, int *region) {
        if (limit < value) {
            *region = 2;
            return limit;
        }
        if (value < -limit) {
            *region = 0;
            return -limit;
        }
        *region = 1;
        return value;
    }
    /* Classifies point (in the box's own space) per axis as fn_8002B2BC does and stores the three
     * results and their combination x + 3 * y + 9 * z (0x80029DA8; placeholder name). */
    void fn_80029DA8(const Fn8040Vector3 *point, int *x, int *y, int *z, int *region);
    /* Tests the sphere of centre center (in the box's own space) and radius against the box
     * (0x8002A704; placeholder name). info may be null. */
    bool fn_8002A704(const Fn8040Vector3 *center, UnkProbeHitPart_8001E9E8 *info, float radius);
    /* The unit normal of the face of a box of half sizes halfSize nearest to point, both in the
     * box's own space (0x8002CD30; placeholder name). */
    Fn8040Vector3 fn_8002CD30(const Fn8040Vector3 *point, const Fn8040Vector3 *halfSize);
    /* Tests segment (in the box's own space) against the box (0x8002CFAC; placeholder name). info
     * may be null. */
    bool fn_8002CFAC(const Sonicteam::System::Geometry::Line *segment,
                     UnkProbeHitPart_8001E9E8 *info);

    /* 0x2C */ UnkBox_8002DBC8 m_box;
    /* 0x54 */ Fn8040Matrix34 m_world;
    /* 0x84 */ Fn8040Matrix34 m_inverseWorld;
};
CHECK_OFFSETOF(RangeBox, m_box, 0x2C);
CHECK_OFFSETOF(RangeBox, m_world, 0x54);
CHECK_OFFSETOF(RangeBox, m_inverseWorld, 0x84);
CHECK_SIZEOF(RangeBox, 0xB4);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

#endif
