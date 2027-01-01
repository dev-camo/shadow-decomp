/* The own functions of stage 501, "Sky" (see StageInfo::initialize; Stg0000.cpp says why each
 * stage has a file of its own and where the file names come from). In the PS2 release (SLUS-21261)
 * RailSwitch's file stands between the plane's functions (from 0x515D80) and these (0x518620 to
 * 0x5186A0), and the callbacks call EscapePlane.cpp's EscapePlane::ResumeController and
 * EscapePlane::DestroyController, which the compiler would expand within one file. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/StageInfoTable.h"
#include "Game/Gadget/Base/EscapePlane.h"

bool OnSkyStageInitialize() {
    EscapePlane::CreateController();
    return true;
}

bool OnSkyStageResume() {
    EscapePlane::ResumeController();
    return true;
}

bool OnSkyStageStartOver() {
    EscapePlane::RestartController();
    return true;
}

bool OnSkyStageFinish() {
    EscapePlane::DestroyController();
    return true;
}
