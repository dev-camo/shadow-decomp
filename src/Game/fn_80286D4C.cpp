/* Stage callbacks that the stage table (Game/StageInfoTable.cpp) points to. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). The file boundary
 * is inferred: the original file may also hold the code that follows (USA (GUPE8P) 0x80286ED4
 * on). */
#include "Game/EffectLauncher.h"
#include "Game/PlayerEffect.h"
#include "Game/CharacterResourceManager.h"
#include "Game/StageInfoTable.h"
#include "Game/SoundId.h"

/* Circuit (stg0200), eWorld (stg0403) and BossLast (stg0710) stage callbacks (names inferred from
 * the stage table and the Japanese step messages in the North American Xbox release at
 * 0x2367C0-0x236A40). Precondition: CharacterResourceManagerSingleton::Instance() must return a
 * non-null manager for the Initialize and Finish callbacks. */
bool OnCircuitStageInitialize() {
    CharacterResourceManagerSingleton::Instance()->AddRef(CharacterResourceManager::KIND_ESHADOW);
    SetPlayerGroundEffect(0, -1, 0x1A6, -1, SE_Z0016_FOOTSTEP_M);
    return true;
}

bool OnCircuitStageResume() {
    return true;
}

bool OnCircuitStageStartOver() {
    return true;
}

bool OnCircuitStageFinish() {
    CharacterResourceManagerSingleton::Instance()->Release(CharacterResourceManager::KIND_ESHADOW);
    ResetPlayerGroundEffect(0);
    return true;
}

bool OnEWorldStageInitialize() {
    CharacterResourceManagerSingleton::Instance()->AddRef(CharacterResourceManager::KIND_ESHADOW);
    SetPlayerGroundEffect(0, -1, 0x1A6, -1, SE_Z0016_FOOTSTEP_M);
    return true;
}

bool OnEWorldStageResume() {
    return true;
}

bool OnEWorldStageStartOver() {
    return true;
}

bool OnEWorldStageFinish() {
    CharacterResourceManagerSingleton::Instance()->Release(CharacterResourceManager::KIND_ESHADOW);
    ResetPlayerGroundEffect(0);
    return true;
}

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

bool OnBossLastStageFinish() {
    CharacterResourceManagerSingleton::Instance()->Release(
        CharacterResourceManager::KIND_SUPER_SHADOW);
    ReleaseEffectLauncher(EFFECT_LAUNCHER_SUPER_SHADOW);
    return true;
}
