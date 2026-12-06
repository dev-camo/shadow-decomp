#ifndef GAME_CAMERAMODEGENERAL_H
#define GAME_CAMERAMODEGENERAL_H

#include "Game/CameraModeUser.h"

/* PJSCamera::CameraModeGeneral (class name from RTTI): the camera mode that PJSCameraFactory
 * registers under "General" with the id 10. Its file is not recovered. */

extern "C" {
/* Creates a CameraModeGeneral with new (0xB0 bytes, constructor 0x801C2168) and returns it, or
 * null when the allocation fails (placeholder name; the create functions of the recovered modes
 * are named Create). */
SonicteamUSA::System::Camera::CameraMode *fn_801C200C(const UnkCameraModeParams_8000EBB0 *params,
                                                      int arg1);
}

#endif
