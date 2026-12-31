/* The own functions of stage 200, "Circuit" (see StageInfo::initialize; Stg0000.cpp says why
 * each stage has a file of its own and where the file names come from). In the North American Xbox
 * release these four callbacks stand at 0x2367C0-0x23686F with "stg0200" step messages
 * (0x470470-0x4704D8), separated from stage 403 by stages 202 through 402. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerEffect.h"
#include "Game/Common/CharacterResourceManager.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Sound/SoundId.h"

/* Precondition: CharacterResourceManagerSingleton::Instance() must return a non-null manager. */
bool OnCircuitStageInitialize() {
    CharacterResourceManagerSingleton::Instance()->AddRef(CharacterResourceManager::KIND_ESHADOW);
    SetPlayerGroundEffect(0, -1, COMMON_EFFECT_JET_TRON, -1, SE_Z0016_FOOTSTEP_M);
    return true;
}

bool OnCircuitStageResume() {
    return true;
}

bool OnCircuitStageStartOver() {
    return true;
}

/* Precondition: CharacterResourceManagerSingleton::Instance() must return a non-null manager. */
bool OnCircuitStageFinish() {
    CharacterResourceManagerSingleton::Instance()->Release(CharacterResourceManager::KIND_ESHADOW);
    ResetPlayerGroundEffect(0);
    return true;
}
