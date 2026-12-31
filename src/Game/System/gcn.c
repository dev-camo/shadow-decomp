/* The GameCube's part of the framework: main and the functions of gcn.h (USA (GUPE8P)
 * 0x80050EBC..0x800513E0). The file name is original: psTerminate passes it to OSPanic
 * (0x80050F08). Definitions are in reverse address order, like those of the game's C++ files:
 * deferred inlining emits the functions and the two static variables last-defined first. (The file
 * also matches with the other order and without deferred inlining.) */
#include <dolphin/dvd.h>
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <dolphin/types.h>
#include <dolphin/vi.h>

#include "Game/System/MemoryFunctions.h"
#include "Game/System/RsFramework.h"
#include "Game/System/DiscError.h"
#include "Game/System/gcn.h"
#include "rw/rtfsyst.h"
#include "rw/rtgcnfs.h"
#include "rw/rwcore.h"

/* The read cache of the DVD file system that psInstallFileSystem creates: 0x800 bytes for each of
 * up to four open files (name inferred). DVD reads store to it directly, so it must be 32-byte
 * aligned. That alignment also accounts for the unused bytes before this file's .bss (USA (GUPE8P)
 * 0x80573CB8) and behind s_deviceConfig (0x80573CCC). */
static u8 s_dvdCache[0x2000] ATTRIBUTE_ALIGN(32);
/* The display that main opens RenderWare with (name inferred). */
static RwGameCubeDeviceConfig s_deviceConfig;

void psErrorMessage(const RwChar *message) {}

void psCameraShowRaster(RwCamera *camera) {
    RwCameraShowRaster(camera, 0, 0);
}

u32 psTimer(void) {
    return OSTicksToMilliseconds(OSGetTime());
}

s64 psMicroTimer(void) {
    return OSTicksToMicroseconds(OSGetTime());
}

RwChar *psPathnameCreate(const RwChar *path) {
    RwChar *result;
    size_t size;

    size = rwstrlen(path) + 1;
    result = (RwChar *)RwOsGetMemoryInterface()->rwmalloc(size, 0);
    if (result != NULL) {
        RwChar *separator;

        if (path[0] == '.') {
            path++;
        }
        if (path[0] == '/') {
            path++;
        }
        if (path[0] == '\\') {
            path++;
        }
        if (path[0] == ':') {
            path++;
        }
        rwstrcpy(result, path);
        while ((separator = rwstrchr(result, '\\')) != NULL) {
            *separator = '/';
        }
        while ((separator = rwstrchr(result, ':')) != NULL) {
            *separator = '/';
        }
    }
    return result;
}

void psPathnameDestroy(RwChar *path) {
    if (path != NULL) {
        RwOsGetMemoryInterface()->rwfree(path);
    }
}

RwBool psInstallFileSystem(void) {
    RtFileSystem *fileSystem;
    const RwChar *deviceName = "dvd:";
    const RwChar *fileSystemName = "dvd";

    fileSystem = fn_8047B40C(4, s_dvdCache, 0x800, deviceName, fileSystemName);
    if (fileSystem != NULL) {
        InitDiscErrorThreads();
        ((RtGCNFileSystem *)fileSystem)->errorCallBack = DiscErrorFileSystemCallback;
        if (!RtFSManagerRegister(fileSystem)) {
            return FALSE;
        }
        RtFSManagerSetDefaultFileSystem(fileSystem);
    } else {
        return FALSE;
    }
    InstallResetPreRetraceCallback();
    return TRUE;
}

RwBool psNativeTextureSupport(void) {
    return TRUE;
}

int main(int argc, char **argv) {
    int i;
    RwVideoMode videoMode;
    RwRect screen;

    DVDSetAutoFatalMessaging(TRUE);

    s_deviceConfig.pixFmt = GX_PF_RGB8_Z24;
    s_deviceConfig.fifoSize = 0x40000;

    if (RsEventHandler(RS_EVENT_INITIALIZE, NULL) == RS_EVENT_FAILED) {
        return 0;
    }

    for (i = 1; i < argc; i++) {
        RsEventHandler(RS_EVENT_PRE_INIT_COMMAND_LINE, argv[i]);
    }

    if (RsEventHandler(RS_EVENT_RW_INITIALIZE, &s_deviceConfig) == RS_EVENT_FAILED) {
        RsEventHandler(RS_EVENT_TERMINATE, NULL);
        return 0;
    }

    for (i = 1; i < argc; i++) {
        RsEventHandler(RS_EVENT_COMMAND_LINE, argv[i]);
    }

    RwEngineGetVideoModeInfo(&videoMode, RwEngineGetCurrentVideoMode());

    RsGlobal.width = videoMode.width;
    RsGlobal.height = videoMode.height;

    screen.x = 0;
    screen.y = 0;
    screen.w = RsGlobal.width;
    screen.h = RsGlobal.height;

    RsEventHandler(RS_EVENT_SCREEN_RECT, &screen);

    while (!RsGlobal.quit) {
        RsEventHandler(RS_EVENT_FRAME, NULL);
        CheckDiscError();
    }

    RsEventHandler(RS_EVENT_RW_TERMINATE, NULL);
    RsEventHandler(RS_EVENT_TERMINATE, NULL);

    return 0;
}

RwBool psInitialize(void) {
    GXSetMisc(GX_MT_XF_FLUSH, 8);
    OSInit();
    DVDInit();
    VIInit();

    switch (VIGetTvFormat()) {
    case VI_NTSC:
        s_deviceConfig.renderMode = &GXNtsc480IntDf;
        break;
    case VI_PAL:
        s_deviceConfig.renderMode = &GXPal528IntDf;
        break;
    case VI_MPAL:
        s_deviceConfig.renderMode = &GXMpal480IntDf;
        break;
    default:
        break;
    }
    return TRUE;
}

void psTerminate(void) {
    OSPanic("gcn.c", 0x318, "The End.");
}

RwBool psSelectDevice(RwBool useDefault) {
    (void)useDefault;
    return TRUE;
}

RsEventResult PsEventHandler(RsEvent event, void *param) {
    switch (event) {
    case RS_EVENT_GET_MEMORY_FUNCTIONS:
        if (!psGetMemoryFunctions((RwMemoryFunctions *)param)) {
            return RS_EVENT_FAILED;
        }
        break;
    default:
        break;
    }
    return RS_EVENT_NOT_HANDLED;
}
