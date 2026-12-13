#ifndef GAME_RANGESPHERE_H
#define GAME_RANGESPHERE_H

#include "Game/RangeBase.h"
#include "Game/UnkSphere_80035CEC.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

/* RangeSphere (class name from RTTI, with RangeBase as its base): the sphere range that
 * CharaColliBase's factory creates for kind 0 (USA (GUPE8P) 0x800376BC, 0x3C bytes). Its
 * constructor (0x80035C08) copies its description's sphere into 0x2C. Only the members that other
 * files use are declared here: the vtable is at 0x8051CCF4 and its own virtual functions are in
 * its unrecovered file. */
class RangeSphere : public RangeBase {
  public:
    virtual ~RangeSphere();

    /* The sphere's radius (slot 22). RangeBox's test against a sphere calls it through the vtable,
     * and the copy RangeSphere's vtable uses (0x8002A6FC) is the one kept in RangeBox's object,
     * after that test. */
    virtual float UnkSlot22() {
        return field_0x2C.m_radius;
    }

    /* 0x2C */ UnkSphere_80035CEC field_0x2C;
};
CHECK_SIZEOF(RangeSphere, 0x3C);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

#endif
