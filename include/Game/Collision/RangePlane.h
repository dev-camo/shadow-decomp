#ifndef GAME_COLLISION_RANGEPLANE_H
#define GAME_COLLISION_RANGEPLANE_H

#include "Game/Collision/RangeBox.h"
#include "Game/Math/RotateOrder.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

/* RangePlane (class name from RTTI, with RangeBox as its base): the range that
 * CharaColliBase::CreateRange makes for RANGE_PLANE. It is a box in all but its type: it has no
 * members of its own, and only the destructor and the first DetectIntersectionByMyMethods are its
 * own (vtable at USA (GUPE8P) 0x8051CC7C). */
class RangePlane : public RangeBox {
  public:
    RangePlane(const RangeDesc &desc, const Vector3 *position, const Angle3 *rotation,
               RotateOrder order, boost::weak_ptr<CharaColli::CharaColliBase> owner);

    virtual ~RangePlane();
    virtual bool DetectIntersectionByMyMethods(RangeBase *other);
};
CHECK_SIZEOF_GC(RangePlane, 0xB4);
CHECK_SIZEOF_PS2(RangePlane, 0xF0);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

#endif
