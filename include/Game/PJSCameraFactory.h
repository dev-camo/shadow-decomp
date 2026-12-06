#ifndef GAME_PJSCAMERAFACTORY_H
#define GAME_PJSCAMERAFACTORY_H

#include <dolphin/types.h>
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::PJSCameraFactory (class name from RTTI, which lists
 * SonicteamUSA::System::Camera::CameraFactory as its base). Its layout is not recovered: the task
 * group's constructor allocates 0x24 bytes for it. */
class PJSCameraFactory {
  public:
    /* USA (GUPE8P) 0x801D048C: registers the camera mode and adjuster creators by name (behaviour
     * inferred from the names it passes). */
    PJSCameraFactory();

    /* 0x00 */ u8 field_0x0[0x24];
};
CHECK_SIZEOF(PJSCameraFactory, 0x24);

} // namespace PJSCamera

#endif
