/* The motions of a character that drives a car (see Game/CarDriverMotions.h). The file has its own
 * .rodata and .bss after Game/TVehicleCar.cpp's (the table starts at USA (GUPE8P) 0x804CE270,
 * eight-byte aligned after the car's last string). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/CarDriverMotions.h"

#include "Game/ResourceManager.h"
#include "Game/ResourceRequest.h"

namespace Vehicle {

/* The resource indices of the two files. */
enum {
    MOTION_DATA_BIKE = 0x5E, /* BIKE.MTP */
    MOTION_DATA_CAR = 0x64   /* VHICLEMOTION.MTP */
};

CarDriverMotions::CarDriverMotions() {
    m_isRequested = false;
}

bool CarDriverMotions::Request() {
    if (m_isRequested) {
        return false;
    }

    RequestResourceByIndex(MOTION_DATA_CAR, REQUEST_FILE);
    RequestResourceByIndex(MOTION_DATA_BIKE, REQUEST_FILE);
    m_isRequested = true;
    return true;
}

void CarDriverMotions::ClearRequest() {
    m_isRequested = false;
}

const ExternalMotion *CarDriverMotions::Get(CarType type, CarDriverMotion motion) {
    /* The numbers of the motions within the files. */
    static const ExternalMotion s_motionTable[4][CAR_DRIVER_MOTION_COUNT] = {
        {{14, 0, 7}, {15, 1, 8}, {16, 2, 9}, {17, 3, 10}, {18, 4, 11}, {19, 5, 12}},
        {{14, 0, 7}, {15, 1, 8}, {16, 2, 9}, {17, 3, 10}, {18, 4, 11}, {19, 5, 12}},
        {{14, 0, 7}, {15, 1, 8}, {16, 2, 9}, {17, 3, 10}, {18, 4, 11}, {19, 5, 12}},
        {{26, 3, 14}, {28, 4, 16}, {31, 7, 19}, {32, 8, 20}, {33, 9, 21}, {34, 10, 22}},
    };
    static ExternalMotion s_motions;

    s_motions = s_motionTable[type][motion];

    u32 base;
    if (type == CAR_TYPE_BIKE) {
        base = ResourceManager::Instance()->GetMotionId(RESOURCE_VEHICLE, MOTION_DATA_BIKE);
    } else {
        base = ResourceManager::Instance()->GetMotionId(RESOURCE_VEHICLE, MOTION_DATA_CAR);
    }

    s_motions.body += base;
    s_motions.leftHand += base;
    s_motions.rightHand += base;
    return &s_motions;
}

} // namespace Vehicle
