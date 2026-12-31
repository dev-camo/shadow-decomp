#ifndef GAME_CAMERA_STAGECAMERAMANAGER_H
#define GAME_CAMERA_STAGECAMERAMANAGER_H

#include "Game/Camera/ExternalCameraRequest.h"
#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* Addresses in this header are USA (GUPE8P) ones. */

/* The object at 0x2C of PJSCamera::StageCameraManager (placeholder name after the destructor at
 * 0x801C96A4, which deletes it; the class is unknown). The constructor sets the pointer to null and
 * nothing in StageCameraManager.cpp sets it otherwise. Only its virtual destructor is known:
 * the table pointer is at 0x4 and the destructor is its first virtual function. */
class UnkStageCameraObject_801C96A4 {
  public:
    /* 0x00 */ u32 field_0x0;

    virtual ~UnkStageCameraObject_801C96A4();
};

namespace PJSCamera {

class StageCameraManagerImpl;

/* Chooses the camera of one player in a stage: a set camera whose range the player is in, an
 * external request or the base camera, and the utility camera when the player asks for it. The
 * class name is the original's (type name at 0x804CF144), the names of its functions and members
 * are inferred. */
class StageCameraManager : public Task {
  public:
    /* The priorities of the requests for a stage's cameras. */
    enum Priority {
        PRIORITY_BASE = 1,
        PRIORITY_SET_CAMERA, /* for level 0, and one more for each level above it */
        PRIORITY_EXTERNAL = 19,
        PRIORITY_UTILITY,
        PRIORITY_DEAD
    };

    /* 0x801C97A8: unitIndex is the number of the camera unit and of its player. */
    StageCameraManager(Task *parent, int unitIndex);
    /* 0x801C96A4. */
    virtual ~StageCameraManager();
    /* 0x801C9504: does nothing while the player does not exist. */
    virtual void Update(float dt);

    /* 0x801C9304: removes the external camera of the base camera
     * (StageBaseCamera::ClearExternal). */
    void ClearExternalBaseCamera(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode);
    /* 0x801C934C: sets the external camera of the base camera (StageBaseCamera::SetExternal). */
    void SetExternalBaseCamera(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode,
                               int adjustId,
                               const SonicteamUSA::System::Camera::CameraAdjustParam *adjustParams,
                               u32 requestFlags, int flags);
    /* 0x801C93B4. */
    void RemoveRequest(boost::shared_ptr<ExternalCameraRequest> request);
    /* 0x801C948C: request is used until it is removed or a later one is added. */
    void AddRequest(boost::shared_ptr<ExternalCameraRequest> request);
    /* 0x801C94D4. */
    int GetUnitIndex();
    /* 0x801C94E0: starts again as at the beginning of the stage: the base camera is the default
     * one, and the next update chooses a camera without a transition. Also stops the shake of
     * camera unit 0. Does nothing during an external request. */
    void ResetCamera();

    static const char *s_name;

    /* 0x28 */ boost::scoped_ptr<StageCameraManagerImpl> m_impl;
    /* 0x2C */ UnkStageCameraObject_801C96A4 *field_0x2C;
};
CHECK_SIZEOF(StageCameraManager, 0x30);
CHECK_OFFSETOF(StageCameraManager, m_impl, 0x28);
CHECK_OFFSETOF(StageCameraManager, field_0x2C, 0x2C);

} // namespace PJSCamera

#endif
