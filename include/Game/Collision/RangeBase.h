#ifndef GAME_COLLISION_RANGEBASE_H
#define GAME_COLLISION_RANGEBASE_H

/* Nothing in this header uses ToRwV3d.h, but the range classes do. The include is inferred: in the
 * files that keep their whole .rodata, the zero templates of ToRwV3d.h stand directly in front of
 * the type names of CharaColliBase.h, which includes this header (USA (GUPE8P) 0x804B6728 in
 * FleetHolder.cpp). */
#include "Game/Collision/RangeType.h"
#include "Game/Math/RotateOrder.h"
#include "Game/Math/ToRwV3d.h"
#include "Game/Math/Geometry.h"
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
 * (RangeSphere, RangeBox, RangeCapsule, RangeCylinder, RangePlane and RangeTriangle). A range is
 * one shape of a collision object. CharaColliBase::CreateRange makes it from a description
 * (RangeDesc.h), whose shape stands relative to the object; SetTransform places it in the
 * world. A CollisionResult refers to the range that was hit.
 *
 * The 22 virtual functions are declared in the order of the vtable (0x8051CA78); those that it
 * leaves null are pure, the destructor included. DetectIntersectionByMyMethods has its name from
 * texts of the Xbox releases. The other names of functions and members are inferred. */
class RangeBase {
  public:
    /* What UpdateTransformFlags finds in the place of the shape on its collision object (bits of
     * m_transformFlags; names inferred). They are constants of the class rather than enumerators:
     * that function loads the last three from memory (USA (GUPE8P) 0x805F19C8 to 0x805F19CA). */
    static const u8 TRANSFORM_HAS_OFFSET = 1; /* the centre is not the zero vector */
    static const u8 TRANSFORM_ROTATED_X = 2;
    static const u8 TRANSFORM_ROTATED_Y = 4;
    static const u8 TRANSFORM_ROTATED_Z = 8;

    /* position is that of the collision object, for a RangeTriangle a point of the triangle. The
     * constructor leaves m_boundingRadius and m_transformFlags alone. owner is taken by value:
     * RangeBox's and RangeCapsule's constructors copy theirs into a temporary for the call and
     * destroy it afterwards (USA (GUPE8P) 0x8002DAD0-0x8002DAFC, 0x80030960-0x8003098C). */
    RangeBase(s32 type, const Vector3 &position, u32 flags, u32 id,
              boost::weak_ptr<CharaColli::CharaColliBase> owner);

