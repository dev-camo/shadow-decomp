#ifndef GAME_CAMERA_CAMERAMODESTOP_H
#define GAME_CAMERA_CAMERAMODESTOP_H

#include "Game/Camera/CameraMode.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraModeStop (class name from RTTI): a camera that stands still.
 * It takes over the points of unit 0's view when it is switched on, and no update changes them. */
class CameraModeStop : public CameraMode {
  public:
    CameraModeStop(const CameraModeParam *params, int unitIndex) : CameraMode(params, unitIndex) {}

    virtual int GetId();
    virtual void OnUpdate(float dt, CameraRequest *request);
    virtual void OnSwitchOn(CameraRequest *request);
    virtual void OnSwitchOff(CameraRequest *request);
    virtual ~CameraModeStop();

    /* The create function that CameraFactory registers (name inferred). */
    static CameraMode *Create(const CameraModeParam *params, int unitIndex);
};
CHECK_SIZEOF_GC(CameraModeStop, 0xAC);
CHECK_SIZEOF_PS2(CameraModeStop, 0xD0);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
