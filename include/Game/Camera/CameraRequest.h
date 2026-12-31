#ifndef GAME_CAMERA_CAMERAREQUEST_H
#define GAME_CAMERA_CAMERAREQUEST_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraAdjust;
class CameraAdjustParam;
class CameraMode;

/* SonicteamUSA::System::Camera::CameraRequest (class name from RTTI): asks a camera unit to use a
 * mode. A unit keeps its requests in the order of their priorities. The first one is the current
 * one: its mode gives the unit's view, and its adjuster leads the camera there from the view that
 * the unit had before.
 *
 * The other names are inferred. m_priority and m_adjust go with the labels "Prio" and "Adjust" in
 * the camera window of the E3 2005 prototype (G9SJ8P, 0x8000D12C). */
class CameraRequest {
  public:
    /* The set camera editor in the North American Xbox release has check boxes with the labels
     * ResetStart, NoColli and NoLookColli, and a set camera passes these settings on as three of
     * the flags. The name of the other flag is inferred. */
    enum Flag {
        /* PJSCamera::CameraModeGeneral tries to start behind the player, then at the sides and in
         * front. When there is no room on any side, it starts at the view that the camera has, as
         * without the flag. */
        FLAG_RESET_START = 0x1,
        /* The mode is switched on and updated even while another request is the current one. */
        FLAG_KEEP_RUNNING = 0x2,
        /* For the modes with a fixed look point (PJSCamera::CameraModeFixLook and its two sisters):
         * with the first of these flags they run no collision process, with the second they run
         * PJSCamera::Collision::ProcessDeltaMoveNoLook in place of ProcessRay2Eye. */
        FLAG_NO_COLLI = 0x4,
        FLAG_NO_LOOK_COLLI = 0x8
    };

    /* Creates the adjuster that the camera factory has under adjustId, from params. params may be
     * null for an id without a create function. */
    CameraRequest(boost::shared_ptr<CameraMode> mode, int priority, int adjustId,
                  const CameraAdjustParam *params, int flags);
    ~CameraRequest();

    /* Replaces the adjuster, unless it is running: returns false then. */
    bool ChangeAdjust(int adjustId, const CameraAdjustParam *params);

    /* The linked copy at USA (GUPE8P) 0x801CA8B0 follows the stage camera manager's state change
     * (0x801C9EA4), its first caller. */
    boost::shared_ptr<CameraMode> GetMode() {
        return m_mode;
    }

    /* 0x00 */ boost::shared_ptr<CameraMode> m_mode;
    /* 0x08 */ int m_priority;
    /* 0x0C */ int m_adjustId;
    /* Null when the id has no create function. The request owns the adjuster. */
    /* 0x10 */ CameraAdjust *m_adjust;
    /* 0x14 */ u32 m_flags;

  private:
    /* Reconstruction safeguards: copying would share m_adjust; no copy is known. */
    CameraRequest(const CameraRequest &);
    CameraRequest &operator=(const CameraRequest &);
};
CHECK_OFFSETOF(CameraRequest, m_priority, 0x8);
CHECK_OFFSETOF(CameraRequest, m_adjustId, 0xC);
CHECK_OFFSETOF(CameraRequest, m_adjust, 0x10);
CHECK_OFFSETOF(CameraRequest, m_flags, 0x14);
CHECK_SIZEOF(CameraRequest, 0x18);

/* Asks the unit of mode to use mode: creates a request and puts it among the unit's requests by its
 * priority. The arguments are those of CameraRequest's constructor. mode must not be empty. (Names
 * inferred. These two are free functions: the North American Xbox release passes the arguments of
 * this one on the stack (0x2BA30).) */
boost::shared_ptr<CameraRequest> CreateCameraRequest(boost::shared_ptr<CameraMode> mode,
                                                     int priority, int adjustId,
                                                     const CameraAdjustParam *params, int flags);
/* Gives up the caller's pointer to the request. The last one deletes it and removes it from the
 * unit. */
void ReleaseCameraRequest(boost::shared_ptr<CameraRequest> &request);
/* Whether request stands before other among the requests of a unit: its priority is not lower (name
 * inferred). */
bool HasPriorityOver(const CameraRequest *request, const CameraRequest *other);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
