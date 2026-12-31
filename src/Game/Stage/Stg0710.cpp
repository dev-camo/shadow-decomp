/* The own functions of stage 710, "BossLast" (see StageInfo::initialize; Stg0000.cpp says why
 * each stage has a file of its own and where the file names come from). In the North American Xbox
 * release these four callbacks stand at 0x2369E0-0x236A7F with "stg0710" step messages
 * (0x4705C8-0x470630), separated from stage 403 by stages 501 through 602. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Effect/EffectLauncher.h"
#include "Game/Common/CharacterResourceManager.h"
#include "Game/Stage/StageInfoTable.h"

/* Precondition: CharacterResourceManagerSingleton::Instance() must return a non-null manager. */
bool OnBossLastStageInitialize() {
    CharacterResourceManagerSingleton::Instance()->AddRef(
        CharacterResourceManager::KIND_SUPER_SHADOW);
    LoadEffectLauncher(EFFECT_LAUNCHER_SUPER_SHADOW);
    return true;
}

bool OnBossLastStageResume() {
    return true;
}

bool OnBossLastStageStartOver() {
    return true;
}

/* Precondition: CharacterResourceManagerSingleton::Instance() must return a non-null manager. */
bool OnBossLastStageFinish() {
    CharacterResourceManagerSingleton::Instance()->Release(
        CharacterResourceManager::KIND_SUPER_SHADOW);
    ReleaseEffectLauncher(EFFECT_LAUNCHER_SUPER_SHADOW);
    return true;
}
