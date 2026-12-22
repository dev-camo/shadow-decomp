/* EGG_LASTMECH registration and resource hooks (file name inferred). The task starts at the
 * next eight-byte boundary in both .data (after the descriptor) and .rodata (after the strings). */
#include "Game/EggLastMechTask.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkTaskManager_8001C4F8.h"

GadgetTypeInfo lbl_8055A7F8 = {
    "EGG_LASTMECH",
    fn_802FDF30,
    fn_802FDF04,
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

/* The gadget's load hook: registers the boss's data file under kResourceKey and calls
 * fn_8032D9B8. */
extern "C" void fn_802FDF30(void) {
    UnkResourceManager_800122D4::Instance()->Register(EggLastMech::kResourceKey,
                                                      new ResourceOneFile(s_dataFile, false));
    fn_8032D9B8();
}

/* The gadget's unload hook. */
extern "C" void fn_802FDF04(void) {
    fn_8032D970();
    UnkResourceManager_800122D4::Instance()->Remove(EggLastMech::kResourceKey);
}

namespace EggLastMech {

/* Allocates the task under task layer 14 and constructs it when the allocation succeeds. */
void EggLastMechTask::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new EggLastMechTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), owner);
}

} // namespace EggLastMech
