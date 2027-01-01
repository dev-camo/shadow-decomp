/* The motions of a character that drives a car (see VehicleCarDriver.h). The file name is inferred
 * from the contents and the link order: most files of this folder are linked in alphabetical order,
 * and this one stands between VehicleCar.cpp and VehicleCarMove.cpp. The file has its own .rodata
 * and .bss after VehicleCar.cpp's (the table starts at USA (GUPE8P) 0x804CE270, eight-byte aligned
 * after the car's last string). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Vehicle/VehicleCarDriver.h"

#include "Game/Resource/ResourceManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Vehicle/VehicleFile.h"
#include "Game/Vehicle/VehicleMotionId.h"

namespace Vehicle {

CarDriverMotions::CarDriverMotions() {
    m_isRequested = false;
}

bool CarDriverMotions::Request() {
    if (m_isRequested) {
        return false;
    }

    RequestResourceByIndex(VehicleFile::VHICLEMOTION_MTP, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::BIKE_MTP, REQUEST_FILE);
    m_isRequested = true;
    return true;
}

void CarDriverMotions::ClearRequest() {
    m_isRequested = false;
}

const ExternalMotion *CarDriverMotions::Get(CarType type, CarDriverMotion motion) {
    /* The numbers of the motions within the files. */
    static const ExternalMotion s_motionTable[4][CAR_DRIVER_MOTION_COUNT] = {
        /* CAR_TYPE_JEEP */
        {
            {SH_DRIVE_CRUZ, LTE_DRIVE_CRUZ, RTE_DRIVE_CRUZ},
            {SH_DRIVE_CRUZ_B, LTE_DRIVE_CRUZ_B, RTE_DRIVE_CRUZ_B},
            {SH_DRIVE_CRUZ_L, LTE_DRIVE_CRUZ_L, RTE_DRIVE_CRUZ_L},
            {SH_DRIVE_CRUZ_R, LTE_DRIVE_CRUZ_R, RTE_DRIVE_CRUZ_R},
            {SH_DRIVE_DAM, LTE_DRIVE_DAM, RTE_DRIVE_DAM},
            {SH_DRIVE_IDLE, LTE_DRIVE_IDLE, RTE_DRIVE_IDLE},
        },
        /* CAR_TYPE_OPEN */
        {
            {SH_DRIVE_CRUZ, LTE_DRIVE_CRUZ, RTE_DRIVE_CRUZ},
            {SH_DRIVE_CRUZ_B, LTE_DRIVE_CRUZ_B, RTE_DRIVE_CRUZ_B},
            {SH_DRIVE_CRUZ_L, LTE_DRIVE_CRUZ_L, RTE_DRIVE_CRUZ_L},
            {SH_DRIVE_CRUZ_R, LTE_DRIVE_CRUZ_R, RTE_DRIVE_CRUZ_R},
            {SH_DRIVE_DAM, LTE_DRIVE_DAM, RTE_DRIVE_DAM},
            {SH_DRIVE_IDLE, LTE_DRIVE_IDLE, RTE_DRIVE_IDLE},
        },
        /* CAR_TYPE_GUN */
        {
            {SH_DRIVE_CRUZ, LTE_DRIVE_CRUZ, RTE_DRIVE_CRUZ},
            {SH_DRIVE_CRUZ_B, LTE_DRIVE_CRUZ_B, RTE_DRIVE_CRUZ_B},
            {SH_DRIVE_CRUZ_L, LTE_DRIVE_CRUZ_L, RTE_DRIVE_CRUZ_L},
            {SH_DRIVE_CRUZ_R, LTE_DRIVE_CRUZ_R, RTE_DRIVE_CRUZ_R},
            {SH_DRIVE_DAM, LTE_DRIVE_DAM, RTE_DRIVE_DAM},
            {SH_DRIVE_IDLE, LTE_DRIVE_IDLE, RTE_DRIVE_IDLE},
        },
        /* CAR_TYPE_BIKE */
        {
            {SH_RIDE, LTE_RIDE, RTE_RIDE},
            {SH_RIDE_BACK, LTE_RIDE_BACK, RTE_RIDE_BACK},
            {SH_RIDE_CRUZ_L, LTE_RIDE_CRUZ_L, RTE_RIDE_CRUZ_L},
            {SH_RIDE_CRUZ_R, LTE_RIDE_CRUZ_R, RTE_RIDE_CRUZ_R},
            {SH_RIDE_DAM, LTE_RIDE_DAM, RTE_RIDE_DAM},
            {SH_RIDE_IDLE, LTE_RIDE_IDLE, RTE_RIDE_IDLE},
        },
    };
    static ExternalMotion s_motions;

    s_motions = s_motionTable[type][motion];

    u32 base;
    if (type == CAR_TYPE_BIKE) {
        base = ResourceManager::Instance()->GetMotionId(RESOURCE_VEHICLE, VehicleFile::BIKE_MTP);
    } else {
        base = ResourceManager::Instance()->GetMotionId(RESOURCE_VEHICLE,
                                                        VehicleFile::VHICLEMOTION_MTP);
    }

    s_motions.body += base;
    s_motions.leftHand += base;
    s_motions.rightHand += base;
    return &s_motions;
}

} // namespace Vehicle
