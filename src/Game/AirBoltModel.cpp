/* Vehicle::AirBoltModel (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/AirBoltModel.h"
#include "Game/ResourceRequest.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* Descriptor tables (names inferred). */
static const UnkModelCommand_804CD558 s_motionCommands[5] = {
    {0x86, 0x74, 0x7D}, {0x86, 0x74, 0x7D}, {0x88, 0x76, 0x7F},
    {0x83, 0x71, 0x7A}, {0x80, 0x6E, 0x77},
};

static const VehicleModelMotionDesc s_bodyMotions[5] = {
    {0x5D, 7, 0}, {0x5D, 6, 1}, {0x5D, 9, 2}, {0x5D, 3, 3}, {0x5D, 0, 4},
};

static const VehicleModelPartDesc s_part = {
    -1, 0x5B, 4, s_bodyMotions, 5,
};

static const u32 s_nodeIds[7] = {
    0x1F40, 0x251C, 0x251D, 0x251E, 0x251F, 0x2520, 0x2521,
};

static const VehicleModelDesc s_desc = {
    &s_part, 1, s_nodeIds, 7, s_motionCommands, 0x5D, 0x64,
};

namespace Vehicle {

AirBoltModel::AirBoltModel(BirdBase::BirdBase *owner) : BirdModelBase(owner, &s_desc) {}

AirBoltModel::~AirBoltModel() {}

void AirBoltModel::LoadResources() {
    RequestResourceByIndex(0x5B, REQUEST_FILE);
    RequestResourceByIndex(0x4, REQUEST_FILE);
    RequestResourceByIndex(0x5D, REQUEST_FILE);
}

} // namespace Vehicle
