#ifndef GAME_RANGEPLANE_H
#define GAME_RANGEPLANE_H

#include "Game/RangeBox.h"
#include "Game/RotateOrder.h"
#include "layout_check.h"

struct UnkRangeDesc_80037668;

namespace SonicteamUSA {
namespace System {
namespace Range {

/* RangePlane (class name from RTTI, with RangeBox as its base): the range that CharaColliBase's
 * factory creates for kind 4 (USA (GUPE8P) 0x80037834). It adds no members to RangeBox, whose
 * size it is allocated with (0xB4 bytes), and keeps every virtual function of RangeBox but the
 * destructor and UnkSlot16 (vtable at 0x8051CC7C). */
class RangePlane : public RangeBox {
  public:
    /* Constructs the RangeBox from the same arguments, then sets RangeBase's kind word at 0x14 to
     * 4 and calls UnkSlot18 (position, rotation, order) and UnkSlot20 again (0x80034A1C;
     * parameter names as in RangeBox). */
    RangePlane(const UnkRangeDesc_80037668 &desc, const Vector3 *position,
               const UnkRotation3 *rotation, RotateOrder order,
               boost::weak_ptr<CharaColli::CharaColliBase> owner);

    virtual ~RangePlane();
    /* Runs the test for other's kind (RangeBase's word at 0x14) from the table at 0x8051CC48:
     * sphere (0), box (1), capsule (2), cylinder (3) or plane (4). other must be one of those
     * kinds, unchecked. */
    virtual bool UnkSlot16(RangeBase *other);
};
CHECK_SIZEOF(RangePlane, 0xB4);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

#endif
