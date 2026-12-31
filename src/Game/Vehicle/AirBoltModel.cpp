/* Vehicle::AirBoltModel (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Vehicle/AirBoltModel.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Vehicle/VehicleFile.h"
#include "Game/Vehicle/VehicleMotionId.h"
#include <dolphin/types.h>
#include "layout_check.h"

using Vehicle::BirdBase::BirdModelBase;

/* Descriptor tables (names inferred). */
static const ExternalMotion s_motionCommands[BirdModelBase::MOTION_COUNT] = {
    /* MOTION_IDLE */
    {SH_FLY_WING, LTE_FLY_WING, RTE_FLY_WING},
    /* MOTION_FLY */
    {SH_FLY_WING, LTE_FLY_WING, RTE_FLY_WING},
    /* MOTION_CLIMB */
    {SH_UP_WING, LTE_UP_WING, RTE_UP_WING},
    /* MOTION_DIVE */
    {SH_FLY_FW, LTE_FLY_FW, RTE_FLY_FW},
    /* MOTION_DAMAGE */
    {SH_DAM_F_WING, LTE_DAM_F_WING, RTE_DAM_F_WING},
};

static const VehicleModelMotionDesc s_bodyMotions[BirdModelBase::MOTION_COUNT] = {
    {VehicleFile::AIRWING_MTP, AW_IDLE - VEHICLE_MOTION_BASE, BirdModelBase::MOTION_IDLE},
    {VehicleFile::AIRWING_MTP, AW_FLY_WING - VEHICLE_MOTION_BASE, BirdModelBase::MOTION_FLY},
    {VehicleFile::AIRWING_MTP, AW_UP_WING - VEHICLE_MOTION_BASE, BirdModelBase::MOTION_CLIMB},
    {VehicleFile::AIRWING_MTP, AW_FLY_FW - VEHICLE_MOTION_BASE, BirdModelBase::MOTION_DIVE},
    {VehicleFile::AIRWING_MTP, AW_DAM_F_WING - VEHICLE_MOTION_BASE, BirdModelBase::MOTION_DAMAGE},
};

static const VehicleModelPartDesc s_part = {
    -1,
    VehicleFile::WINGBKTHUNDERBOLT_DFF,
    VehicleFile::AW_BON,
    s_bodyMotions,
    BirdModelBase::MOTION_COUNT,
};

static const u32 s_nodeIds[7] = {
    0x1F40, 0x251C, 0x251D, 0x251E, 0x251F, 0x2520, 0x2521,
};

static const VehicleModelDesc s_desc = {
    &s_part, 1, s_nodeIds, 7, s_motionCommands, VehicleFile::AIRWING_MTP, VEHICLE_MOTION_BASE,
};

namespace Vehicle {

AirBoltModel::AirBoltModel(BirdBase::BirdBase *owner) : BirdModelBase(owner, &s_desc) {}

AirBoltModel::~AirBoltModel() {}

void AirBoltModel::LoadResources() {
    RequestResourceByIndex(VehicleFile::WINGBKTHUNDERBOLT_DFF, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::AW_BON, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::AIRWING_MTP, REQUEST_FILE);
}

} // namespace Vehicle
