/* Stage callbacks that the stage table (Game/fn_80176BE4.cpp) points to. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). The file boundary is
 * inferred: the original file may also hold the code that follows (USA (GUPE8P) 0x80286ED4 on). */
#include "Game/EffectLauncher.h"
#include "Game/PlayerEffect.h"
#include "Game/UnkManager_80078C88.h"
#include "Game/UnkObject_800B74B4.h"

/* Declared with C++ linkage in UnkObject_800B74B4.h, unlike the other callbacks; the original
 * linkage is not known (the binary has no symbol names). Same body as fn_80286E08. Precondition:
 * UnkManager_80078C88Singleton::Instance() must return a non-null manager. */
bool fn_80286E90() {
    UnkManager_80078C88Singleton::Instance()->AddRef(13);
    fn_800A2730(0, -1, 0x1A6, -1, 0x7010);
    return true;
}

extern "C" {

bool fn_80286E88(void) {
    return true;
}

bool fn_80286E80(void) {
    return true;
}

/* Precondition: UnkManager_80078C88Singleton::Instance() must return a non-null manager. */
bool fn_80286E4C(void) {
    UnkManager_80078C88Singleton::Instance()->Release(13);
    fn_800A26F0(0);
    return true;
}

/* Precondition: UnkManager_80078C88Singleton::Instance() must return a non-null manager. */
bool fn_80286E08(void) {
    UnkManager_80078C88Singleton::Instance()->AddRef(13);
    fn_800A2730(0, -1, 0x1A6, -1, 0x7010);
    return true;
}

bool fn_80286E00(void) {
    return true;
}

bool fn_80286DF8(void) {
    return true;
}

/* Precondition: UnkManager_80078C88Singleton::Instance() must return a non-null manager. */
bool fn_80286DC4(void) {
    UnkManager_80078C88Singleton::Instance()->Release(13);
    fn_800A26F0(0);
    return true;
}

/* Precondition: UnkManager_80078C88Singleton::Instance() must return a non-null manager. */
bool fn_80286D90(void) {
    UnkManager_80078C88Singleton::Instance()->AddRef(14);
    fn_801D2DE8(2);
    return true;
}

bool fn_80286D88(void) {
    return true;
}

bool fn_80286D80(void) {
    return true;
}

/* Precondition: UnkManager_80078C88Singleton::Instance() must return a non-null manager. */
bool fn_80286D4C(void) {
    UnkManager_80078C88Singleton::Instance()->Release(14);
    fn_801D2D14(2);
    return true;
}

} // extern "C"
