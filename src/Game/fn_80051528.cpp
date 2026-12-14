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
#include "Game/UnkFilePath_80051810.h"
#include "Game/UnkObject_80051734.h"
#ifdef VERSION_GUPP8P
#include "Game/UnkPalSel_803070B4.h"
#endif
#include "Game/fn_80051850.h"
#include "Game/fn_80051A94.h"
#include "rw/rtcharset.h"
#include "rw/rtfsyst.h"
#include "rw/rwcore.h"
#include "layout_check.h"

/* Input device slot inside UnkAppGlobal_80575CF0 (placeholder struct name; deviceType and used are
 * inferred from the 0/1/2 init stores and nonzero guard in fn_80051A10). */
struct UnkInputDevice_80051528 {
    /* 0x00 */ int deviceType;
    /* 0x04 */ int used;
    /* 0x08 */ int (*eventHandler)(int command, void *payload);
};
CHECK_SIZEOF(UnkInputDevice_80051528, 0xC);

/* Global application skeleton state (placeholder name; USA (GUPE8P) 0x80575CF0). Only appName
 * (receives "RenderWare Application") is supported here; field_0x0C is set to 1 on command 0x15,
 * and field_0x14/0x20/0x2C are initialized with deviceType 0, 1 and 2. */
struct UnkAppGlobal_80575CF0 {
    /* 0x00 */ const char *appName;
    /* 0x04 */ int field_0x04;
    /* 0x08 */ int field_0x08;
    /* 0x0C */ int field_0x0C;
    /* 0x10 */ int field_0x10;
    /* 0x14 */ UnkInputDevice_80051528 field_0x14;
    /* 0x20 */ UnkInputDevice_80051528 field_0x20;
    /* 0x2C */ UnkInputDevice_80051528 field_0x2C;
};
CHECK_SIZEOF(UnkAppGlobal_80575CF0, 0x38);

extern "C" {
int fn_80048E90(int command, void *payload);
int fn_80050EBC(int command, void *payload);
int fn_80050F00(int arg);
void fn_80050F08(void);
int fn_80050F3C(void);
int fn_80051144(void);
int fn_8005114C(void);
void fn_800511D8(char *path);
char *fn_80051218(const char *path);
s64 fn_80051328(void);
void fn_800513B4(RwCamera *camera);
void fn_800513DC(void);
void fn_80332E7C(RwEngineOpenParams *openParams);
RwTexDictionary *fn_800517E0(RwTexDictionary *dict, void *);
}

#ifdef VERSION_GUPP8P
static const int s_palLanguages[6] = {1, 4, 2, 3, 5, 1};
#endif

static RwMemoryFunctions lbl_80575CE0;
UnkAppGlobal_80575CF0 lbl_80575CF0;

static int lbl_805E39C0 = 1;

/* Inferred inline helpers (names inferred). Writing their bodies directly in fn_80051850's switch
 * grows fn_80051850 to 0x1A8 bytes (original 0x1A0; with these helpers 0x19C), and keeping the
 * recursive fn_80051850(2, payload) call inside HandleCommandLine prevents self-inlining at
 * -inline auto,level=1. */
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
    lbl_80575CF0.field_0x0C = 0;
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
    fn_80332E7C(&openParams);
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
    int result = fn_80050EBC(command, payload);
    if (result != 2) {
        return result;
    }
    result = fn_80048E90(command, payload);
    if (command == 0x15) {
        lbl_80575CF0.field_0x0C = 1;
    }
    if (result == 2) {
        switch (command) {
        case 0x0F:
            return fn_80050F00(lbl_805E39C0) ? 1 : 0;
        case 0x01:
            return HandleCommandLine(payload);
        case 0x1C:
            return HandlePreInitCommandLine(static_cast<const char *>(payload)) ? 1 : 0;
        case 0x03:
            return 1;
        case 0x0A:
            return 1;
        case 0x0E:
            fn_800517A0();
            return 1;
        case 0x0D:
            /* Residual (NonMatching): emits subic r0, r3, 1; subfe r3, r0, r3 (4 bytes shorter)
             * instead of the original's subic r0, r3, 1; subfe r0, r0, r3; mr r3, r0, which also
             * shifts the following case targets in the 116-byte switch jump table. */
            return fn_80051598(payload) ? 1 : 0;
        case 0x11:
            fn_80050F08();
            return 1;
        case 0x10:
            return fn_80051528() ? 1 : 0;
        }
    }
    return result;
}

void fn_800519F0(RwCamera *camera) {
    fn_800513B4(camera);
}

void fn_80051A10(void) {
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
