/* EGG_LASTMECH registration and resource hooks (file name inferred). The task starts at the
 * next eight-byte boundary in both .data (after the descriptor) and .rodata (after the strings). */
#include "Game/Boss/EggLastMech/EggLastMechTask.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Common/TaskManager.h"

GadgetTypeInfo g_eggLastMechGadgetTypeInfo = {
    "EGG_LASTMECH",
    EggLastMech::EggLastMechTask::Initialize,
    EggLastMech::EggLastMechTask::Finalize,
    EggLastMech::EggLastMechTask::Create,
    0,
    SetAdapter::FLAG_ALWAYS_IN_RANGE,
    0xBD,
    2,
    0,
    10,
    0,
};

/* The load hook addresses this array directly. A pointer would require another load. */
static const char s_dataFile[] = "enemy/boss/EggLastMechData.one";

namespace EggLastMech {

/* The gadget's load hook: registers the boss's data file under RESOURCE_BOSS and loads the 2D
 * slot display project. */
void EggLastMechTask::Initialize() {
    ResourceManager::Instance()->Register(RESOURCE_BOSS, new ResourceOneFile(s_dataFile, false));
    EggLastMechSlotDisp2D::LoadProject();
}

/* The gadget's unload hook. */
void EggLastMechTask::Finalize() {
    EggLastMechSlotDisp2D::UnloadProject();
    ResourceManager::Instance()->Remove(RESOURCE_BOSS);
}

/* Allocates the task under the Enemy root and constructs it when the allocation succeeds. */
void EggLastMechTask::Create(SetAdapter *owner) {
    new EggLastMechTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

} // namespace EggLastMech
