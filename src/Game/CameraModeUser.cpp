/* SonicteamUSA::System::Camera::CameraModeUser (described in Game/CameraModeUser.h), USA (GUPE8P)
 * 0x80009610-0x8000A2D4. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeUser.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

CameraModeUser::CameraModeUser(const CameraModeParam *params, int arg1)
    : CameraMode(params, arg1) {}

CameraModeUser::~CameraModeUser() {}

void CameraModeUser::UnkSlot1(CameraRequest *entry, float arg1) {
    if (!m_callback.IsEmpty()) {
        UpdateEventArgs args;
        args.m_dt = arg1;
        args.m_request = entry;
        m_callback(args);
    }
}

void CameraModeUser::UnkSlot2(CameraRequest *entry) {
    if (!field_0xAC.IsEmpty()) {
        SwitchEventArgs args;
        args.m_request = entry;
        field_0xAC(args);
    }
}

void CameraModeUser::UnkSlot3(CameraRequest *entry) {
    if (!field_0xB8.IsEmpty()) {
        SwitchEventArgs args;
        args.m_request = entry;
        field_0xB8(args);
    }
}

CameraMode *CameraModeUser::Create(const CameraModeParam *params, int arg1) {
    return new CameraModeUser(params, arg1);
}

boost::shared_ptr<CameraModeUser> CreateCameraModeUser(const CameraModeParam *params,
                                                       int unitIndex) {
    boost::shared_ptr<CameraMode> mode = CreateCameraMode(-0x3FE, params, unitIndex);
    boost::shared_ptr<CameraModeUser> user = boost::dynamic_pointer_cast<CameraModeUser>(mode);
    return user;
}

void ReleaseCameraModeUser(boost::shared_ptr<CameraModeUser> &mode) {
    mode.reset();
}

int CameraModeUser::UnkSlot0() {
    return -0x3FE;
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
