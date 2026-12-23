/* SonicteamUSA::System::Camera::CameraMode (described in Game/CameraModeUser.h), the base class
 * of the camera modes. USA (GUPE8P) 0x8000E88C-0x8000EAE8. File name inferred from the class: the
 * object holds the class's vtable, type name and constructor. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). The vtable also makes the object
 * carry a weak copy of the inline UnkSlot4; the link keeps the copy in CameraModeMtnViewer's object
 * (0x80008D48). The object ends with the implicit assignment of the parameter block, which the
 * constructor uses; the block's own functions follow in
 * Game/UnkCameraModeParams_8000EBB0.cpp. */
#include "Game/CameraModeUser.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

CameraMode::CameraMode(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    field_0xA0 = arg1;
    field_0xA4 = 0;
    if (params != 0) {
        m_params = *params;
    }
}

CameraMode::~CameraMode() {}

void CameraMode::fn_8000E928(CameraRequest *entry, float arg1) {
    UnkSlot1(entry, arg1);
}

void CameraMode::fn_8000E8D8(CameraRequest *entry) {
    if (field_0xA4 == 0) {
        UnkSlot2(entry);
    }
    field_0xA4++;
}

void CameraMode::fn_8000E88C(CameraRequest *entry) {
    if (field_0xA4 > 0) {
        field_0xA4--;
        if (field_0xA4 == 0) {
            UnkSlot3(entry);
        }
    }
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
