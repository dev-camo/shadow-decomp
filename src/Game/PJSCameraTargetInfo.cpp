#include "Game/PJSCameraTargetInfo.h"

namespace PJSCamera {

PJSCameraTargetInfo::PJSCameraTargetInfo() {
    UnkSlot0();
}

PJSCameraTargetInfo::~PJSCameraTargetInfo() {}

void PJSCameraTargetInfo::UnkSlot1(const SonicteamUSA::System::Camera::CameraTargetInfo *other) {
    *this = *static_cast<const PJSCameraTargetInfo *>(other);
}

void PJSCameraTargetInfo::UnkSlot0() {
    m_cameraTargetPos = field_0xC = g_zeroVector;
    field_0x18 = Vector3(0.0f, 1.0f, 0.0f);
    field_0x24 = Vector3(0.0f, 0.0f, -1.0f);
    field_0x30 = Vector3(0.0f, 1.0f, 0.0f);
    m_playerStatus.Clear();
    field_0x4C = g_zeroVector2;
}

} // namespace PJSCamera
