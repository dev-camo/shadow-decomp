#ifndef GAME_CAMERA_STAGEDEFAULTCAMERA_H
#define GAME_CAMERA_STAGEDEFAULTCAMERA_H

#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraAdjustParam;
class CameraMode;
class CameraModeParam;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

namespace PJSCamera {

/* The mode and the adjuster of a stage's default camera, and their parameters. The utility camera
 * and the camera after the player's death take values from here, too (names inferred). */
extern const int g_defaultCameraModeId;
extern int g_defaultCameraAdjustId;
extern const SonicteamUSA::System::Camera::CameraModeParam g_defaultCameraModeParam;
extern const SonicteamUSA::System::Camera::CameraAdjustParam g_defaultCameraAdjustParam;

/* The default camera of a stage (names inferred). Its mode is the default one of
 * StageBaseCamera. */
class StageDefaultCamera {
  public:
    StageDefaultCamera(int unitIndex);
    ~StageDefaultCamera();

    /* The linked copy (USA (GUPE8P) 0x801C98B8) follows the stage camera manager's constructor, its
     * first caller. */
    boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> GetMode() {
        return m_mode;
    }

    /* 0x00 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_mode;
};
CHECK_SIZEOF(StageDefaultCamera, 0x8);

} // namespace PJSCamera

#endif
