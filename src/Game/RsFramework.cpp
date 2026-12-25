/* The program's framework: the start and the end of RenderWare, the events and a few helpers (USA
 * (GUPE8P) 0x800513E0..0x80051AB4). The file name is inferred; Game/RsFramework.h says where the
 * other names come from.
 *
 * The compiler expands RsKeyboardEventHandler, RsRegisterImageLoader, RsSelectDevice, RsSetDebug,
 * RsTerminate, rsCommandLine and rsPreInitCommandLine at their calls, and the link drops their
 * copies. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). RsFopen and RsCharsetPrint stand before RsInitialize in the PS2 release (SLUS-21261), too
 * (0x28E170, 0x28E180 and 0x28E2F0), while the functions of gcn.c are elsewhere there. */
#include <cstring>
#include <dolphin/pad.h>
#include <dolphin/types.h>
#ifdef VERSION_GUPP8P
#include <dolphin/os.h>
#include <dolphin/vi.h>
#endif

#ifdef VERSION_GUPP8P
#include "Game/LanguageSettings.h"
#endif
#include "Game/RsFramework.h"
#include "Game/Singleton.h"
#include "Game/UnkObject_80051734.h"
#ifdef VERSION_GUPP8P
#include "Game/UnkPalSel_803070B4.h"
#else
#include "Game/UnkProgressiveSel_80332E7C.h"
#endif
#include "Game/gcn.h"
#include "Game/main.h"
#include "rw/rtcharset.h"
#include "rw/rtfsyst.h"
#include "rw/rwcore.h"

#ifdef VERSION_GUPP8P
/* The language of the picture mode menu for each language of the console (OSGetLanguage: English,
 * German, French, Spanish, Italian and Dutch; name inferred). */
static const Language s_palLanguages[6] = {
    LANGUAGE_ENGLISH, LANGUAGE_GERMAN,  LANGUAGE_FRENCH,
    LANGUAGE_SPANISH, LANGUAGE_ITALIAN, LANGUAGE_ENGLISH,
};
#endif

static RwMemoryFunctions s_memoryFunctions; /* name inferred */
RsGlobalData RsGlobal;

/* Whether RsSelectDevice takes the default video mode; cleared by the argument "-vms". */
static RwBool DefaultVideoMode = TRUE;

extern "C" {

s64 RsMicroTimer(void) {
    return psMicroTimer();
}

void RsErrorMessage(const RwChar *message) {
    RsKeyData key;

    psErrorMessage(message);
    key.field_0x0 = 0xFF;
    key.character = 0xFF;
    RsKeyboardEventHandler(RS_EVENT_KEY_UP, &key);
    RsKeyboardEventHandler(RS_EVENT_KEY_DOWN, &key);
}

void RsCameraShowRaster(RwCamera *camera) {
    psCameraShowRaster(camera);
}

RwBool RsRegisterImageLoader(void) {
    return TRUE;
}

} /* extern "C" */

/* Does nothing and returns TRUE. */
static RwBool RsSetDebug(void) {
    return TRUE;
}

extern "C" RwBool RsSelectDevice(void) {
    return psSelectDevice(DefaultVideoMode);
}

/* Passes an argument of the command line on. */
static RwBool rsCommandLine(RwChar *arg) {
    RsEventHandler(RS_EVENT_ARGUMENT, arg);
    return TRUE;
}

/* Reads an argument of the command line before RenderWare starts. The one that it knows is "-vms",
 * which asks for a choice of the video mode; returns whether arg is this one. */
static RwBool rsPreInitCommandLine(RwChar *arg) {
    if (strcmp(arg, "-vms") == 0) {
        DefaultVideoMode = FALSE;
        return TRUE;
    }
    return FALSE;
}

extern "C" {

RsEventResult RsKeyboardEventHandler(RsEvent event, void *param) {
    if (RsGlobal.keyboard.used) {
        return RsGlobal.keyboard.handler(event, param);
    }
    return RS_EVENT_NOT_HANDLED;
}

/* The cases are in the order of their code. */
RsEventResult RsEventHandler(RsEvent event, void *param) {
    RsEventResult result = PsEventHandler(event, param);
    if (result != RS_EVENT_NOT_HANDLED) {
        return result;
    }
    result = AppEventHandler(event, param);

    if (event == RS_EVENT_QUIT) {
        RsGlobal.quit = TRUE;
    }

    if (result == RS_EVENT_NOT_HANDLED) {
        RsEventResult defaultResult;

        switch (event) {
        case RS_EVENT_SELECT_DEVICE:
            defaultResult = RsSelectDevice() ? RS_EVENT_HANDLED : RS_EVENT_FAILED;
            break;
        case RS_EVENT_COMMAND_LINE:
            defaultResult =
                rsCommandLine(static_cast<RwChar *>(param)) ? RS_EVENT_HANDLED : RS_EVENT_FAILED;
            break;
        case RS_EVENT_PRE_INIT_COMMAND_LINE:
            defaultResult = rsPreInitCommandLine(static_cast<RwChar *>(param)) ? RS_EVENT_HANDLED
                                                                               : RS_EVENT_FAILED;
            break;
        case RS_EVENT_SET_DEBUG:
            defaultResult = RsSetDebug() ? RS_EVENT_HANDLED : RS_EVENT_FAILED;
            break;
        case RS_EVENT_REGISTER_IMAGE_LOADER:
            defaultResult = RsRegisterImageLoader() ? RS_EVENT_HANDLED : RS_EVENT_FAILED;
            break;
        case RS_EVENT_RW_TERMINATE:
            RsRwTerminate();
            defaultResult = RS_EVENT_HANDLED;
            break;
        case RS_EVENT_RW_INITIALIZE:
            defaultResult = RsRwInitialize(param) ? RS_EVENT_HANDLED : RS_EVENT_FAILED;
            break;
        case RS_EVENT_TERMINATE:
            RsTerminate();
            defaultResult = RS_EVENT_HANDLED;
            break;
        case RS_EVENT_INITIALIZE:
            defaultResult = RsInitialize() ? RS_EVENT_HANDLED : RS_EVENT_FAILED;
            break;
        default:
            defaultResult = result;
            break;
        }
        return defaultResult;
    }
    return result;
}

void RsPathnameDestroy(RwChar *path) {
    psPathnameDestroy(path);
}

RwChar *RsPathnameCreate(const RwChar *path) {
    return psPathnameCreate(path);
}

} /* extern "C" */