    /* The rotation of the shape in the world. A box, a capsule and a cylinder take it from their
     * world matrix, after the owner has brought it up to date; a sphere and a triangle have none
     * and return the zero rotation. */
    virtual Angle3 GetWorldRotation() = 0;
    /* The centre and the rotation of the shape on its collision object, and the order of the
     * rotation's angles, which is ROTATE_ORDER_XYZ in this class. */
    virtual Vector3 GetCenter() = 0;
    virtual const Angle3 *GetRotation() = 0;
    virtual RotateOrder GetRotateOrder();
    /* The size of the shape: the half sizes of a box or a plane, the radius (x) and the half length
     * (z) of a capsule or a cylinder, the radius (x) of a sphere. Null pointers are skipped, except
     * by a sphere, which does not check x. */
    virtual void GetSize(float *x, float *y, float *z) = 0;
    /* These four change the shape; a triangle ignores them, and a sphere ignores a rotation. The
     * first three also place it anew if the owner still exists. */
    virtual void SetCenter(const Vector3 *center) = 0;
    virtual void SetRotation(const Angle3 *rotation) = 0;
    /* Multiplies the centre and the size by scale, each component by its own. */
    virtual void Scale(const Vector3 *scale) = 0;
    virtual void SetSize(float x, float y, float z) = 0;
    virtual ~RangeBase() = 0;
    /* Test a line, a vertical line, a sphere and a sphere that moves by motion against the shape. A
     * hit goes to info. SweepSphere shortens motion to the way up to the hit, to nothing if the
     * sphere touches the shape from the start. info may be null, but a box does not check that for
     * every line. A triangle is never hit. */
    virtual bool TestLine(const Sonicteam::System::Geometry::Line *segment,
                          Collision::CollisionHitInfo *info) = 0;
    virtual bool TestVerticalLine(const Sonicteam::System::Geometry::Line *segment,
                                  Collision::CollisionHitInfo *info) = 0;
    virtual bool TestSphere(const Sonicteam::System::Geometry::Sphere &sphere,
                            Collision::CollisionHitInfo *info) = 0;
    virtual bool SweepSphere(const Sonicteam::System::Geometry::Sphere *sphere, Vector3 *motion,
                             Collision::CollisionHitInfo *info) = 0;
    /* CharaColliBase's DrawDebug calls the first for its ranges and its slot 27 the second. Both
     * are empty, and so is every range class's own DrawDebug, also in the E3 2005 prototype
     * (G9SJ8P) and the RC1 prototype (disc ID GUPP8P). */
    virtual void DrawDebug();
    virtual void UnkSlot15();
    /* Test this range against another one, whose type has to be the same or a lower one
     * (CharaColliBase's slot 30 calls the function of the range with the higher type). The first
     * form tells only whether they touch. The second is for the hits of spheres: otherInfo gets the
     * hit of other on this range, info that of this range on other, and either may be null. It is
     * false unless other is a sphere, and only a RangeSphere fills info in.
     *
     * The name is the one that the Xbox releases print in both functions ("Range Pointer is NULL in
     * RangeBox::DetectIntersectionByMyMethods.(1)" and "(2)", North American release 0x37210 and
     * 0x37550). Their compiler turns the order of overloaded functions in a vtable round, but the
     * two stand in this order there, too, so one of them may have been called something else. */
    virtual bool DetectIntersectionByMyMethods(RangeBase *other) = 0;
    virtual bool DetectIntersectionByMyMethods(RangeBase *other, Collision::CollisionHitInfo *info,
                                               Collision::CollisionHitInfo *otherInfo) = 0;
    /* Place the shape in the world: at position, turned by rotation in the given order, or by
     * matrix. Its centre goes to m_position. The two have one name: they stand the other way round
     * in the vtables of the Xbox releases, as that compiler places overloaded functions (North
     * American release, RangeBox's at 0x42B67C). */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation,
                              RotateOrder order) = 0;
    virtual void SetTransform(const Matrix34 *matrix) = 0;
    /* Sets m_boundingRadius from the size. */
    virtual void UpdateBoundingRadius() = 0;
    /* Sets m_transformFlags from the centre and the rotation. */
    virtual void UpdateTransformFlags();

    /* Has the owner bring the places of its ranges up to date (CharaColliBase's slot 29), if it
     * still exists. */
    void UpdateOwnerTransform();
    /* The owner's rotate order, or ROTATE_ORDER_XYZ when it no longer exists. */
    RotateOrder GetOwnerRotateOrder();
    /* Whether the spheres around this range and other, which hold them completely, overlap. */
    bool TestBoundingSpheres(const RangeBase *other) const;
    /* Whether point is not farther than radius from segment, which has to be vertical. closest gets
     * the point of the segment that is nearest to point, and distanceSq the square of their
     * distance. Both may be null, and neither is written when point is too far away in x and z
     * alone. */
    static bool IsNearVerticalLine(const Vector3 *point,
                                   const Sonicteam::System::Geometry::Line *segment, float radius,
                                   Vector3 *closest, float *distanceSq);

    /* Matching workaround: an inferred inline member. The original has one copy of this code, at
     * USA (GUPE8P) 0x800C14A4, directly after CharaColliBody's SetRangeOwner, the first function in
     * the link that calls it, and CharaColliGeneral's SetRangeOwner calls that copy too
     * (0x800C3558), which is how this compiler places the out-of-line copy of an inline function
     * that is not expanded: its body calls the weak pointer's assignment, itself called out of
     * line. Revisit when the original declaration is found. */
    void SetOwner(boost::weak_ptr<CharaColli::CharaColliBase> owner) {
        m_owner = owner;
    }

    /* The PS2 release (SLUS-21261) keeps copies of these two (0x33A830, 0x298720). */
    s32 GetType() const {
        return m_type;
    }
    const Vector3 *GetPosition() const {
        return &m_position;
    }

    /* The centre of the shape in the world, and the radius of the sphere around it that holds the
     * whole shape. */
    /* 0x04 */ Vector3 m_position;
    /* 0x10 */ float m_boundingRadius;
    /* 0x14 */ s32 m_type;          /* RangeType */
    /* 0x18 */ u8 m_transformFlags; /* only RangeSphere tests one, the first */
    /* Set by the constructor. CharaColliGeneral can clear it for one of its ranges, which its test
     * against another collision object and its bounding radius then leave out; the queries still
     * find it. */
    /* 0x19 */ bool m_enabled;
    /* From the description (RangeDesc). The high 4 bits of m_flags are the kind of the surface, and
     * the queries and the callers of the hits filter by the others. An object can be asked for its
     * range with a given m_id. */
    /* 0x1C */ u32 m_flags;
    /* 0x20 */ u32 m_id;
    /* The collision object that the range belongs to and that deletes it. */
    /* 0x24 */ boost::weak_ptr<CharaColli::CharaColliBase> m_owner;

  private:
    /* Reconstruction safeguard: the owner deletes its range (CharaColliBody's destructor), so a
     * range must not be copied. The original's own copy constructor and assignment are not
     * known. */
    RangeBase(const RangeBase &);
    RangeBase &operator=(const RangeBase &);
};
CHECK_OFFSETOF_GC(RangeBase, m_position, 0x4);
CHECK_OFFSETOF_GC(RangeBase, m_type, 0x14);
CHECK_OFFSETOF_GC(RangeBase, m_flags, 0x1C);
CHECK_OFFSETOF_GC(RangeBase, m_owner, 0x24);
CHECK_SIZEOF_GC(RangeBase, 0x2C);

/* The angles of the matrix's rotation for the given order (GetRotXYZ, GetRotYXZ or GetRotZXY; name
 * inferred). For any other value the first form leaves angles alone and the second returns zero
 * angles. The original has both: the GameCube keeps a copy of the second in RangeBox's object (USA
 * (GUPE8P) 0x80029418), which RangeCapsule (0x8002DCF0) and RangeCylinder (0x80030B44) call too,
 * and the PS2 release (SLUS-21261) one of the first (0x291A70). angles and matrix must be non-null,
 * unchecked. */
inline void MatrixToRotation(Angle3 *angles, const Matrix34 *matrix, RotateOrder order) {
    switch (order) {
    case ROTATE_ORDER_XYZ:
        GetRotXYZ(angles, matrix);
        break;
    case ROTATE_ORDER_YXZ:
        GetRotYXZ(angles, matrix);
        break;
    case ROTATE_ORDER_ZXY:
        GetRotZXY(angles, matrix);
        break;
    }
}
inline Angle3 MatrixToRotation(const Matrix34 *matrix, RotateOrder order) {
    Angle3 angles;
    MatrixToRotation(&angles, matrix, order);
    return angles;
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

#endif
