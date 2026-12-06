#ifndef GAME_ADJUSTCOSROT_H
#define GAME_ADJUSTCOSROT_H

#include "Game/CameraAdjust.h"
#include "Game/ExternalCameraRequest.h"

/* PJSCamera::AdjustCosRot (class name from RTTI): the camera adjuster that PJSCameraFactory
 * registers under "CosRot" with the id 4. Its file is not recovered. */

extern "C" {
/* Creates an AdjustCosRot with new (0xCC bytes, constructor 0x80358F04) and returns it, or null
 * when the allocation fails (placeholder name; the create functions of the recovered adjusters are
 * named Create). */
SonicteamUSA::System::Camera::CameraAdjust *fn_80358BD0(const UnkCameraParams_8000B31C &params);
}

#endif
