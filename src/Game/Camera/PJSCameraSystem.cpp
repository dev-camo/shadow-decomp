/* PJSCamera::PJSCameraSystem and the two tasks that it creates, USA (GUPE8P) 0x801D076C-0x801D0AFC.
 * File name inferred: the North American Xbox release links the files of a folder in alphabetical
 * order, and this one (0x157B20) stands between PJSCameraMode.cpp and PJSCameraTargetInfo.cpp
 * there. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Camera/PJSCameraTask.h"
#include "Game/Camera/PJSCameraSystem.h"
#include "Game/Camera/PJSCameraFactory.h"
#include "Game/Camera/StageCameraSystem.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Common/TaskManager.h"

using SonicteamUSA::System::Camera::CameraManager;

namespace PJSCamera {

const char *PJSCameraPreTask::s_name = "PJSCameraPreTask";
const char *PJSCameraPostTask::s_name = "PJSCameraPostTask";

void Initialize() {
    PJSCameraSystem::Instance();
    StageCameraSystem::Instance();
}

PJSCameraSystem::PJSCameraSystem() {
    m_preTask = 0;
    m_postTask = 0;
    m_createCount = 0;
    CameraManager::Instance()->Initialize(new PJSCameraFactory());
}

PJSCameraSystem::~PJSCameraSystem() {
    if (m_preTask) {
        m_preTask->Finish();
        m_preTask = 0;
    }
    if (m_postTask) {
        m_postTask->Finish();
        m_postTask = 0;
    }
}

void PJSCameraSystem::CreateTasks() {
    if (m_createCount == 0 && !m_preTask && !m_postTask) {
        m_preTask = new PJSCameraPreTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Camera));
        m_postTask = new PJSCameraPostTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Camera));
    }
    m_createCount++;
}

PJSCameraPreTask::PJSCameraPreTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

PJSCameraPreTask::~PJSCameraPreTask() {
    PJSCameraSystem *system = PJSCameraSystem::Instance();

    if (system->m_preTask) {
        system->m_preTask = 0;
    }
}

void PJSCameraPreTask::Update(float dt) {}

PJSCameraPostTask::PJSCameraPostTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

PJSCameraPostTask::~PJSCameraPostTask() {
    PJSCameraSystem *system = PJSCameraSystem::Instance();

    if (system->m_postTask) {
        system->m_postTask = 0;
    }
    system->m_createCount = 0;
    CameraManager::Instance()->StopShake(0);
}

void PJSCameraPostTask::Update(float dt) {
    CameraManager::Instance()->Update(dt);
}

} // namespace PJSCamera
