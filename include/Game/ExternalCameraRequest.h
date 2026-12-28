#ifndef GAME_EXTERNALCAMERAREQUEST_H
#define GAME_EXTERNALCAMERAREQUEST_H

#include "Game/CameraAdjustParam.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* Addresses in this header are USA (GUPE8P) ones. */

namespace PJSCamera {

/* The request of an object of the stage for a camera of its own, such as a vehicle's camera or a
 * camera motion. The stage camera manager of the mode's unit uses the latest request instead of a
 * set camera or the base camera. The class name is the original's (the type name of its shared
 * pointer's counter, 0x804CF218), the other names are inferred. */
class ExternalCameraRequest {
  public:
    /* The bits of m_flags. The objects of the game use only the last one (GunLift). */
    enum Flag {
        /* The utility camera can start. */
        FLAG_ALLOW_UTILITY = 0x1,
        /* The utility camera goes on when it is in use. */
        FLAG_KEEP_UTILITY = 0x2,
        /* StageCameraPostProcess does not fade the characters in front of the camera. */
        FLAG_NO_POST_PROCESS = 0x4,
        /* When the player dies, a camera with the default camera's mode starts anew. Without this
         * bit the camera stays where it is and looks at the player. */
        FLAG_DEFAULT_ON_DEATH = 0x8
    };

    /* 0x801C8B9C: the arguments are the values of the members. adjustParams and returnAdjustParams
     * are copied. They may be null, which stands for no time at all. */
    ExternalCameraRequest(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode,
                          int flags, int adjustId,
                          const SonicteamUSA::System::Camera::CameraAdjustParam *adjustParams,
                          int returnAdjustId,
                          const SonicteamUSA::System::Camera::CameraAdjustParam *returnAdjustParams,
                          int returnFlags);
    /* 0x801C8B30. */
    ~ExternalCameraRequest();

    /* The linked copy (0x801CA8D0) follows the stage camera manager's state change (0x801C9EA4),
     * its first caller. */
    boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> GetMode() {
        return m_mode;
    }

    /* 0x00 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_mode;
    /* 0x08 */ int m_flags; /* Flag */
    /* The adjuster (Adjust::Id) for the change to this camera, and its parameters. */
    /* 0x0C */ int m_adjustId;
    /* 0x10 */ SonicteamUSA::System::Camera::CameraAdjustParam m_adjustParams;
    /* The adjuster for the change to the set camera or the base camera that follows, its
     * parameters, and CameraRequest::Flag bits to add to that camera's request. With Adjust::Void
     * the camera that follows uses its own adjuster and none of these bits. */
    /* 0x3C */ int m_returnAdjustId;
    /* 0x40 */ SonicteamUSA::System::Camera::CameraAdjustParam m_returnAdjustParams;
    /* 0x6C */ int m_returnFlags;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    ExternalCameraRequest(const ExternalCameraRequest &);
    ExternalCameraRequest &operator=(const ExternalCameraRequest &);
};
CHECK_OFFSETOF(ExternalCameraRequest, m_adjustParams, 0x10);
CHECK_OFFSETOF(ExternalCameraRequest, m_returnAdjustParams, 0x40);
CHECK_SIZEOF(ExternalCameraRequest, 0x70);

/* 0x801CED24: makes a request and gives it to the stage camera manager of the mode's unit. mode
 * must not be empty; the other arguments are those of ExternalCameraRequest's constructor. The
 * result is empty when the unit has no stage camera manager.
 * (Names inferred. The North American Xbox release passes no object to this function (0x165180) and
 * the next one (0x165310), so they are free functions here. They are defined in
 * Game/StageCameraSystem.cpp.) */
boost::weak_ptr<ExternalCameraRequest> CreateExternalCameraRequest(
    boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int flags, int adjustId,
    const SonicteamUSA::System::Camera::CameraAdjustParam *adjustParams, int returnAdjustId,
    const SonicteamUSA::System::Camera::CameraAdjustParam *returnAdjustParams, int returnFlags);
/* 0x801CEAD4: takes the request away from the stage camera manager when it still exists, and
 * empties the pointer. */
void ReleaseExternalCameraRequest(boost::weak_ptr<ExternalCameraRequest> &request);

} // namespace PJSCamera

#endif
