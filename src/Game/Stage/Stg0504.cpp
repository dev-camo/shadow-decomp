/* The own functions of stage 504, "ARKPast2" (see StageInfo::initialize; Stg0000.cpp says why
 * each stage has a file of its own and where the file names come from). In the PS2 release
 * (SLUS-21261) they stand at 0x62FC00. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Stage/StageInfoTable.h"

bool OnARKPast2StageInitialize() {
    return true;
}

bool OnARKPast2StageResume() {
    return true;
}

bool OnARKPast2StageStartOver() {
    return true;
}

bool OnARKPast2StageFinish() {
    return true;
}
