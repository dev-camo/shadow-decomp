/* The own functions of stage 202, "Highway" (see StageInfo::initialize; Stg0000.cpp says why
 * each stage has a file of its own and where the file names come from). In the PS2 release
 * (SLUS-21261) BKTankController's file stands between these functions (0x623E60 to 0x623EE0) and
 * the tank's (from 0x625880), and the callbacks call BKTank.cpp's BKTank::ResumeController
 * and BKTank::DestroyController, which the compiler would expand within one file. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/StageInfoTable.h"
#include "Game/Gadget/City/BKTank.h"

bool OnHighwayStageInitialize() {
    BKTank::CreateController();
    return true;
}

bool OnHighwayStageResume() {
    BKTank::ResumeController();
    return true;
}

bool OnHighwayStageStartOver() {
    BKTank::RestartController();
    return true;
}

bool OnHighwayStageFinish() {
    BKTank::DestroyController();
    return true;
}
