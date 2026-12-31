/* The own functions of stage 403, "eWorld" (see StageInfo::initialize; Stg0000.cpp says why
 * each stage has a file of its own and where the file names come from). In the North American Xbox
 * release these four callbacks stand at 0x2368B0-0x23695F with "stg0403" step messages
 * (0x470514-0x47057C), separated from stage 200 by stages 202 through 402 and from stage 710 by
 * stages 501 through 602. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerEffect.h"
#include "Game/Common/CharacterResourceManager.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Sound/SoundId.h"

/* Precondition: CharacterResourceManagerSingleton::Instance() must return a non-null manager. */
bool OnEWorldStageInitialize() {
    CharacterResourceManagerSingleton::Instance()->AddRef(CharacterResourceManager::KIND_ESHADOW);
    SetPlayerGroundEffect(0, -1, COMMON_EFFECT_JET_TRON, -1, SE_Z0016_FOOTSTEP_M);
    return true;
}

bool OnEWorldStageResume() {
    return true;
}

bool OnEWorldStageStartOver() {
    return true;
}

/* Precondition: CharacterResourceManagerSingleton::Instance() must return a non-null manager. */
bool OnEWorldStageFinish() {
    CharacterResourceManagerSingleton::Instance()->Release(CharacterResourceManager::KIND_ESHADOW);
    ResetPlayerGroundEffect(0);
    return true;
}
