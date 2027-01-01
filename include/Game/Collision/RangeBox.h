#ifndef GAME_COLLISION_RANGEBOX_H
#define GAME_COLLISION_RANGEBOX_H

#include "Game/Collision/RangeBase.h"
#include "Game/Math/RotateOrder.h"
#include "Game/Math/ToRwV3d.h"
#include "Game/Collision/RangeBoxShape.h"
#include "Game/Collision/CollisionDetail.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

struct RangeDesc;

/* RangeBox (class name from RTTI, with RangeBase as its base): the range that
 * CharaColliBase::CreateRange makes for RANGE_BOX, and the base of RangePlane. It keeps a copy of
 * its description's shape, the shape's world matrix and that matrix's inverse. The virtual
 * functions are declared in the order of the vtable (USA (GUPE8P) 0x8051CAE4); GetEdge and
 * GetCorner are its own. RangeBase describes the others. */
class RangeBox : public RangeBase {
  public:
    /* Where a point lies along one axis of the box. The names of these three enumerations are
     * inferred. */
    enum Side { SIDE_NEGATIVE = 0, SIDE_INSIDE = 1, SIDE_POSITIVE = 2 };
    /* Where a point lies in relation to the whole box: x + 3 * y + 9 * z, with a Side for each
     * axis. The corners have the numbers of GetCorner; the regions that are not listed lie beyond
     * the edges. */
    enum Region {
        REGION_CORNER_0 = 0,
        REGION_CORNER_1 = 2,
        REGION_FACE_NEGATIVE_Z = 4,
        REGION_CORNER_2 = 6,
        REGION_CORNER_3 = 8,
        REGION_FACE_NEGATIVE_Y = 10,
        REGION_FACE_NEGATIVE_X = 12,
        REGION_INSIDE = 13,
        REGION_FACE_POSITIVE_X = 14,
        REGION_FACE_POSITIVE_Y = 16,
        REGION_CORNER_4 = 18,
        REGION_CORNER_5 = 20,
        REGION_FACE_POSITIVE_Z = 22,
        REGION_CORNER_6 = 24,
        REGION_CORNER_7 = 26
    };
    /* The numbers of the faces in the hits of SweepSphere. */
    enum Face {
        FACE_NEGATIVE_X = 0,
        FACE_POSITIVE_X = 1,
        FACE_NEGATIVE_Y = 2,
        FACE_POSITIVE_Y = 3,
        FACE_NEGATIVE_Z = 4,
        FACE_POSITIVE_Z = 5
    };

    /* desc.shape.data must point to a RangeBoxShape, unchecked. */
    RangeBox(const RangeDesc &desc, const Vector3 *position, const Angle3 *rotation,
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
    virtual ~RangeBox();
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
    /* One of the 12 edges in the world. The edges 0 to 3 run along the box's z axis, 4 to 7 along
     * its y axis and 8 to 11 along its x axis. In each group the low bit of index picks the side of
     * the box along the first of the other two axes and the next bit the side along the second: set
     * for the positive one. */
    virtual Sonicteam::System::Geometry::Line GetEdge(int index);
    /* One of the 8 corners in the world. Bits 0, 1 and 2 of index pick the side of the box along x,
     * y and z: set for the positive one. */
    virtual Vector3 GetCorner(int index);

    /* The tests of a box, range, against a sphere and against another box. RangePlane uses them,
     * too, so they are not local to the file. The types of the two ranges are not checked. */
    static bool TestRangeSphere(RangeBase *range, RangeBase *other);
    static bool TestRangeBox(RangeBase *range, RangeBase *other);
    /* These two are inline in the original too: their copies (USA (GUPE8P) 0x8002A674 and
     * 0x8002988C) stand behind the first function that calls each, and the North American Xbox
     * release expands both in other files, in RangeCapsule::TestRangeBox (0x3B8B0) and
     * RangeCylinder::TestRangeBox (0x403C0). const is inferred: the latter only reads its box. */
    const Matrix34 *GetWorldMatrix() const {
        return &m_world;
    }
    Vector3 GetHalfSize() const {
        return ToVector3(&m_box.m_halfSize);
    }
    void SetHalfSize(const Vector3 *halfSize) {
        m_box.m_halfSize = ToRwV3d(*halfSize);
    }
    /* Clamps value to -limit..limit and stores in side where it lay. */
    float ClampAxis(float value, float limit, Side *side) {
        if (limit < value) {
            *side = SIDE_POSITIVE;
            return limit;
        }
        if (value < -limit) {
            *side = SIDE_NEGATIVE;
            return -limit;
        }
        *side = SIDE_INSIDE;
        return value;
    }
    /* Tells where point, in the box's own space, lies along each axis and in relation to the whole
     * box (Region). The first form passes the box's half sizes to the second, which the PS2 release
     * (SLUS-21261) keeps as a function of its own (0x292640) and the GameCube compiler expands. */
    void ClassifyPoint(const Vector3 *point, Side *x, Side *y, Side *z, int *region);
    void ClassifyPoint(const Vector3 *point, const Vector3 &halfSize, Side *x, Side *y, Side *z,
                       int *region);
    /* The tests of a sphere and of a line in the box's own space, for the functions without
     * "Local", which turn the hit back. info may be null (see TestLine). radius comes second in the
     * North American Xbox release (0x37C00). */
    bool TestLocalSphere(const Vector3 *center, float radius, Collision::CollisionHitInfo *info);
    /* The unit normal of a face of the box with the half sizes halfSize, both in the box's own
     * space: the face that point lies farthest in front of, or the nearest one to a point inside
     * the box. */
    Vector3 FindFaceNormal(const Vector3 *point, const Vector3 *halfSize);
    bool TestLocalLine(const Sonicteam::System::Geometry::Line *segment,
                       Collision::CollisionHitInfo *info);

    /* 0x2C */ RangeBoxShape m_box;
    /* 0x54 */ Matrix34 m_world;
    /* 0x84 */ Matrix34 m_inverseWorld;
};
CHECK_OFFSETOF_GC(RangeBox, m_box, 0x2C);
CHECK_OFFSETOF_GC(RangeBox, m_world, 0x54);
CHECK_OFFSETOF_GC(RangeBox, m_inverseWorld, 0x84);
CHECK_SIZEOF_GC(RangeBox, 0xB4);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

#endif
