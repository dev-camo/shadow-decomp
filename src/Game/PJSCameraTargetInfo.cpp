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
    field_0x0 = field_0xC = lbl_805E07A0;
    field_0x18 = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    field_0x24 = Fn8040Vector3(0.0f, 0.0f, -1.0f);
    field_0x30 = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    field_0x40.Clear();
    field_0x4C = lbl_805F1358;
}

} // namespace PJSCamera
