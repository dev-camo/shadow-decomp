/* PJSCamera::PJSCameraPreTask, PJSCamera::PJSCameraPostTask and the task group that creates them.
 * File name inferred: the North American Xbox release links the files of a folder in alphabetical
 * order, and this one (0x157B20) stands between PJSCameraMode.cpp and PJSCameraTargetInfo.cpp
 * there. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PJSCameraTask.h"
#include "Game/PJSCameraSystem.h"
#include "Game/PJSCameraFactory.h"
#include "Game/StageCameraSystem.h"
#include "Game/CameraManager.h"
#include "Game/TaskManager.h"

using SonicteamUSA::System::Camera::CameraManager;

const char *PJSCamera::PJSCameraPreTask::s_name = "PJSCameraPreTask";
const char *PJSCamera::PJSCameraPostTask::s_name = "PJSCameraPostTask";

extern "C" void fn_801D0AD8(void) {
    UnkTaskGroup_801D0A78::Instance();
    UnkFollowerManagerSingleton_80099954::Instance();
}

UnkTaskGroup_801D0A78::UnkTaskGroup_801D0A78() {
    field_0x0 = 0;
    field_0x4 = 0;
    field_0x8 = 0;
    CameraManager::Instance()->Initialize(new PJSCamera::PJSCameraFactory());
}

UnkTaskGroup_801D0A78::~UnkTaskGroup_801D0A78() {
    if (field_0x0 != 0) {
        field_0x0->Finish();
        field_0x0 = 0;
    }
    if (field_0x4 != 0) {
        field_0x4->Finish();
        field_0x4 = 0;
    }
}

void UnkTaskGroup_801D0A78::fn_801D0940() {
    if (field_0x8 == 0 && field_0x0 == 0 && field_0x4 == 0) {
        field_0x0 =
            new PJSCamera::PJSCameraPreTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Camera));
        field_0x4 = new PJSCamera::PJSCameraPostTask(
            TaskManager::Instance()->GetTaskRoot(TaskRoot::Camera));
    }
    field_0x8++;
}

namespace PJSCamera {

PJSCameraPreTask::PJSCameraPreTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

PJSCameraPreTask::~PJSCameraPreTask() {
    UnkTaskGroup_801D0A78 *group = UnkTaskGroup_801D0A78::Instance();

    if (group->field_0x0 != 0) {
        group->field_0x0 = 0;
    }
}

void PJSCameraPreTask::Update(float dt) {}

PJSCameraPostTask::PJSCameraPostTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

PJSCameraPostTask::~PJSCameraPostTask() {
    UnkTaskGroup_801D0A78 *group = UnkTaskGroup_801D0A78::Instance();

    if (group->field_0x4 != 0) {
        group->field_0x4 = 0;
    }
    group->field_0x8 = 0;
    CameraManager::Instance()->StopShake(0);
}

void PJSCameraPostTask::Update(float dt) {
    CameraManager::Instance()->Update(dt);
}

} // namespace PJSCamera
