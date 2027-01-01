#ifndef GAME_COLLISION_CHARACOLLIGENERAL_H
#define GAME_COLLISION_CHARACOLLIGENERAL_H

#include "Game/Collision/CharaColliBase.h"
#include "Game/Collision/RangeBase.h"
#include "Game/Math/RotateOrder.h"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include <list>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliGeneral (class name from RTTI, with CharaColliBaseCharInfo and CharaColliBase as
 * bases): a collision object with any number of ranges. Its constructor (0x800C36D8) creates one
 * range for each entry of a description array; most slots pass their work on to every range in
 * turn. CharaColliManager::Create allocates 0x6C bytes for it (0x800C87C8). */
class CharaColliGeneral : public CharaColliBaseCharInfo {
  public:
    /* descs is an array of range descriptions that ends with an entry without shape data; the
     * constructor passes each of the others to CreateRange with position, rotation and order.
     * group, id and owner are passed on unchanged to CharaColliBaseCharInfo's constructor (see
     * CharaColliBody's constructor for their types). */
    CharaColliGeneral(const Range::RangeDesc *descs, const Vector3 &position,
                      const Angle3 &rotation, RotateOrder order, u16 group, u16 id,
                      boost::weak_ptr<CharInfo> owner);
    virtual ~CharaColliGeneral();

    virtual u16 GetRangeCount();
    virtual void Enable(u32 selector);
    virtual void Disable(u32 selector);
    virtual const Vector3 *GetPosition();
    virtual const Angle3 *GetRotation();
    virtual RotateOrder GetRotateOrder();
    virtual Range::RangeBase *GetRange(int index) const;
    virtual Range::RangeBase *GetRangeById(u32 selector) const;
    virtual int GetRangeFlags(int index) const;
    virtual int GetRangeFlagsById(u32 selector) const;
    virtual void SetPosition(const Vector3 &position);
    virtual void SetRotation(const Angle3 &rotation);
    virtual void Scale(const Vector3 *scale);
    virtual void SetDebugColor(const ColorARGB &color);
    virtual void SetRangeOwner(boost::weak_ptr<CharaColliBase> owner);
    virtual void SetRangeFlags(int flags, int index);
    virtual void SetRangeFlagsById(int flags, u32 selector);
    virtual Range::RangeBase *TestLine(const Sonicteam::System::Geometry::Line *segment,
                                       Collision::CollisionHitInfo *info,
                                       Collision::CollisionFilter filter, std::intptr_t context);
    virtual Range::RangeBase *TestVerticalLine(const Sonicteam::System::Geometry::Line *segment,
                                               Collision::CollisionHitInfo *info,
                                               Collision::CollisionFilter filter,
                                               std::intptr_t context);
    virtual Range::RangeBase *TestSphere(const Sonicteam::System::Geometry::Sphere *sphere,
                                         Collision::CollisionHitInfo *info,
                                         Collision::CollisionFilter filter, std::intptr_t context);
    virtual Range::RangeBase *SweepSphere(const Sonicteam::System::Geometry::Sphere *sphere,
                                          Vector3 *motion, Collision::CollisionHitInfo *info,
                                          Collision::CollisionFilter filter, std::intptr_t context);
    virtual void DrawDebug();
    virtual void UnkSlot27();
    virtual void UpdateTransform();
    virtual bool DetectIntersection(CharaColliBase *other, Range::RangeBase **range,
                                    Range::RangeBase **otherRange,
                                    Collision::CollisionDetail **detail,
                                    Collision::CollisionDetail **otherDetail);
    virtual void UpdateBoundingRadius();
    virtual void FollowOwner();
    virtual void UpdateRangeTransforms();

    /* 0x40 */ Vector3 m_position; /* name inferred from GetPosition and SetPosition */
    /* 0x4C */ Angle3 m_rotation;  /* name inferred from SetRotation */
    /* UpdateRangeTransforms passes it to each range's SetTransform after the position and the
     * rotation. */
    /* 0x58 */ RotateOrder m_rotateOrder;
    /* The number of ranges in m_ranges, which GetRangeCount returns (name inferred). */
    /* 0x5C */ u16 m_rangeCount;
    /* The ranges that the constructor creates, in the order of descs; the destructor deletes them
     * (name inferred). */
    /* 0x60 */ std::list<Range::RangeBase *> m_ranges;

  private:
    /* Reconstruction safeguard: the destructor deletes the ranges, so a memberwise copy would
     * delete them twice; the native copy and assignment are not recovered. */
    CharaColliGeneral(const CharaColliGeneral &);
    CharaColliGeneral &operator=(const CharaColliGeneral &);
};
CHECK_OFFSETOF(CharaColliGeneral, m_position, 0x40);
CHECK_OFFSETOF_GC(CharaColliGeneral, m_rangeCount, 0x5C);
CHECK_OFFSETOF(CharaColliGeneral, m_ranges, 0x60);
CHECK_SIZEOF_GC(CharaColliGeneral, 0x6C);
CHECK_SIZEOF_PS2(CharaColliGeneral, 0x70);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

#endif
