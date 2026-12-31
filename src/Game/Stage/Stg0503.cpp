/* The own functions of stage 503, "Space" (see StageInfo::initialize; Stg0000.cpp says why
 * each stage has a file of its own and where the file names come from). In the PS2 release
 * (SLUS-21261) they stand at 0x62FB80. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Stage/StageInfoTable.h"

bool OnSpaceStageInitialize() {
    return true;
}

bool OnSpaceStageResume() {
    return true;
}

bool OnSpaceStageStartOver() {
    return true;
}

bool OnSpaceStageFinish() {
    return true;
}
