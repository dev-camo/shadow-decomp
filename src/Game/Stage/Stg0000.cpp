/* The own functions of stage 0, "Practice" (see StageInfo::initialize). The file name is inferred:
 * the North American Xbox release calls the stage stg0000 in the messages of these functions, and
 * it links the functions of each stage one after the other, in the order of the stages' numbers
 * (0x2366E0 to 0x236A7F), so every stage has a file of its own. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Effect/EffectLauncher.h"
#include "Game/Common/CharacterResourceManager.h"
#include "Game/Stage/StageInfoTable.h"

/* Precondition: CharacterResourceManagerSingleton::Instance() must return a non-null manager. */
bool OnPracticeStageInitialize() {
    CharacterResourceManagerSingleton::Instance()->AddRef(
        CharacterResourceManager::KIND_SUPER_SHADOW);
    LoadEffectLauncher(EFFECT_LAUNCHER_SUPER_SHADOW);
    CharacterResourceManagerSingleton::Instance()->AddRef(CharacterResourceManager::KIND_ESHADOW);
    return true;
}

bool OnPracticeStageResume() {
    return true;
}

bool OnPracticeStageStartOver() {
    return true;
}

/* Precondition: CharacterResourceManagerSingleton::Instance() must return a non-null manager. */
bool OnPracticeStageFinish() {
    CharacterResourceManagerSingleton::Instance()->Release(
        CharacterResourceManager::KIND_SUPER_SHADOW);
    ReleaseEffectLauncher(EFFECT_LAUNCHER_SUPER_SHADOW);
    CharacterResourceManagerSingleton::Instance()->Release(CharacterResourceManager::KIND_ESHADOW);
    return true;
}
