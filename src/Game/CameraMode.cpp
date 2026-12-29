/* SonicteamUSA::System::Camera::CameraMode (described in Game/CameraMode.h), the base class of the
 * camera modes. USA (GUPE8P) 0x8000E88C-0x8000EAE8. File name inferred from the class: the object
 * holds the class's vtable, type name and constructor. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). The vtable also makes the object carry a
 * weak copy of the inline OnInput; the link keeps the copy in CameraModeMtnViewer's object
 * (0x80008D48). The object ends with the implicit assignment of the parameter block, which the
 * constructor uses; the block's own functions follow in Game/CameraModeParam.cpp. */
#include "Game/CameraMode.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

CameraMode::CameraMode(const CameraModeParam *params, int unitIndex) {
    m_unitIndex = unitIndex;
    m_switchOnCount = 0;
    if (params != 0) {
        m_params = *params;
    }
}

CameraMode::~CameraMode() {}

void CameraMode::Update(float dt, CameraRequest *request) {
    OnUpdate(dt, request);
}

void CameraMode::SwitchOn(CameraRequest *request) {
    if (m_switchOnCount == 0) {
        OnSwitchOn(request);
    }
    m_switchOnCount++;
}

void CameraMode::SwitchOff(CameraRequest *request) {
    if (m_switchOnCount > 0) {
        m_switchOnCount--;
        if (m_switchOnCount == 0) {
            OnSwitchOff(request);
        }
    }
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
