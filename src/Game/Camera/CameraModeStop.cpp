/* SonicteamUSA::System::Camera::CameraModeStop (described in CameraModeStop.h), USA (GUPE8P)
 * 0x800092CC-0x80009610. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeStop.h"
#include "Game/Camera/CameraManager.h"

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraModeStop;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeStop::~CameraModeStop() {}

void CameraModeStop::OnUpdate(float, CameraRequest *) {}

void CameraModeStop::OnSwitchOn(CameraRequest *) {
    m_view.SetPoints(CameraManager::Instance()->GetView(0));
}

void CameraModeStop::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeStop::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeStop(params, unitIndex);
}

int CameraModeStop::GetId() {
    return Mode::Stop;
}
