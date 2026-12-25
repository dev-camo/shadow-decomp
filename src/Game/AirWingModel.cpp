/* Vehicle::AirWingModel (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/AirWing.h"
#include "Game/ResourceRequest.h"
#include <dolphin/types.h>
#include "layout_check.h"

static const UnkModelCommand_804CD558 lbl_804CD558[5] = {
    {0x86, 0x74, 0x7D}, {0x86, 0x74, 0x7D}, {0x88, 0x76, 0x7F},
    {0x83, 0x71, 0x7A}, {0x80, 0x6E, 0x77},
};

static const u32 lbl_805F5A18[2] = {
    0x1F40,
    0,
};

static const UnkModelPart_804CD594 lbl_804CD594[5] = {
    {0x5D, 7, 0}, {0x5D, 6, 1}, {0x5D, 9, 2}, {0x5D, 3, 3}, {0x5D, 0, 4},
};

static const UnkModelGroup_804CD5D0 lbl_804CD5D0 = {
    -1, 0x17, 4, lbl_804CD594, 5,
};

static const UnkModelDesc_804CD5E4 lbl_804CD5E4 = {
    &lbl_804CD5D0, 1, lbl_805F5A18, 1, lbl_804CD558, 0x5D, 0x64,
};

namespace Vehicle {

AirWingModel::AirWingModel(BirdBase::BirdBase *owner) : BirdModelBase(owner, &lbl_804CD5E4) {}

AirWingModel::~AirWingModel() {}

} // namespace Vehicle

extern "C" void fn_801B4204(void) {
    RequestResourceByIndex(0x17, REQUEST_FILE);
    RequestResourceByIndex(0x4, REQUEST_FILE);
    RequestResourceByIndex(0x5D, REQUEST_FILE);
}
