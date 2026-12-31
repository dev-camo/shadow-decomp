/* The own functions of stage 402, "canyon2" (see StageInfo::initialize; Stg0000.cpp says why
 * each stage has a file of its own and where the file names come from). In the PS2 release
 * (SLUS-21261) they stand at 0x492DC0, far from those of stage 0 at 0x4891D0. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/StageInfoTable.h"

bool OnCanyon2StageInitialize() {
    return true;
}

bool OnCanyon2StageResume() {
    return true;
}

bool OnCanyon2StageStartOver() {
    return true;
}

bool OnCanyon2StageFinish() {
    return true;
}
