#ifndef GAME_CAMERA_PJSCAMERAMODE_H
#define GAME_CAMERA_PJSCAMERAMODE_H

#include "Game/Camera/CameraMode.h"
#include "Game/Camera/PJSCameraIds.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::PJSCameraMode (class name from RTTI): the base class of the game's own camera modes.
 * It adds only a destructor to CameraMode. The functions that are pure there stay pure in its
 * vtable (0x8053C4CC). */
class PJSCameraMode : public SonicteamUSA::System::Camera::CameraMode {
  public:
    /* 0x801D0730. params can be null: the mode keeps the default parameters then. */
    PJSCameraMode(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);
    /* 0x801D06D8. */
    virtual ~PJSCameraMode();
};
CHECK_SIZEOF_GC(PJSCameraMode, 0xAC);

} // namespace PJSCamera

#endif
