/* PJSCamera::AdjustOnlyAov (described in Game/AdjustOnlyAov.h), USA (GUPE8P)
 * 0x801CFCCC-0x801CFDA4. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/AdjustOnlyAov.h"
#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"

using PJSCamera::AdjustOnlyAov;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraView;

AdjustOnlyAov::~AdjustOnlyAov() {}

void AdjustOnlyAov::UnkSlot1(const CameraView *, CameraMode *) {}

/* Copies the mode's points and roll into the record at 0x64. */
void AdjustOnlyAov::UnkSlot2(CameraMode *mode, float) {
    field_0x64.SetPoints(mode->m_points);
}

CameraAdjust *AdjustOnlyAov::Create(const CameraAdjustParam &params) {
    return new AdjustOnlyAov(params);
}

int AdjustOnlyAov::UnkSlot0() {
    return 3;
}
