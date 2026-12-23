/* The constructors and the destructor of the camera modes' parameter block, USA (GUPE8P)
 * 0x8000EAE8-0x8000EC28 (the original file name is unknown; the unit is named after the class).
 * They are not part of CameraMode's file: the destructor of CameraMode calls
 * ~UnkCameraModeParams_8000EBB0 (0x8000E984; in the E3 2005 prototype (G9SJ8P) 0x8001DF18), which
 * the game's automatic inlining would have expanded within one file. Whether the code behind
 * them, which belongs to CameraRequest (from 0x8000EC28), was in the same original file is open.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/CameraModeUser.h"

#include <cstring>

UnkCameraModeParams_8000EBB0::UnkCameraModeParams_8000EBB0() : field_0x24(0), field_0x28(0) {
    field_0x34.x = 0.0f;
    field_0x34.y = 0.0f;
    field_0x34.z = 0.0f;
    field_0x40.x = 0.0f;
    field_0x40.y = 0.0f;
    field_0x40.z = 0.0f;
    memset(field_0x2C, 0, sizeof(field_0x2C));
    memset(field_0x4C, 0, sizeof(field_0x4C));
}

UnkCameraModeParams_8000EBB0::UnkCameraModeParams_8000EBB0(const Vector3 &arg0, const Vector3 &arg1,
                                                           float arg2,
                                                           const UnkViewAngles_80171D6C &arg3,
                                                           int arg4)
    : field_0x0(arg0, arg1, arg2, arg3), field_0x24(arg4), field_0x28(0) {
    field_0x34.x = 0.0f;
    field_0x34.y = 0.0f;
    field_0x34.z = 0.0f;
    field_0x40.x = 0.0f;
    field_0x40.y = 0.0f;
    field_0x40.z = 0.0f;
    memset(field_0x2C, 0, sizeof(field_0x2C));
    memset(field_0x4C, 0, sizeof(field_0x4C));
}

UnkCameraModeParams_8000EBB0::~UnkCameraModeParams_8000EBB0() {}
