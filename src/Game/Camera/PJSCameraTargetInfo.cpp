#include "Game/Camera/PJSCameraTargetInfo.h"

namespace PJSCamera {

PJSCameraTargetInfo::PJSCameraTargetInfo() {
    Reset();
}

PJSCameraTargetInfo::~PJSCameraTargetInfo() {}

void PJSCameraTargetInfo::Copy(const SonicteamUSA::System::Camera::CameraTargetInfo *other) {
    *this = *static_cast<const PJSCameraTargetInfo *>(other);
}

void PJSCameraTargetInfo::Reset() {
    m_cameraTargetPos = m_velocity = g_zeroVector;
    m_up = Vector3(0.0f, 1.0f, 0.0f);
    m_forward = Vector3(0.0f, 0.0f, -1.0f);
    m_worldUp = Vector3(0.0f, 1.0f, 0.0f);
    m_playerStatus.Clear();
    m_subStick = g_zeroVector2;
}

} // namespace PJSCamera
