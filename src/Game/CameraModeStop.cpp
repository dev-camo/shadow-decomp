/* SonicteamUSA::System::Camera::CameraModeStop (described in Game/CameraModeStop.h), USA (GUPE8P)
 * 0x800092CC-0x80009610. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeStop.h"
#include "Game/UnkManager_80009548.h"

using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeStop;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeStop::~CameraModeStop() {}

void CameraModeStop::UnkSlot1(CameraRequest *, float) {}

void CameraModeStop::UnkSlot2(CameraRequest *) {
    fn_8000A544(&m_points, fn_80009370(UnkManager_80009548::Instance(), 0));
}

void CameraModeStop::UnkSlot3(CameraRequest *) {}

CameraMode *CameraModeStop::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeStop(params, arg1);
}

int CameraModeStop::UnkSlot0() {
    return -0x400;
}
