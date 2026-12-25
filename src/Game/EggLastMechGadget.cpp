/* EGG_LASTMECH registration and resource hooks (file name inferred). The task starts at the
 * next eight-byte boundary in both .data (after the descriptor) and .rodata (after the strings). */
#include "Game/EggLastMechTask.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkResource_80012700.h"
#include "Game/TaskManager.h"

GadgetTypeInfo lbl_8055A7F8 = {
    "EGG_LASTMECH",
    EggLastMech::EggLastMechTask::Initialize,
    EggLastMech::EggLastMechTask::Finalize,
    EggLastMech::EggLastMechTask::Create,
    0,
    0x800,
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
    UnkResourceManager_800122D4::Instance()->Register(RESOURCE_BOSS,
                                                      new ResourceOneFile(s_dataFile, false));
    EggLastMechSlotDisp2D::LoadProject();
}

/* The gadget's unload hook. */
void EggLastMechTask::Finalize() {
    EggLastMechSlotDisp2D::UnloadProject();
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_BOSS);
}

/* Allocates the task under task root 14 and constructs it when the allocation succeeds. */
void EggLastMechTask::Create(SetAdapter *owner) {
    new EggLastMechTask(TaskManager::Instance()->GetTaskRoot(14), owner);
}

} // namespace EggLastMech
