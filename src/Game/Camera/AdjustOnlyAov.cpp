/* PJSCamera::AdjustOnlyAov (described in AdjustOnlyAov.h), USA (GUPE8P)
 * 0x801CFCCC-0x801CFDA4. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/AdjustOnlyAov.h"
#include "Game/Camera/CameraAdjust.h"
#include "Game/Camera/CameraModeUser.h"
#include "Game/Camera/PJSCameraIds.h"

using PJSCamera::AdjustOnlyAov;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraView;

AdjustOnlyAov::~AdjustOnlyAov() {}

void AdjustOnlyAov::OnStart(const CameraView *, CameraMode *) {}

void AdjustOnlyAov::AdjustPoints(CameraMode *mode, float) {
    m_view.SetPoints(mode->m_view);
}

CameraAdjust *AdjustOnlyAov::Create(const CameraAdjustParam &params) {
    return new AdjustOnlyAov(params);
}

int AdjustOnlyAov::GetId() {
    return Adjust::OnlyAov;
}
