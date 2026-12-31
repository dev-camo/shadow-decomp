/* The own functions of stage 601, "DoomsBase1" (see StageInfo::initialize; Stg0000.cpp says
 * why each stage has a file of its own and where the file names come from). In the PS2 release
 * (SLUS-21261) they stand at 0x62FC40. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Stage/StageInfoTable.h"

bool OnDoomsBase1StageInitialize() {
    return true;
}

bool OnDoomsBase1StageResume() {
    return true;
}

bool OnDoomsBase1StageStartOver() {
    return true;
}

bool OnDoomsBase1StageFinish() {
    return true;
}
