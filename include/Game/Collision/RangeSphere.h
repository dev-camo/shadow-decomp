#ifndef GAME_COLLISION_RANGESPHERE_H
#define GAME_COLLISION_RANGESPHERE_H

#include "Game/Collision/RangeBase.h"
#include "Game/Math/RotateOrder.h"
#include "Game/Collision/RangeSphereShape.h"
#include "Game/Collision/CollisionDetail.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

struct RangeDesc;

/* RangeSphere (class name from RTTI, with RangeBase as its base): the range that
 * CharaColliBase::CreateRange makes for RANGE_SPHERE. It keeps a copy of its description's shape
 * and has no rotation. The virtual functions are declared in the order of the vtable (USA (GUPE8P)
 * 0x8051CCF4); GetRadius and SetRadius are its own. RangeBase describes the others. */
class RangeSphere : public RangeBase {
  public:
    /* desc.shape.data must point to a RangeSphereShape, unchecked. */
    RangeSphere(const RangeDesc &desc, const Vector3 *position,
                boost::weak_ptr<CharaColli::CharaColliBase> owner);

    virtual Angle3 GetWorldRotation();
    virtual Vector3 GetCenter();
    virtual const Angle3 *GetRotation();
    virtual void GetSize(float *x, float *y, float *z);
    virtual void SetCenter(const Vector3 *center);
    virtual void SetRotation(const Angle3 *rotation);
    virtual void Scale(const Vector3 *scale);
    virtual void SetSize(float x, float y, float z);
    virtual ~RangeSphere();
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

    /* RangeBox's test against a sphere calls it as a virtual function, too, and behind that test,
     * in RangeBox's object, stands the copy that this class's vtable uses (0x8002A6FC). const is
     * inferred. */
    virtual float GetRadius() const {
        return m_sphere.m_radius;
    }
    virtual void SetRadius(float radius);

    /* 0x2C */ RangeSphereShape m_sphere;
};
CHECK_SIZEOF_GC(RangeSphere, 0x3C);
CHECK_SIZEOF_PS2(RangeSphere, 0x50);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* The tests against the sphere around center with the given radius (names inferred; the place of
 * radius among the parameters is from the North American Xbox release, 0x41B50-0x42410).
 * RangeCapsule uses them, too, for a capsule of almost no length and for the ends of others, and
 * RangeBox uses the last one for its corners, with the radius 0. Each returns whether there is a
 * hit and stores it in info, which may be null. */
bool TestLineSphere(const Vector3 &center, float radius,
                    const Sonicteam::System::Geometry::Line *segment,
                    SonicteamUSA::System::Collision::CollisionHitInfo *info);
/* segment has to be vertical. */
bool TestVerticalLineSphere(const Vector3 &center, float radius,
                            const Sonicteam::System::Geometry::Line *segment,
                            SonicteamUSA::System::Collision::CollisionHitInfo *info);
bool TestSphereSphere(const Vector3 &center, float radius,
                      const Sonicteam::System::Geometry::Sphere &sphere,
                      SonicteamUSA::System::Collision::CollisionHitInfo *info);
/* sphere moves by motion, which is shortened to the way up to the hit. */
bool SweepSphereSphere(const Vector3 &center, float radius,
                       const Sonicteam::System::Geometry::Sphere *sphere, Vector3 *motion,
                       SonicteamUSA::System::Collision::CollisionHitInfo *info);

/* An empty shared pointer (USA (GUPE8P) 0x805EE0A0; name inferred). CharaColliBase::CreateRange and
 * RangeTriangle's constructors make the weak owner of their ranges from it, so those ranges have no
 * owner. */
extern const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> g_emptyOwner;

#endif
