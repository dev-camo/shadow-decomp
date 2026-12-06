#ifndef GAME_CAMERAMODEFIXLOOKCHAR_H
#define GAME_CAMERAMODEFIXLOOKCHAR_H

#include "Game/CameraModeUser.h"

/* PJSCamera::CameraModeFixLookChar (class name from RTTI): the camera mode that PJSCameraFactory
 * registers under "FixLookChar" with the id 14. Its file is not recovered. */

extern "C" {
/* Creates a CameraModeFixLookChar with new (0xD0 bytes, constructor 0x801FAA04) and returns it,
 * or null when the allocation fails (placeholder name; the create functions of the recovered modes
 * are named Create). */
SonicteamUSA::System::Camera::CameraMode *fn_801FA718(const UnkCameraModeParams_8000EBB0 *params,
                                                      int arg1);
}

#endif
