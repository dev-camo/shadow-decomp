#ifndef GAME_COLLISION_RANGECAPSULE_H
#define GAME_COLLISION_RANGECAPSULE_H

#include "Game/Collision/RangeBase.h"
#include "Game/Math/RotateOrder.h"
#include "Game/Collision/RangeCapsuleShape.h"
#include "Game/Collision/CollisionDetail.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

struct RangeDesc;

/* RangeCapsule (class name from RTTI, with RangeBase as its base): the range that
 * CharaColliBase::CreateRange makes for RANGE_CAPSULE. It keeps a copy of its description's shape,
 * the shape's world matrix and that matrix's inverse, and its axis in the world. The virtual
 * functions are declared in the order of the vtable (USA (GUPE8P) 0x8051CB68); RangeBase describes
 * them. */
class RangeCapsule : public RangeBase {
  public:
    /* desc.shape.data must point to a RangeCapsuleShape, unchecked. */
    RangeCapsule(const RangeDesc &desc, const Vector3 *position, const Angle3 *rotation,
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
    virtual ~RangeCapsule();
    /* The line tests take a capsule of almost no length for a sphere. Otherwise they test the ends
     * and the side in the order in which the line reaches them. */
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

    /* The test of a capsule, range, against a box. RangePlane uses it, too, so it is not local to
     * the file. The types of the two ranges are not checked. */
    static bool TestRangeBox(RangeBase *range, RangeBase *other);
    /* Inline functions of the original (names inferred). The copy of GetWorldMatrix (USA (GUPE8P)
     * 0x80031EE4) stands in RangeCylinder.cpp, behind the only function that calls it, the test of
     * a cylinder against a capsule (const is inferred from there). That of GetHalfLength
     * (0x8002F2C0) stands behind TestRangeBox, the first function that calls it. The PS2 release
     * (SLUS-21261) keeps one of GetAxis (0x29BAF0), behind the same test. */
    const Matrix34 *GetWorldMatrix() const {
        return &m_world;
    }
    float GetHalfLength() const {
        return m_capsule.m_halfLength;
    }
    const Sonicteam::System::Geometry::Line &GetAxis() const {
        return m_axis;
    }
    /* Matching workaround: no copy of this function is known. It is inferred from RangeCylinder's,
     * of which the PS2 release has one, and from the code: with the member itself
     * UpdateBoundingRadius, TestLine, the test against a sphere and the cylinder's against a
     * capsule differ. Revisit if a release with a copy turns up. */
    float GetRadius() const {
        return m_capsule.m_radius;
    }
    /* Sets m_axis and m_direction from the world matrix and the half length. */
    void UpdateAxis();
    /* The parts of the line tests: one end of the capsule, for TestLine and for TestVerticalLine,
     * and its side. Of the sphere around center only the half that lies towards direction counts.
     * inside is set when the line starts inside the infinite cylinder of the side but beyond its
     * ends. info may be null. */
    bool TestLineCap(const Vector3 &center, const Vector3 &direction,
                     const Sonicteam::System::Geometry::Line *segment,
                     Collision::CollisionHitInfo *info);
    bool TestLineSide(const Sonicteam::System::Geometry::Line *segment, bool *inside,
                      Collision::CollisionHitInfo *info);
    bool TestVerticalLineCap(const Vector3 &center, const Vector3 &direction,
                             const Sonicteam::System::Geometry::Line *segment,
                             Collision::CollisionHitInfo *info);

    /* 0x2C */ RangeCapsuleShape m_capsule;
    /* 0x50 */ Matrix34 m_world;
    /* 0x80 */ Matrix34 m_inverseWorld;
    /* The axis of the straight part in the world, and its direction from start to end. */
    /* 0xB0 */ Sonicteam::System::Geometry::Line m_axis;
    /* 0xC8 */ Vector3 m_direction;
};
CHECK_OFFSETOF_GC(RangeCapsule, m_capsule, 0x2C);
CHECK_OFFSETOF_GC(RangeCapsule, m_world, 0x50);
CHECK_OFFSETOF_GC(RangeCapsule, m_inverseWorld, 0x80);
CHECK_OFFSETOF_GC(RangeCapsule, m_axis, 0xB0);
CHECK_OFFSETOF_GC(RangeCapsule, m_direction, 0xC8);
CHECK_SIZEOF_GC(RangeCapsule, 0xD4);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* The tests of a sphere against the capsule around segment with the given radius (names inferred;
 * the place of radius and halfLength among the parameters is from the North American Xbox release,
 * 0x3BFB0 and 0x3C530). halfLength is half the length of segment; a capsule of almost no length is
 * taken for a sphere. RangeBox uses the second one for its edges, with the radius 0. Both return
 * whether there is a hit and store it in info, which may be null. */
bool TestSphereCapsule(const Sonicteam::System::Geometry::Line *segment, float radius,
                       float halfLength, const Sonicteam::System::Geometry::Sphere *sphere,
                       SonicteamUSA::System::Collision::CollisionHitInfo *info);
/* sphere moves by motion, which is shortened to the way up to the hit. */
bool SweepSphereCapsule(const Sonicteam::System::Geometry::Line *segment, float radius,
                        float halfLength, const Sonicteam::System::Geometry::Sphere *sphere,
                        Vector3 *motion, SonicteamUSA::System::Collision::CollisionHitInfo *info);

#endif
