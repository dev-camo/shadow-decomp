#ifndef GAME_PJSCAMERAMODE_H
#define GAME_PJSCAMERAMODE_H

#include "Game/CameraMode.h"
#include "Game/PJSCameraIds.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::PJSCameraMode (class name from RTTI): the base class of the PJSCamera camera modes.
 * Each mode's type info lists CameraMode and this class at offset 0, and its vtable has
 * CameraMode's six slots. This class's own vtable (0x8053C4CC) leaves the first four slots null
 * (pure) and keeps CameraMode's fifth: it overrides only the destructor, and adds no members (its
 * constructor only calls CameraMode's and stores the vtable at 0xA8). */
class PJSCameraMode : public SonicteamUSA::System::Camera::CameraMode {
  public:
    /* 0x801D0730: passes both arguments to CameraMode's constructor (0x8000E9BC), which copies
     * params when it is not null and stores the int argument at 0xA0 (the parameter names are
     * inferred). */
    PJSCameraMode(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);
    /* 0x801D06D8. */
    virtual ~PJSCameraMode();
};
CHECK_SIZEOF(PJSCameraMode, 0xAC);

} // namespace PJSCamera

#endif
