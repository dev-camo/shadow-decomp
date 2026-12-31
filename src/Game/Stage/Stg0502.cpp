/* The own functions of stage 502, "Jungle" (see StageInfo::initialize; Stg0000.cpp says why
 * each stage has a file of its own and where the file names come from). In the North American Xbox
 * release these four callbacks stand at 0x2369A0-0x2369DF inside the StgNNNN block
 * (0x2366E0-0x236A7F, .rdata marker 0x4705A0), separate from E_B_COLI (Create at 0x1DF890).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Stage/StageInfoTable.h"
#include "Game/Gadget/Castle/EggBalloon.h"

bool OnJungleStageInitialize() {
    EggBalloon::CreateController();
    return true;
}

bool OnJungleStageResume() {
    EggBalloon::ResumeController();
    return true;
}

bool OnJungleStageStartOver() {
    EggBalloon::RestartController();
    return true;
}

bool OnJungleStageFinish() {
    EggBalloon::DestroyController();
    return true;
}
