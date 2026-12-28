#ifndef GAME_STAGEDEFAULTCAMERA_H
#define GAME_STAGEDEFAULTCAMERA_H

#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* Holder of a camera mode of the kind PJSCamera::Mode::General (class name unknown; placeholder
 * name after its constructor at USA 0x801CF3C0, defined with its destructor in
 * Game/StageDefaultCamera.cpp). The stage camera manager's implementation
 * (Game/StageCameraManager.cpp) keeps one at 0x10. */
class UnkModeHolder_801CF3C0 {
  public:
    UnkModeHolder_801CF3C0(int arg);
    ~UnkModeHolder_801CF3C0();

    /* Returns a copy of m_mode (name inferred). The linked copy at USA 0x801C98B8 follows the
     * stage camera manager's constructor, its first caller. */
    boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> GetMode() {
        return m_mode;
    }

    /* 0x00 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_mode;
};
CHECK_SIZEOF(UnkModeHolder_801CF3C0, 0x8);

#endif
