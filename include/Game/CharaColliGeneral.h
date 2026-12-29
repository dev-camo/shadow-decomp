#ifndef GAME_CHARACOLLIGENERAL_H
#define GAME_CHARACOLLIGENERAL_H

#include "Game/CharaColliBaseCharInfo.h"
#include "Game/RangeBase.h"
#include "Game/RotateOrder.h"
#include "Game/Geometry.h"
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
    /* descs is an array of range descriptions that ends with an entry whose word at 0x4 is null;
     * the constructor passes each of the others to the range factory with position, rotation and
     * order. group, id and owner are passed on unchanged to CharaColliBaseCharInfo's constructor
     * (see CharaColliBody's constructor for their types). */
    CharaColliGeneral(const UnkRangeDesc_80037668 *descs, const Vector3 &position,
                      const Angle3 &rotation, RotateOrder order, u16 group, u16 id,
                      boost::weak_ptr<CharInfo> owner);
    virtual ~CharaColliGeneral();

    virtual u16 UnkSlot0();
    virtual void UnkSlot1(u32 selector);
    virtual void UnkSlot2(u32 selector);
    virtual const Vector3 *GetPosition();
    virtual const Angle3 *UnkSlot4();
    virtual RotateOrder GetRotateOrder();
    virtual Range::RangeBase *UnkSlot8(int index) const;
    virtual Range::RangeBase *UnkSlot9(u32 selector) const;
    virtual int UnkSlot10(int arg0) const;
    virtual int UnkSlot11(u32 selector) const;
    virtual void SetPosition(const Vector3 &position);
    virtual void SetRotation(const Angle3 &rotation);
    virtual void UnkSlot15(const Vector3 *vector);
    virtual void UnkSlot18(const ColorARGB &color);
    virtual void UnkSlot19(boost::weak_ptr<CharaColliBase> owner);
    virtual void UnkSlot20(int arg0, int arg1);
    virtual void UnkSlot21(int arg0, u32 selector);
    virtual Range::RangeBase *UnkSlot22(const Sonicteam::System::Geometry::Line *segment,
                                        Collision::CollisionHitInfo *info,
                                        Collision::CollisionFilter filter, std::intptr_t context);
    virtual Range::RangeBase *UnkSlot23(const Sonicteam::System::Geometry::Line *segment,
                                        Collision::CollisionHitInfo *info,
                                        Collision::CollisionFilter filter, std::intptr_t context);
    virtual Range::RangeBase *UnkSlot24(const Sonicteam::System::Geometry::Sphere *sphere,
                                        Collision::CollisionHitInfo *info,
                                        Collision::CollisionFilter filter, std::intptr_t context);
    virtual Range::RangeBase *UnkSlot25(const Sonicteam::System::Geometry::Sphere *sphere,
                                        Vector3 *motion, Collision::CollisionHitInfo *info,
                                        Collision::CollisionFilter filter, std::intptr_t context);
    virtual void DrawDebug();
    virtual void UnkSlot27();
    virtual void UnkSlot29();
    virtual bool UnkSlot30(CharaColliBase *other, Range::RangeBase **range,
                           Range::RangeBase **otherRange, Collision::CollisionDetail **detail,
                           Collision::CollisionDetail **otherDetail);
    virtual void UnkSlot31();
    virtual void UnkSlot32();
    virtual void UnkSlot33();

    /* 0x40 */ Vector3 m_position; /* name inferred from GetPosition and SetPosition */
    /* 0x4C */ Angle3 m_rotation;  /* name inferred from SetRotation */
    /* UnkSlot33 passes it to each range's slot 18 after the position and the rotation. */
    /* 0x58 */ RotateOrder m_rotateOrder;
    /* The number of ranges in m_ranges, which UnkSlot0 returns (name inferred). */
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
CHECK_OFFSETOF(CharaColliGeneral, m_rangeCount, 0x5C);
CHECK_OFFSETOF(CharaColliGeneral, m_ranges, 0x60);
CHECK_SIZEOF(CharaColliGeneral, 0x6C);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

#endif
