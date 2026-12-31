/* The own functions of stage 602, "EggmansBase" (see StageInfo::initialize; Stg0000.cpp says
 * why each stage has a file of its own and where the file names come from). In the PS2 release
 * (SLUS-21261) they stand at 0x62FC80. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Stage/StageInfoTable.h"

bool OnEggmansBaseStageInitialize() {
    return true;
}

bool OnEggmansBaseStageResume() {
    return true;
}

bool OnEggmansBaseStageStartOver() {
    return true;
}

bool OnEggmansBaseStageFinish() {
    return true;
}
