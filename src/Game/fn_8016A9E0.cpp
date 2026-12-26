/* Stage callbacks that the stage table (Game/fn_80176BE4.cpp) points to. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/EffectLauncher.h"
#include "Game/CharacterResourceManager.h"
#include "Game/UnkObject_800B74B4.h"

extern "C" {

bool fn_8016AA88(void) {
    return true;
}

bool fn_8016AA80(void) {
    return true;
}

bool fn_8016AA78(void) {
    return true;
}

bool fn_8016AA70(void) {
    return true;
}

/* Precondition: CharacterResourceManagerSingleton::Instance() must return a non-null manager. */
bool fn_8016AA30(void) {
    CharacterResourceManagerSingleton::Instance()->AddRef(
        CharacterResourceManager::KIND_SUPER_SHADOW);
    fn_801D2DE8(2);
    CharacterResourceManagerSingleton::Instance()->AddRef(CharacterResourceManager::KIND_ESHADOW);
    return true;
}

bool fn_8016AA28(void) {
    return true;
}

bool fn_8016AA20(void) {
    return true;
}

/* Precondition: CharacterResourceManagerSingleton::Instance() must return a non-null manager. */
bool fn_8016A9E0(void) {
    CharacterResourceManagerSingleton::Instance()->Release(
        CharacterResourceManager::KIND_SUPER_SHADOW);
    fn_801D2D14(2);
    CharacterResourceManagerSingleton::Instance()->Release(CharacterResourceManager::KIND_ESHADOW);
    return true;
}

} // extern "C"
