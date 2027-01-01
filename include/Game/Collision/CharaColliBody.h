#ifndef GAME_COLLISION_CHARACOLLIBODY_H
#define GAME_COLLISION_CHARACOLLIBODY_H

#include "Game/Collision/CharaColliBase.h"
#include "Game/Collision/RangeBase.h"
#include "Game/Math/RotateOrder.h"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliBody (class name from RTTI, with CharaColliBaseCharInfo and CharaColliBase as bases): a
 * collision object with one range. Its constructor (0x800C1544) creates the range from desc at its
 * position and rotation; most slots pass their work on to that range. CharaColliManager::Create
 * allocates 0x64 bytes for it (0x800C86EC). */
class CharaColliBody : public CharaColliBaseCharInfo {
  public:
    /* desc, position and rotation are passed on to CreateRange (with ROTATE_ORDER_XYZ, not with
     * order); group, id and owner are passed on unchanged to CharaColliBaseCharInfo's constructor.
     * group is unsigned: the creator functions zero-extend it (clrlwi) right before they call this
     * constructor, CharaColliBodyCharInfo's, CharaColliGeneralCharInfo's, CharaColliGeneral's and
     * CharaColliGeneralBone's, which all pass it down unchanged; the clrlwi are at 0x800C8720,
     * 0x800C8258, 0x800C8328, 0x800C87FC and 0x800C7FDC in USA (GUPE8P), 0x800C8ACC, 0x800C8604,
     * 0x800C86D4, 0x800C8BA8 and 0x800C8388 in Japan (GUPJ8P) and 0x800C8B08, 0x800C8640,
     * 0x800C8710, 0x800C8BE4 and 0x800C83C4 in PAL (GUPP8P). id is also unsigned: both forms of
     * CharaColliManager::Create forward their u16 argument without sign extension. */
    CharaColliBody(const Range::RangeDesc *desc, const Vector3 &position, const Angle3 &rotation,
                   RotateOrder order, u16 group, u16 id, boost::weak_ptr<CharInfo> owner);
    virtual ~CharaColliBody();

    virtual u16 GetRangeCount();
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
    /* CharaColliBodyCharInfo copies CharInfo::m_rotateOrder into it; UpdateRangeTransforms passes
     * it to the range's SetTransform after the position and the rotation. */
    /* 0x58 */ RotateOrder m_rotateOrder;
    /* The range, which the constructor creates and the destructor deletes (name inferred). */
    /* 0x5C */ Range::RangeBase *m_range;
    /* Not accessed by this class or CharaColliBodyCharInfo. */
    /* 0x60 */ u32 field_0x60;

  private:
    /* Reconstruction safeguard: the destructor deletes the range at 0x5C, so a memberwise copy
     * would delete it twice; the native copy and assignment are not recovered. */
    CharaColliBody(const CharaColliBody &);
    CharaColliBody &operator=(const CharaColliBody &);
};
CHECK_OFFSETOF(CharaColliBody, m_position, 0x40);
CHECK_OFFSETOF_GC(CharaColliBody, m_range, 0x5C);
CHECK_SIZEOF_GC(CharaColliBody, 0x64);
CHECK_SIZEOF_PS2(CharaColliBody, 0x70);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

#endif
