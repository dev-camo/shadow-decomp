/* PJSCamera::PJSCameraMode (described in PJSCameraMode.h), USA (GUPE8P)
 * 0x801D06D8-0x801D076C. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/PJSCameraMode.h"

using PJSCamera::PJSCameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;

PJSCameraMode::PJSCameraMode(const CameraModeParam *params, int unitIndex)
    : CameraMode(params, unitIndex) {}

PJSCameraMode::~PJSCameraMode() {}
