#ifndef GAME_STAGECAMERASYSTEM_H
#define GAME_STAGECAMERASYSTEM_H

#include "Game/ExternalCameraRequest.h"
#include "Game/Singleton.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"
#include <vector>

namespace PJSCamera {

class SetCameraDataManager;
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

} // namespace PJSCamera

#endif
