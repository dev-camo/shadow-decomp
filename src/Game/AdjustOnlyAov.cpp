/* PJSCamera::AdjustOnlyAov (described in Game/AdjustOnlyAov.h), USA (GUPE8P)
 * 0x801CFCCC-0x801CFDA4. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/AdjustOnlyAov.h"
#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"

using PJSCamera::AdjustOnlyAov;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraMode;

AdjustOnlyAov::~AdjustOnlyAov() {}

void AdjustOnlyAov::UnkSlot1(const UnkCameraModePoints_8000AA70 *, CameraMode *) {}

/* Copies the mode's start and end points and the float after them into the record at 0x64. */
void AdjustOnlyAov::UnkSlot2(CameraMode *mode, float) {
    fn_8000A544(&field_0x64, &mode->m_points.m_start);
}

CameraAdjust *AdjustOnlyAov::Create(const UnkCameraParams_8000B31C &params) {
    return new AdjustOnlyAov(params);
}

int AdjustOnlyAov::UnkSlot0() {
    return 3;
}
