/* PJSCamera::PJSCameraPreTask, PJSCamera::PJSCameraPostTask and the task group that creates them
 * (file name inferred from the class names). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/PJSCameraTask.h"
#include "Game/UnkTaskGroup_801D0A78.h"
#include "Game/PJSCameraFactory.h"
#include "Game/UnkFollowerManager_80099954.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkTaskManager_8001C4F8.h"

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
    fn_8000D1E0(UnkManager_80009548::Instance(), new PJSCamera::PJSCameraFactory());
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
            new PJSCamera::PJSCameraPreTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(0x12));
        field_0x4 =
            new PJSCamera::PJSCameraPostTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(0x12));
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
    fn_8000D534(UnkManager_80009548::Instance(), 0);
}

void PJSCameraPostTask::Update(float dt) {
    fn_8000D170(UnkManager_80009548::Instance(), dt);
}

} // namespace PJSCamera
