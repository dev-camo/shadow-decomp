/* RenderWare application skeleton and event dispatcher (USA (GUPE8P) 0x80051528..0x80051AB4;
 * original file name unknown). Compiled with -inline auto,level=1 (no deferred inlining). */
#include <cstring>
#include <dolphin/pad.h>
#include <dolphin/types.h>
#ifdef VERSION_GUPP8P
#include <dolphin/os.h>
#include <dolphin/vi.h>
#endif

#include "Game/Singleton.h"
#include "Game/UnkAppGlobal_80575CF0.h"
#include "Game/UnkFilePath_80051810.h"
#include "Game/UnkObject_80051734.h"
#ifdef VERSION_GUPP8P
#include "Game/UnkPalSel_803070B4.h"
#else
#include "Game/UnkProgressiveSel_80332E7C.h"
#endif
#include "Game/fn_80048E90.h"
#include "Game/fn_80051528.h"
#include "Game/fn_80051850.h"
#include "Game/fn_80051A94.h"
#include "Game/gcn.h"
#include "rw/rtcharset.h"
#include "rw/rtfsyst.h"
#include "rw/rwcore.h"

extern "C" {
RwTexDictionary *fn_800517E0(RwTexDictionary *dict, void *);
}

#ifdef VERSION_GUPP8P
static const int s_palLanguages[6] = {1, 4, 2, 3, 5, 1};
#endif

static RwMemoryFunctions lbl_80575CE0;
UnkAppGlobal_80575CF0 lbl_80575CF0;

static int lbl_805E39C0 = 1;

/* Matching workaround: inferred inline helper for case 0x1C (name inferred; USA 0x800518EC..
 * 0x8005191C). Folding the strcmp and flag store directly into case 0x1C shrinks fn_80051850 from
 * 416 to 408 bytes, dropping the boolean conversion (subic r0, r3, 1; subfe r3, r0, r3) at +0xC4
 * and +0xC8 and shifting later switch targets. Revisit if the original helper or case 0x1C source
 * is recovered. */
static inline int HandlePreInitCommandLine(const char *arg) {
    if (strcmp(arg, "-vms") == 0) {
        lbl_805E39C0 = 0;
        return 1;
    }
    return 0;
}

extern "C" {

int fn_80051528(void) {
    lbl_80575CF0.appName = "RenderWare Application";
    lbl_80575CF0.field_0x04 = 0;
    lbl_80575CF0.field_0x08 = 0;
    lbl_80575CF0.quit = 0;
    lbl_80575CF0.field_0x14.deviceType = 0;
    lbl_80575CF0.field_0x14.eventHandler = 0;
    lbl_80575CF0.field_0x14.used = 0;
    lbl_80575CF0.field_0x20.deviceType = 1;
    lbl_80575CF0.field_0x20.eventHandler = 0;
    lbl_80575CF0.field_0x20.used = 0;
    lbl_80575CF0.field_0x2C.deviceType = 2;
    lbl_80575CF0.field_0x2C.eventHandler = 0;
    lbl_80575CF0.field_0x2C.used = 0;
    return fn_80050F3C();
}

int fn_80051598(void *displayID) {
    RwEngineOpenParams openParams;

    if (!fn_80051850(0x1E, &lbl_80575CE0)) {
        return 0;
    }
    if (!RwEngineInit(&lbl_80575CE0, 1, 0x40000)) {
        return 0;
    }
    fn_80051850(3, 0);
    if (!fn_80051850(9, 0)) {
        return 0;
    }
    if (!fn_80051850(4, 0)) {
        return 0;
    }
    openParams.displayID = displayID;
    if (!RwEngineOpen(&openParams)) {
        RwEngineTerm();
        return 0;
    }
    if (!fn_80051850(0xF, displayID)) {
        RwEngineClose();
        RwEngineTerm();
        return 0;
    }
    if (!RwEngineStart()) {
        RwEngineClose();
        RwEngineTerm();
        return 0;
    }
    if (RtFSManagerOpen(-1)) {
        if (!fn_8005114C()) {
            RwEngineStop();
            RwEngineClose();
            RwEngineTerm();
            return 0;
        }
    } else {
        RwEngineStop();
        RwEngineClose();
        RwEngineTerm();
        return 0;
    }
    PADInit();
    fn_80349F28(UnkObjectSingleton_80051734::Instance());
#ifdef VERSION_GUPP8P
    if (VIGetTvFormat() == VI_PAL) {
        UnkPalSelParams_803070B4 palParams;
        palParams.openParams = &openParams;
        palParams.mode50Hz = 0;
        palParams.mode60Hz = 1;
        palParams.language = s_palLanguages[OSGetLanguage()];
        UnkPalSel_803070B4::Execute(&palParams);
    }
#else
    UnkProgressiveSel_80332E7C::Execute(&openParams);
#endif
    fn_80051850(0xA, 0);
    fn_80051144();
    if (!RtCharsetOpen()) {
        RwEngineStop();
        RwEngineClose();
        RwEngineTerm();
        return 0;
    }
    return 1;
}

void fn_800517A0(void) {
    RtCharsetClose();
    RwTexDictionaryForAllTexDictionaries(fn_800517E0, 0);
    fn_80479A80();
    RwEngineStop();
    RwEngineClose();
    RwEngineTerm();
}

RwTexDictionary *fn_800517E0(RwTexDictionary *dict, void *) {
    RwTexDictionaryDestroy(dict);
    return dict;
}

char *fn_80051810(const char *path) {
    return fn_80051218(path);
}

void fn_80051830(char *path) {
    fn_800511D8(path);
}

int fn_80051850(int command, void *payload) {
    int status = fn_80050EBC(command, payload);
    if (status != 2) {
        return status;
    }
    status = fn_80048E90(command, payload);
    if (command == 0x15) {
        lbl_80575CF0.quit = 1;
    }
    if (status == 2) {
        int result;
        switch (command) {
        case 0x0F:
            return fn_80050F00(lbl_805E39C0) ? 1 : 0;
        case 0x01:
            fn_80051850(2, payload);
            result = 1;
            break;
        case 0x1C:
            result = HandlePreInitCommandLine(static_cast<const char *>(payload)) ? 1 : 0;
            break;
        case 0x03:
            result = 1;
            break;
        case 0x0A:
            result = 1;
            break;
        case 0x0E:
            fn_800517A0();
            result = 1;
            break;
        case 0x0D:
            result = fn_80051598(payload) ? 1 : 0;
            break;
        case 0x11:
            fn_80050F08();
            result = 1;
            break;
        case 0x10:
            result = fn_80051528() ? 1 : 0;
            break;
        default:
            result = status;
            break;
        }
        return result;
    }
    return status;
}

void fn_800519F0(RwCamera *camera) {
    fn_800513B4(camera);
}

void fn_80051A10(const char *message) {
    int keyStatus[2];
    fn_800513DC();
    keyStatus[0] = 0xFF;
    keyStatus[1] = 0xFF;
    if (lbl_80575CF0.field_0x14.used != 0) {
        lbl_80575CF0.field_0x14.eventHandler(0x14, keyStatus);
    }
    if (lbl_80575CF0.field_0x14.used != 0) {
        lbl_80575CF0.field_0x14.eventHandler(0x13, keyStatus);
    }
}

s64 fn_80051A94(void) {
    return fn_80051328();
}
}
