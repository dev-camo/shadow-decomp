#ifndef GAME_CAMERA_STAGEUTILITYCAMERA_H
#define GAME_CAMERA_STAGEUTILITYCAMERA_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
class CameraRequest;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

namespace PJSCamera {

/* The utility camera: a camera with the default camera's mode that the player controls. It takes
 * over when the player moves the sub stick, and during a parallel move
 * (Player::PlayerStatus::ParallelMove). The class name is inferred from the labels NoUtility and
 * CancelUtil of the set camera editor (SetCameraData), the other names from the code. */
class StageUtilityCamera {
  public:
    StageUtilityCamera(int unitIndex);
    ~StageUtilityCamera();

    void Activate();
    void Deactivate();

    /* The linked copy (USA (GUPE8P) 0x801CA8A0) follows the stage camera manager's state change
     * (0x801C9EA4), its first caller; Activate also calls it out of line. */
    bool HasRequest() {
        return m_request.get() != 0;
    }

    /* Also set while there is no request: the stage camera manager does so when the camera in use
     * has the same mode, which then gets the player's input itself. */
    /* 0x00 */ bool m_active;
    /* 0x04 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_mode;
    /* 0x0C */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraRequest> m_request;
};
CHECK_SIZEOF(StageUtilityCamera, 0x14);

} // namespace PJSCamera

#endif
