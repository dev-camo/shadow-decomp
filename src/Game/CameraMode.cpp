/* SonicteamUSA::System::Camera::CameraMode (described in Game/CameraModeUser.h), the base class
 * of the camera modes, with the parameter block it keeps (UnkCameraModeParams_8000EBB0). USA
 * (GUPE8P) 0x8000E88C-0x8000EC28. File name inferred from the class: the object holds the class's
 * vtable, type name and constructor. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). The vtable also makes the object carry a weak copy of the
 * inline UnkSlot4; the link keeps the copy in CameraModeMtnViewer's object (0x80008D48). The
 * comparison of two camera mode entries that follows (0x8000EC28) stays outside the unit: the code
 * after it destroys and sets up the members of those entries (0x8000ECDC, 0x8000EC44). */
#include "Game/CameraModeUser.h"

#include <cstring>

UnkCameraModeParams_8000EBB0::UnkCameraModeParams_8000EBB0() : field_0x24(0), field_0x28(0) {
    field_0x34.x = 0.0f;
    field_0x34.y = 0.0f;
    field_0x34.z = 0.0f;
    field_0x40.x = 0.0f;
    field_0x40.y = 0.0f;
    field_0x40.z = 0.0f;
    memset(field_0x2C, 0, sizeof(field_0x2C));
    memset(field_0x4C, 0, sizeof(field_0x4C));
}

UnkCameraModeParams_8000EBB0::UnkCameraModeParams_8000EBB0(const Fn8040Vector3 &arg0,
                                                           const Fn8040Vector3 &arg1, float arg2,
                                                           const Fn8040Vector2 &arg3, int arg4)
    : field_0x0(arg0, arg1, arg2, arg3), field_0x24(arg4), field_0x28(0) {
    field_0x34.x = 0.0f;
    field_0x34.y = 0.0f;
    field_0x34.z = 0.0f;
    field_0x40.x = 0.0f;
    field_0x40.y = 0.0f;
    field_0x40.z = 0.0f;
    memset(field_0x2C, 0, sizeof(field_0x2C));
    memset(field_0x4C, 0, sizeof(field_0x4C));
}

UnkCameraModeParams_8000EBB0::~UnkCameraModeParams_8000EBB0() {}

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

void CameraMode::fn_8000E928(UnkCameraModeEntry_801CCBF4 *entry, float arg1) {
    UnkSlot1(entry, arg1);
}

void CameraMode::fn_8000E8D8(UnkCameraModeEntry_801CCBF4 *entry) {
    if (field_0xA4 == 0) {
        UnkSlot2(entry);
    }
    field_0xA4++;
}

void CameraMode::fn_8000E88C(UnkCameraModeEntry_801CCBF4 *entry) {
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
