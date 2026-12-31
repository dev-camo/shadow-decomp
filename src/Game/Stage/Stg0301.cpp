/* The own functions of stage 301, "PrisonIsland" (see StageInfo::initialize; Stg0000.cpp says
 * why each stage has a file of its own and where the file names come from). In the PS2 release
 * (SLUS-21261) they stand at 0x62FBC0. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Stage/StageInfoTable.h"

bool OnPrisonIslandStageInitialize() {
    return true;
}

bool OnPrisonIslandStageResume() {
    return true;
}

bool OnPrisonIslandStageStartOver() {
    return true;
}

bool OnPrisonIslandStageFinish() {
    return true;
}
