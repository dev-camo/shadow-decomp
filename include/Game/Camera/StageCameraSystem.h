#ifndef GAME_CAMERA_STAGECAMERASYSTEM_H
#define GAME_CAMERA_STAGECAMERASYSTEM_H

#include "Game/Camera/ExternalCameraRequest.h"
#include "Game/Camera/SetCameraDataManager.h"
#include "Game/System/Singleton.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"
#include <vector>

namespace PJSCamera {

class StageCameraManager;

/* The cameras of the stage: the data of its set cameras and a stage camera manager for each player
 * (names inferred, that of the class from the alphabetical link order of the files). Addresses are
 * USA (GUPE8P) ones. */
class StageCameraSystem : public Sonicteam::System::Singleton<StageCameraSystem> {
  public:
    StageCameraSystem();
    ~StageCameraSystem();

    /* 0x801CE644: the manager at this place of the list, or null. The numbers of the camera units
     * fit as long as no manager has been removed. */
    StageCameraManager *GetStageCameraManager(u32 unitIndex);
    /* 0x801CE760, called when a manager is destroyed. After the last one this deletes the data of
     * the set cameras and switches off camera unit 1. */
    void RemoveStageCameraManager(StageCameraManager *manager);
    /* 0x801CE8CC: requests the data of the set cameras and creates the managers: two in a stage for
     * two players (StageInfo::FLAG_TWO_PLAYER), where it also switches on camera unit 1.
     * PJSCameraSystem::CreateTasks has to come first. */
    void InitStage(int stageNumber);

    /* 0x801CE9F4 and 0x801CEA54: remove and set the external camera of the base camera of the
     * mode's unit (StageBaseCamera). mode must not be empty. */
    void ClearExternalBaseCamera(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode);
    void SetExternalBaseCamera(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode,
                               int adjustId,
                               const SonicteamUSA::System::Camera::CameraAdjustParam *adjustParams,
                               u32 requestFlags, int flags);
    /* 0x801CF04C: see StageCameraManager::ResetCamera. */
    void ResetCamera(u32 unitIndex);

    /* The number of managers that InitStage created, or -1 when there is no stage. */
    /* 0x00 */ int m_count;
    /* 0x04 */ SetCameraDataManager *m_setData;
    /* 0x08 */ std::vector<StageCameraManager *> m_managers;
};
CHECK_SIZEOF(StageCameraSystem, 0x14);
CHECK_OFFSETOF(StageCameraSystem, m_setData, 0x04);
CHECK_OFFSETOF(StageCameraSystem, m_managers, 0x08);

/* 0x801CED24: makes a request and gives it to the stage camera manager of the mode's unit. mode
 * must not be empty; the other arguments are those of ExternalCameraRequest's constructor. The
 * result is empty when the unit has no stage camera manager.
 * (Names inferred. The North American Xbox release passes no object to this function (0x165180) and
 * the next one (0x165310), so they are free functions here. They are defined in
 * StageCameraSystem.cpp.) */
boost::weak_ptr<ExternalCameraRequest> CreateExternalCameraRequest(
    boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int flags, int adjustId,
    const SonicteamUSA::System::Camera::CameraAdjustParam *adjustParams, int returnAdjustId,
    const SonicteamUSA::System::Camera::CameraAdjustParam *returnAdjustParams, int returnFlags);
/* 0x801CEAD4: takes the request away from the stage camera manager when it still exists, and
 * empties the pointer. */
void ReleaseExternalCameraRequest(boost::weak_ptr<ExternalCameraRequest> &request);

} // namespace PJSCamera

#endif
