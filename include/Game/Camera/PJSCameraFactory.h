#ifndef GAME_CAMERA_PJSCAMERAFACTORY_H
#define GAME_CAMERA_PJSCAMERAFACTORY_H

#include "Game/Camera/CameraFactory.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::PJSCameraFactory (class name from RTTI): the camera factory of the game. The camera
 * manager gets it from the constructor of PJSCameraSystem, as a null pointer when the allocation
 * fails. */
class PJSCameraFactory : public SonicteamUSA::System::Camera::CameraFactory {
  public:
    /* Registers the game's camera modes and adjusters. */
    PJSCameraFactory();

    virtual SonicteamUSA::System::Camera::CameraTargetInfo *CreateTargetInfo();
    virtual ~PJSCameraFactory();
};
CHECK_SIZEOF(PJSCameraFactory, 0x24);

} // namespace PJSCamera

#endif