/* RsRwTerminate calls it for each texture dictionary. */
static RwTexDictionary *texDictDestroyCB(RwTexDictionary *dict, void *data) {
    RwTexDictionaryDestroy(dict);
    return dict;
}

extern "C" {

void RsRwTerminate(void) {
    RtCharsetClose();
    RwTexDictionaryForAllTexDictionaries(texDictDestroyCB, NULL);
    fn_80479A80();
    RwEngineStop();
    RwEngineClose();
    RwEngineTerm();
}

RwBool RsRwInitialize(void *displayID) {
    RwEngineOpenParams openParams;

    if (RsEventHandler(RS_EVENT_GET_MEMORY_FUNCTIONS, &s_memoryFunctions) == RS_EVENT_FAILED) {
        return FALSE;
    }
    if (!RwEngineInit(&s_memoryFunctions, 1, 0x40000)) {
        return FALSE;
    }
    RsEventHandler(RS_EVENT_SET_DEBUG, NULL);
    if (RsEventHandler(RS_EVENT_ATTACH_PLUGINS, NULL) == RS_EVENT_FAILED) {
        return FALSE;
    }
    if (RsEventHandler(RS_EVENT_BEFORE_ENGINE_OPEN, NULL) == RS_EVENT_FAILED) {
        return FALSE;
    }
    openParams.displayID = displayID;
    if (!RwEngineOpen(&openParams)) {
        RwEngineTerm();
        return FALSE;
    }
    if (RsEventHandler(RS_EVENT_SELECT_DEVICE, displayID) == RS_EVENT_FAILED) {
        RwEngineClose();
        RwEngineTerm();
        return FALSE;
    }
    if (!RwEngineStart()) {
        RwEngineClose();
        RwEngineTerm();
        return FALSE;
    }
    if (RtFSManagerOpen(-1)) {
        if (!psInstallFileSystem()) {
            RwEngineStop();
            RwEngineClose();
            RwEngineTerm();
            return FALSE;
        }
    } else {
        RwEngineStop();
        RwEngineClose();
        RwEngineTerm();
        return FALSE;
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
    RsEventHandler(RS_EVENT_REGISTER_IMAGE_LOADER, NULL);
    psNativeTextureSupport();
    if (!RtCharsetOpen()) {
        RwEngineStop();
        RwEngineClose();
        RwEngineTerm();
        return FALSE;
    }
    return TRUE;
}

void RsTerminate(void) {
    psTerminate();
}

RwBool RsInitialize(void) {
    RsGlobal.appName = "RenderWare Application";
    RsGlobal.width = 0;
    RsGlobal.height = 0;
    RsGlobal.quit = FALSE;
    RsGlobal.keyboard.kind = RS_INPUT_KEYBOARD;
    RsGlobal.keyboard.handler = NULL;
    RsGlobal.keyboard.used = FALSE;
    RsGlobal.field_0x20.kind = RS_INPUT_KIND_1;
    RsGlobal.field_0x20.handler = NULL;
    RsGlobal.field_0x20.used = FALSE;
    RsGlobal.field_0x2C.kind = RS_INPUT_KIND_2;
    RsGlobal.field_0x2C.handler = NULL;
    RsGlobal.field_0x2C.used = FALSE;
    return psInitialize();
}

void RsCharsetPrint(RtCharset *charset, const RwChar *str, RwInt32 col, RwInt32 row,
                    RwInt32 flags) {
    RtCharsetDesc desc;
    RwUInt32 width = RwEngineInstance->curCamera->frameBuffer->width;
    RwUInt32 height = RwEngineInstance->curCamera->frameBuffer->height;

    RtCharsetGetDesc(charset, &desc);
    RwInt32 len = static_cast<RwInt32>(rwstrlen(str));

    /* From here on col and row are pixels. */
    col *= desc.width;
    row *= desc.height;

    if (flags & 1) {
        col += desc.width * 5;
    } else if (flags & 2) {
        col += width - desc.width * (len + 5);
    }

    if (flags == 1 || flags == 2 || flags == 0) {
        row += (height - desc.height) / 2;
    }

    if (flags & 4) {
        row += desc.height * 2;
    } else if (flags & 8) {
        row += height - desc.height * 5;
    }

    if (flags == 4 || flags == 8 || flags == 0) {
        col += (width - desc.width * len) / 2;
    }

    fn_80478AC8(charset, str, col, row);
}

void *RsFopen(const RwChar *name, const RwChar *access) {
    return RwFopen(name, access);
}

} /* extern "C" */
