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

/* Inferred inline helpers (names inferred). Keeping the recursive fn_80051850(2, payload) call
 * inside HandleCommandLine prevents self-inlining at -inline auto,level=1, and both helpers match
 * the original 0x1A0-byte fn_80051850 body. */
static inline int HandlePreInitCommandLine(const char *arg) {
    if (strcmp(arg, "-vms") == 0) {
        lbl_805E39C0 = 0;
        return 1;
    }
    return 0;
}

static inline int HandleCommandLine(void *arg) {
    fn_80051850(2, arg);
    return 1;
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
    if (!fn_804864F8(&lbl_80575CE0, 1, 0x40000)) {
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
    if (!fn_80486204(&openParams)) {
        fn_804864AC();
        return 0;
    }
    if (!fn_80051850(0xF, displayID)) {
        fn_80486138();
        fn_804864AC();
        return 0;
    }
    if (!fn_80485FE0()) {
        fn_80486138();
        fn_804864AC();
        return 0;
    }
    if (fn_80479A50(-1)) {
        if (!fn_8005114C()) {
            fn_80485EF4();
            fn_80486138();
            fn_804864AC();
            return 0;
        }
    } else {
        fn_80485EF4();
        fn_80486138();
        fn_804864AC();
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
    if (!fn_80478F74()) {
        fn_80485EF4();
        fn_80486138();
        fn_804864AC();
        return 0;
    }
    return 1;
}

void fn_800517A0(void) {
    fn_80478F00();
    fn_8048CC54(fn_800517E0, 0);
    fn_80479A80();
    fn_80485EF4();
    fn_80486138();
    fn_804864AC();
}

RwTexDictionary *fn_800517E0(RwTexDictionary *dict, void *) {
    fn_8048CB38(dict);
    return dict;
}

char *fn_80051810(const char *path) {
    return fn_80051218(path);
}

void fn_80051830(char *path) {
    fn_800511D8(path);
}

int fn_80051850(int command, void *payload) {
    int result;
    int status;

    status = fn_80050EBC(command, payload);
    if (status != 2) {
        return status;
    }
    status = fn_80048E90(command, payload);
    if (command == 0x15) {
        lbl_80575CF0.quit = 1;
    }
    if (status == 2) {
        switch (command) {
        case 0x0F: {
            /* Matching workaround: binding fn_80050F00's return value before the ternary emits
             * `subic r0, r3, 1; subfe r3, r0, r3` as in the original (USA 0x800518CC..0x800518D0)
             * and in the inlined cases 0x1C and 0x10. Writing `result = fn_80050F00(lbl_805E39C0)
             * ? 1 : 0;` directly emits `subfe r0, r0, r3; mr r3, r0` like case 0x0D (growing
             * fn_80051850 from 0x1A0 to 0x1A4 bytes and shifting the jump table). Revisit if the
             * original helper or expression for case 0x0F is recovered. */
            int selected = fn_80050F00(lbl_805E39C0);
            result = selected ? 1 : 0;
            break;
        }
        case 0x01:
            result = HandleCommandLine(payload) ? 1 : 0;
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
    } else {
        result = status;
    }
    return result;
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
