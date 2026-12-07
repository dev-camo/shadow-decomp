/* Vehicle::AirBoltModel (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/AirBoltModel.h"
#include "Game/fn_8006_resource_list.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkAirBoltModelPart_80500354 {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ u32 field_0x4;
    /* 0x8 */ u32 field_0x8;
};
CHECK_SIZEOF(UnkAirBoltModelPart_80500354, 0xC);

struct UnkAirBoltModelGroup_80500390 {
    /* 0x00 */ s32 field_0x00;
    /* 0x04 */ s32 field_0x04;
    /* 0x08 */ s32 field_0x08;
    /* 0x0C */ const UnkAirBoltModelPart_80500354 *field_0x0C;
    /* 0x10 */ s32 field_0x10;
};
CHECK_SIZEOF(UnkAirBoltModelGroup_80500390, 0x14);

static const u32 lbl_80500318[15] = {
    0x86, 0x74, 0x7D, 0x86, 0x74, 0x7D, 0x88, 0x76, 0x7F, 0x83, 0x71, 0x7A, 0x80, 0x6E, 0x77,
};

static const UnkAirBoltModelPart_80500354 lbl_80500354[5] = {
    {0x5D, 7, 0}, {0x5D, 6, 1}, {0x5D, 9, 2}, {0x5D, 3, 3}, {0x5D, 0, 4},
};

static const UnkAirBoltModelGroup_80500390 lbl_80500390 = {
    -1, 0x5B, 4, lbl_80500354, 5,
};

static const u32 lbl_805003A4[7] = {
    0x1F40, 0x251C, 0x251D, 0x251E, 0x251F, 0x2520, 0x2521,
};

static const Vehicle::BirdBase::UnkBirdModelDesc_804CD5E4 lbl_805003C0 = {
    &lbl_80500390, 1, lbl_805003A4, 7, lbl_80500318, 0x5D, 0x64,
};

namespace Vehicle {

AirBoltModel::AirBoltModel(BirdBase::BirdBase *owner) : BirdModelBase(owner, &lbl_805003C0) {}

AirBoltModel::~AirBoltModel() {}

} // namespace Vehicle

extern "C" void fn_802C96A0(void) {
    fn_8006B50C(0x5B, 0);
    fn_8006B50C(0x4, 0);
    fn_8006B50C(0x5D, 0);
}
