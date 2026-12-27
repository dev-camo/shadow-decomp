/* Vehicle::AirWingModel (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/AirWing.h"
#include "Game/ResourceRequest.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* AirWing uses the same motion sequence as AirBolt with a different model and
 * one node, 8000. The names of the tables and descriptor are inferred. */
static const ExternalMotion s_motionCommands[5] = {
    {0x86, 0x74, 0x7D}, {0x86, 0x74, 0x7D}, {0x88, 0x76, 0x7F},
    {0x83, 0x71, 0x7A}, {0x80, 0x6E, 0x77},
};

static const u32 s_nodeIds[2] = {
    0x1F40,
    0,
};

static const VehicleModelMotionDesc s_bodyMotions[5] = {
    {0x5D, 7, 0}, {0x5D, 6, 1}, {0x5D, 9, 2}, {0x5D, 3, 3}, {0x5D, 0, 4},
};

static const VehicleModelPartDesc s_part = {
    -1, 0x17, 4, s_bodyMotions, 5,
};

static const VehicleModelDesc s_desc = {
    &s_part, 1, s_nodeIds, 1, s_motionCommands, 0x5D, 0x64,
};

namespace Vehicle {

AirWingModel::AirWingModel(BirdBase::BirdBase *owner) : BirdModelBase(owner, &s_desc) {}

AirWingModel::~AirWingModel() {}

void AirWingModel::LoadResources() {
    RequestResourceByIndex(0x17, REQUEST_FILE);
    RequestResourceByIndex(0x4, REQUEST_FILE);
    RequestResourceByIndex(0x5D, REQUEST_FILE);
}

} // namespace Vehicle
