#ifndef GAME_COLLISION_RANGECYLINDER_H
#define GAME_COLLISION_RANGECYLINDER_H

#include "Game/Collision/RangeBase.h"
#include "Game/Math/RotateOrder.h"
#include "Game/Collision/RangeCylinderShape.h"
#include "Game/Collision/CollisionDetail.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

struct RangeDesc;

/* RangeCylinder (class name from RTTI, with RangeBase as its base): the range that
 * CharaColliBase::CreateRange makes for RANGE_CYLINDER. It keeps a copy of its description's shape,
 * the shape's world matrix and that matrix's inverse, and its axis in the world. The virtual
 * functions are declared in the order of the vtable (USA (GUPE8P) 0x8051CBE4); RangeBase describes
 * them. */
class RangeCylinder : public RangeBase {
  public:
    /* desc.shape.data must point to a RangeCylinderShape, unchecked. */
    RangeCylinder(const RangeDesc &desc, const Vector3 *position, const Angle3 *rotation,
                  RotateOrder order, boost::weak_ptr<CharaColli::CharaColliBase> owner);

    virtual Angle3 GetWorldRotation();
    virtual Vector3 GetCenter();
    virtual const Angle3 *GetRotation();
    virtual RotateOrder GetRotateOrder();
    virtual void GetSize(float *x, float *y, float *z);
    virtual void SetCenter(const Vector3 *center);
    virtual void SetRotation(const Angle3 *rotation);
    virtual void Scale(const Vector3 *scale);
    virtual void SetSize(float x, float y, float z);
    virtual ~RangeCylinder();
    virtual bool TestLine(const Sonicteam::System::Geometry::Line *segment,
                          Collision::CollisionHitInfo *info);
    virtual bool TestVerticalLine(const Sonicteam::System::Geometry::Line *segment,
                                  Collision::CollisionHitInfo *info);
    virtual bool TestSphere(const Sonicteam::System::Geometry::Sphere &sphere,
                            Collision::CollisionHitInfo *info);
    virtual bool SweepSphere(const Sonicteam::System::Geometry::Sphere *sphere, Vector3 *motion,
                             Collision::CollisionHitInfo *info);
    virtual void DrawDebug();
    virtual bool DetectIntersectionByMyMethods(RangeBase *other);
    virtual bool DetectIntersectionByMyMethods(RangeBase *other, Collision::CollisionHitInfo *info,
                                               Collision::CollisionHitInfo *otherInfo);
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation, RotateOrder order);
    virtual void SetTransform(const Matrix34 *matrix);
    virtual void UpdateBoundingRadius();

    /* The test of a cylinder, range, against a box. RangePlane uses it, too, so it is not local to
     * the file. The types of the two ranges are not checked. */
    static bool TestRangeBox(const RangeBase *range, const RangeBase *other);
    /* Inline like those of RangeCapsule: the copies (USA (GUPE8P) 0x800314FC and 0x80032914) stand
     * behind the only function that calls each, the test of two cylinders and UpdateAxis. const is
     * inferred: the former only reads the other cylinder. The PS2 release (SLUS-21261) keeps the
     * copy of GetRadius (0x29BAB0). */
    const Matrix34 *GetWorldMatrix() const {
        return &m_world;
    }
    float GetHalfLength() const {
        return m_cylinder.m_halfLength;
    }
    float GetRadius() const {
        return m_cylinder.m_radius;
    }
    /* Sets m_axis and m_direction from the world matrix and the half length. */
    void UpdateAxis();
    /* The part of TestLine and TestVerticalLine behind their tests of the bounding sphere: first
     * the cap that the line starts in front of, if any, then the side. info may be null. */
    bool TestLineCapsAndSide(const Sonicteam::System::Geometry::Line *segment,
                             Collision::CollisionHitInfo *info);
    bool TestLineSide(const Sonicteam::System::Geometry::Line *segment,
                      Collision::CollisionHitInfo *info);
    /* The parts of SweepSphere for the two caps; it tests the side itself. start, end and delta are
     * the sphere's centre before and after the move and the move, in the cylinder's own space.
     * SweepSphereStartCap and SweepSphereEndCap test the flat part of the cap at minus and plus the
     * half length when the sphere moves towards it, SweepSphereRim the edge of the cap at z = capZ
     * (its first parameter in the North American Xbox release, 0x3E700). Like SweepSphere they
     * return whether there is a hit, shorten motion and fill in info, which may be null. */
    bool SweepSphereCaps(const Sonicteam::System::Geometry::Sphere *sphere, Vector3 *motion,
                         const Vector3 *start, const Vector3 *end, const Vector3 *delta,
                         Collision::CollisionHitInfo *info);
    bool SweepSphereStartCap(const Sonicteam::System::Geometry::Sphere *sphere, Vector3 *motion,
                             const Vector3 *start, const Vector3 *end, const Vector3 *delta,
                             Collision::CollisionHitInfo *info);
    bool SweepSphereEndCap(const Sonicteam::System::Geometry::Sphere *sphere, Vector3 *motion,
                           const Vector3 *start, const Vector3 *end, const Vector3 *delta,
                           Collision::CollisionHitInfo *info);
    bool SweepSphereRim(float capZ, const Sonicteam::System::Geometry::Sphere *sphere,
                        Vector3 *motion, const Vector3 *start, const Vector3 *delta,
                        Collision::CollisionHitInfo *info);

    /* 0x2C */ RangeCylinderShape m_cylinder;
    /* 0x50 */ Matrix34 m_world;
    /* 0x80 */ Matrix34 m_inverseWorld;
    /* The axis in the world, from the middle of one cap to that of the other, and its direction. */
    /* 0xB0 */ Sonicteam::System::Geometry::Line m_axis;
    /* 0xC8 */ Vector3 m_direction;
};
CHECK_OFFSETOF_GC(RangeCylinder, m_cylinder, 0x2C);
CHECK_OFFSETOF_GC(RangeCylinder, m_world, 0x50);
CHECK_OFFSETOF_GC(RangeCylinder, m_inverseWorld, 0x80);
CHECK_OFFSETOF_GC(RangeCylinder, m_axis, 0xB0);
CHECK_OFFSETOF_GC(RangeCylinder, m_direction, 0xC8);
CHECK_SIZEOF_GC(RangeCylinder, 0xD4);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* Stores the sine and cosine of the vector (x, y)'s angle from the x axis through sine and cosine
 * (USA (GUPE8P) 0x80031504; name inferred). sine and cosine must be non-null, unchecked. */
void GetDirectionSineCosine(float *sine, float *cosine, float y, float x);

#endif
