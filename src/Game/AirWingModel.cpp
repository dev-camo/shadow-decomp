/* Vehicle::AirWingModel (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/AirWing.h"
#include "Game/fn_8006_resource_list.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkAirWingModelPart_804CD594 {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ u32 field_0x4;
    /* 0x8 */ u32 field_0x8;
};
CHECK_SIZEOF(UnkAirWingModelPart_804CD594, 0xC);

struct UnkAirWingModelGroup_804CD5D0 {
    /* 0x00 */ s32 field_0x00;
    /* 0x04 */ s32 field_0x04;
    /* 0x08 */ s32 field_0x08;
    /* 0x0C */ const UnkAirWingModelPart_804CD594 *field_0x0C;
    /* 0x10 */ s32 field_0x10;
};
CHECK_SIZEOF(UnkAirWingModelGroup_804CD5D0, 0x14);

static const u32 lbl_804CD558[15] = {
    0x86, 0x74, 0x7D, 0x86, 0x74, 0x7D, 0x88, 0x76, 0x7F, 0x83, 0x71, 0x7A, 0x80, 0x6E, 0x77,
};

static const u32 lbl_805F5A18[2] = {
    0x1F40,
    0,
};

static const UnkAirWingModelPart_804CD594 lbl_804CD594[5] = {
    {0x5D, 7, 0}, {0x5D, 6, 1}, {0x5D, 9, 2}, {0x5D, 3, 3}, {0x5D, 0, 4},
};

static const UnkAirWingModelGroup_804CD5D0 lbl_804CD5D0 = {
    -1, 0x17, 4, lbl_804CD594, 5,
};

static const Vehicle::BirdBase::UnkBirdModelDesc_804CD5E4 lbl_804CD5E4 = {
    &lbl_804CD5D0, 1, lbl_805F5A18, 1, lbl_804CD558, 0x5D, 0x64,
};

namespace Vehicle {

AirWingModel::AirWingModel(BirdBase::BirdBase *owner) : BirdModelBase(owner, &lbl_804CD5E4) {}

AirWingModel::~AirWingModel() {}

} // namespace Vehicle

extern "C" void fn_801B4204(void) {
    fn_8006B50C(0x17, 0);
    fn_8006B50C(0x4, 0);
    fn_8006B50C(0x5D, 0);
}
