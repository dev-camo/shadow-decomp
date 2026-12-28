#ifndef GAME_STAGECAMERAMANAGER_H
#define GAME_STAGECAMERAMANAGER_H

#include "Game/ExternalCameraRequest.h"
#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* Addresses in this header are USA (GUPE8P) ones. */

class UnkStageCameraImpl_801CBB30;

/* The object at 0x2C of PJSCamera::StageCameraManager (placeholder name after the destructor at
 * 0x801C96A4, which deletes it; the class is unknown). The constructor sets the pointer to null and
 * nothing in Game/StageCameraManager.cpp sets it otherwise. Only its virtual destructor is known:
 * the table pointer is at 0x4 and the destructor is its first virtual function. */
class UnkStageCameraObject_801C96A4 {
  public:
    /* 0x00 */ u32 field_0x0;

    virtual ~UnkStageCameraObject_801C96A4();
};

namespace PJSCamera {

/* PJSCamera::StageCameraManager (class name from RTTI, type name at 0x804CF144): the task that
 * chooses the camera of one player from the stage's camera set data, the external camera requests
 * and a default camera mode. Its state is in an implementation object (see StageCameraManager.cpp).
 * Method names other than the constructor and destructor are inferred. */
class StageCameraManager : public Task {
  public:
    /* 0x801C97A8: index selects the player and camera (it is passed on wherever the camera code
     * takes an index). Creates the implementation and the stage camera post-process task under
     * the task group's field_0x4, builds the triggers from the stage's camera set data and sets
     * the default camera source. Unchecked preconditions: both allocations must succeed. A failed
     * allocation only skips the constructor: the implementation pointer is then dereferenced at
     * 0x801C9808, and the null post-process pointer is loaded at 0x801C9840 and passed to
     * ResetTransparency at 0x801C9844. The trigger builder (called at 0x801C9860) adds its own:
     * fn_80099954's manager must hold a SetCameraDataManager (passed to GetDataCount without a
     * check at 0x801C9B28), every entry pointer of that manager must be valid, every trigger
     * allocation must succeed (the null pointer is dereferenced at 0x801C9C20), and the entries
     * that get a trigger must stay alive until this manager's destructor deletes the triggers,
     * since the triggers keep and read them (see BuildTriggers). */
    StageCameraManager(Task *parent, int index);
    /* 0x801C96A4: deletes the object at 0x2C when there is one, then the implementation, whose
     * destructor removes this manager from fn_80099954's manager. */
    virtual ~StageCameraManager();
    /* 0x801C9504: does nothing more when the character info that PlayerManager::GetPlayerByUser
     * returns for the index is gone. Otherwise updates the flags (UpdateFlags), runs the update of
     * the current state and clears the flags of the frame. */
    virtual void Update(float dt);

    /* 0x801C9304: when mode is the external camera source's mode, clears that source; in state 1
     * the camera is then rebuilt from the sources. */
    void ClearExternal(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode);
    /* 0x801C934C: makes mode the external camera source with the values (see
     * UnkCameraSources_801C9200::SetExternal); in state 1 the camera is then rebuilt. */
    void SetExternal(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int arg1,
                     const SonicteamUSA::System::Camera::CameraAdjustParam *params, u32 flags,
                     int arg4);
    /* 0x801C93B4: removes request from the external camera requests and leaves state 3 when no
     * request is left. */
    void RemoveRequest(boost::shared_ptr<ExternalCameraRequest> request);
    /* 0x801C948C: adds request in front of the external camera requests and enters state 3. */
    void AddRequest(boost::shared_ptr<ExternalCameraRequest> request);
    /* 0x801C94D4: the index passed to the constructor. */
    int GetIndex();
    /* 0x801C94E0: unless an external request is active (state 3), stops the shake of camera unit 0
     * and returns to state 0. */
    void fn_801C94E0();

    static const char *s_name;

    /* 0x28 */ boost::scoped_ptr<UnkStageCameraImpl_801CBB30> m_impl;
    /* 0x2C */ UnkStageCameraObject_801C96A4 *field_0x2C;
};
CHECK_SIZEOF(StageCameraManager, 0x30);
CHECK_OFFSETOF(StageCameraManager, m_impl, 0x28);
CHECK_OFFSETOF(StageCameraManager, field_0x2C, 0x2C);

} // namespace PJSCamera

#endif
