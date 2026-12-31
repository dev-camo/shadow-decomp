/* SonicteamUSA::System::Camera::CameraModeUser (described in CameraModeUser.h), USA (GUPE8P)
 * 0x80009610-0x8000A2D4. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeUser.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

CameraModeUser::CameraModeUser(const CameraModeParam *params, int unitIndex)
    : CameraMode(params, unitIndex) {}

CameraModeUser::~CameraModeUser() {}

void CameraModeUser::OnUpdate(float dt, CameraRequest *request) {
    if (!m_updateCallback.IsEmpty()) {
        UpdateEventArgs args;
        args.m_dt = dt;
        args.m_request = request;
        m_updateCallback(args);
    }
}

void CameraModeUser::OnSwitchOn(CameraRequest *request) {
    if (!m_switchOnCallback.IsEmpty()) {
        SwitchEventArgs args;
        args.m_request = request;
        m_switchOnCallback(args);
    }
}

void CameraModeUser::OnSwitchOff(CameraRequest *request) {
    if (!m_switchOffCallback.IsEmpty()) {
        SwitchEventArgs args;
        args.m_request = request;
        m_switchOffCallback(args);
    }
}

CameraMode *CameraModeUser::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeUser(params, unitIndex);
}

boost::shared_ptr<CameraModeUser> CreateCameraModeUser(const CameraModeParam *params,
                                                       int unitIndex) {
    boost::shared_ptr<CameraMode> mode = CreateCameraMode(Mode::User, params, unitIndex);
    boost::shared_ptr<CameraModeUser> user = boost::dynamic_pointer_cast<CameraModeUser>(mode);
    return user;
}

void ReleaseCameraModeUser(boost::shared_ptr<CameraModeUser> &mode) {
    mode.reset();
}

int CameraModeUser::GetId() {
    return Mode::User;
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
