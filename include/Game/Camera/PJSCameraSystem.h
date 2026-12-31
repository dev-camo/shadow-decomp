#ifndef GAME_CAMERA_PJSCAMERASYSTEM_H
#define GAME_CAMERA_PJSCAMERASYSTEM_H

#include "Game/System/Singleton.h"
#include "Game/System/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace PJSCamera {

/* The two tasks between which the cameras are updated, and the game's camera factory, which the
 * constructor gives to the camera manager (names inferred, that of the class from the alphabetical
 * link order of the files). Addresses are USA (GUPE8P) ones. */
class PJSCameraSystem : public Sonicteam::System::Singleton<PJSCameraSystem> {
  public:
    /* 0x801D0A78. */
    PJSCameraSystem();
    /* 0x801D09F8: ends the two tasks. */
    ~PJSCameraSystem();
    /* 0x801D0940: creates the two tasks unless they exist. */
    void CreateTasks();

    /* The tasks below this one are updated before the camera manager: the stage camera managers. */
    /* 0x00 */ Task *m_preTask; /* PJSCameraPreTask */
    /* This one updates the camera manager, and the tasks below it come after that:
     * StageCameraPostProcess and RainEffect. */
    /* 0x04 */ Task *m_postTask; /* PJSCameraPostTask */
    /* The number of calls of CreateTasks since the second task was destroyed. */
    /* 0x08 */ u32 m_createCount;
};
CHECK_SIZEOF(PJSCameraSystem, 0xC);

/* 0x801D0AD8: constructs the instances of PJSCameraSystem and StageCameraSystem (name inferred). */
void Initialize();

} // namespace PJSCamera

#endif
