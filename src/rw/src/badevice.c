/* RenderWare engine: initializing, opening, starting, stopping, closing and terminating it, its
 * device requests, video modes and plugins. */
#include "rw/rwcore.h"
#include <string.h>
#include "layout_check.h"

/* RwEngineInitFlag: free list entries are allocated and freed with the memory functions */
#define rwENGINEINITNOFREELISTS 0x1

/* A device sub system's description; only its name is written here, and the name's size is
 * RenderWare's */
typedef struct RwSubSystemInfo {
    RwChar name[80];
} RwSubSystemInfo;
CHECK_SIZEOF(RwSubSystemInfo, 0x50);

/* The engine plugin registry: the engine globals with their plugins' data */
static RwPluginRegistry engineTKList = {sizeof(RwGlobals), sizeof(RwGlobals), 0, 0, NULL, NULL};

/* The engine globals while no engine is open */
static RwGlobals staticGlobals;

RwGlobals *RwEngineInstance;
static RwUInt32 engineInstancesOpened; /* the number of engine instances */

/* Allocates a free list entry with the memory functions, when free lists are disabled */
static void *MallocWrapper(RwFreeList *freeList, RwUInt32 hint) {
    return RwMalloc(freeList->entrySize, hint);
}

/* Frees a free list entry with the memory functions, when free lists are disabled */
static RwFreeList *FreeWrapper(RwFreeList *freeList, void *mem) {
    RwFree(mem);
    return freeList;
}

/* Makes a device system request. When the device fails it, the engine answers the sub system
 * requests for its one rendering sub system and accepts the start and stop notifications. */
RwBool _rwDeviceSystemRequest(RwDevice *device, RwInt32 requestID, void *out, void *inOut,
                              RwInt32 numIn) {
    RwBool result;

    result = device->fpSystem(requestID, out, inOut, numIn);
    if (!result) {
        switch (requestID) {
        case rwDEVICESYSTEMFINALIZESTART:
        case rwDEVICESYSTEMINITIATESTOP:
            result = TRUE;
            break;
        case rwDEVICESYSTEMGETNUMSUBSYSTEMS:
            *(RwInt32 *)out = 1;
            result = TRUE;
            break;
        case rwDEVICESYSTEMGETSUBSYSTEMINFO:
            result = (numIn == 0);
            if (result) {
                rwstrcpy(((RwSubSystemInfo *)out)->name, "Only rendering sub system");
            }
            break;
        case rwDEVICESYSTEMGETCURRENTSUBSYSTEM:
            *(RwInt32 *)out = 0;
            result = TRUE;
            break;
        case rwDEVICESYSTEMSETSUBSYSTEM:
            result = (numIn == 0);
            break;
        }
    }
    if (!result) {
        RWERRORCORE((E_RW_DEVICEERROR, requestID));
    }
    return result;
}

RwUInt32 _rwGetNumEngineInstances(void) {
    return engineInstancesOpened;
}

/* The library version: 3.7.0.2 */
RwInt32 RwEngineGetVersion(void) {
    return 0x37002;
}

RwInt32 RwEngineRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                               RwPluginObjectConstructor constructor,
                               RwPluginObjectDestructor destructor) {
    return _rwPluginRegistryAddPlugin(&engineTKList, size, pluginID, constructor, destructor, NULL);
}

RwInt32 RwEngineGetPluginOffset(RwUInt32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(&engineTKList, pluginID);
}

RwVideoMode *RwEngineGetVideoModeInfo(RwVideoMode *modeinfo, RwInt32 modeIndex) {
    if (!_rwDeviceSystemRequest(&RwEngineInstance->dOpenDevice, rwDEVICESYSTEMGETMODEINFO, modeinfo,
                                NULL, modeIndex)) {
        modeinfo = NULL;
    }
    return modeinfo;
}

/* The current video mode, or -1 */
RwInt32 RwEngineGetCurrentVideoMode(void) {
    RwInt32 mode;

    if (_rwDeviceSystemRequest(&RwEngineInstance->dOpenDevice, rwDEVICESYSTEMGETMODE, &mode, NULL,
                               0)) {
        return mode;
    }
    return -1;
}

/* Stops a started engine: the device is told, the engine plugins are deinitialized and the
 * device stops */
RwBool RwEngineStop(void) {
    RwDevice *device;
    RwBool result;

    device = &RwEngineInstance->dOpenDevice;
    _rwDeviceSystemRequest(device, rwDEVICESYSTEMINITIATESTOP, NULL, NULL, 0);
    _rwPluginRegistryDeInitObject(&engineTKList, RwEngineInstance);
    result = _rwDeviceSystemRequest(device, rwDEVICESYSTEMSTOP, NULL, NULL, 0);
    if (result) {
        RwEngineInstance->engineStatus = rwENGINESTATUSOPENED;
    }
    return result;
}

/* Starts an opened engine: the device starts, the engine plugins are initialized, the gamma is
 * set and the device is told. If the plugins fail, the device stops again. */
RwBool RwEngineStart(void) {
    RwDevice *device;

    device = &RwEngineInstance->dOpenDevice;
    if (_rwDeviceSystemRequest(device, rwDEVICESYSTEMSTART, NULL, NULL, 0)) {
        if (_rwPluginRegistryInitObject(&engineTKList, RwEngineInstance) != NULL) {
            RwImageSetGamma(RwEngineInstance->dOpenDevice.gammaCorrection);
            _rwDeviceSystemRequest(device, rwDEVICESYSTEMFINALIZESTART, NULL, NULL, 0);
            RwEngineInstance->engineStatus = rwENGINESTATUSSTARTED;
            return TRUE;
        }
        _rwDeviceSystemRequest(device, rwDEVICESYSTEMSTOP, NULL, NULL, 0);
    }
    return FALSE;
}

/* Closes an opened engine: the device closes, and the engine globals go back to the static copy */
RwBool RwEngineClose(void) {
    RwBool result;

    result =
        _rwDeviceSystemRequest(&RwEngineInstance->dOpenDevice, rwDEVICESYSTEMCLOSE, NULL, NULL, 0);
    if (result) {
        RwGlobals *engine = RwEngineInstance;

        RwEngineInstance = &staticGlobals;
        memcpy(RwEngineInstance, engine, sizeof(RwGlobals));
        RwFree(engine);
        engineInstancesOpened--;
        RwEngineInstance->engineStatus = rwENGINESTATUSINITED;
    }
    return result;
}

/* Opens the engine on a device (inferred helper, inlined into RwEngineOpen): allocates the engine
 * globals with their plugins' data and registers, opens and asks the device for its standard
 * functions. On failure the static engine globals are the instance again. */
static inline RwBool EngineOpenOnDevice(RwDevice *device, RwEngineOpenParams *initParams) {
    RwGlobals *engine;

    RwEngineInstance = (RwGlobals *)RwMalloc(engineTKList.sizeOfStruct, rwMEMHINTDUR_GLOBAL);
    engine = RwEngineInstance;
    if (engine != NULL) {
        memcpy(engine, &staticGlobals, sizeof(RwGlobals));
        _rwDeviceSystemRequest(device, rwDEVICESYSTEMREGISTER, &RwEngineInstance->dOpenDevice,
                               &RwEngineInstance->memoryFuncs, 0);
        if (_rwDeviceSystemRequest(device, rwDEVICESYSTEMOPEN, NULL, initParams, 0)) {
            _rwDeviceSystemRequest(device, rwDEVICESYSTEMSTANDARDS, RwEngineInstance->stdFunc, NULL,
                                   rwSTANDARDNUMOFSTANDARD);
            engineInstancesOpened++;
            return TRUE;
        }
        RwEngineInstance = &staticGlobals;
        memcpy(RwEngineInstance, engine, sizeof(RwGlobals));
        RwFree(engine);
        return FALSE;
    }
    RwEngineInstance = &staticGlobals;
    RWERRORCORE((E_RW_NOMEM, engineTKList.sizeOfStruct));
    return FALSE;
}

/* Opens an initialized engine on the device: the engine globals are allocated with their plugins'
 * data, and the device is registered, opened and asked for its standard functions */
RwBool RwEngineOpen(RwEngineOpenParams *initParams) {
    RwBool result;

    if (RwEngineInstance == NULL) {
        RwEngineInstance = &staticGlobals;
    }
    result = (RwEngineInstance->engineStatus == rwENGINESTATUSINITED);
    if (result) {
        result = (initParams != NULL);
        if (result) {
            RwDevice *device = _rwDeviceGetHandle();

            result = (device != NULL);
            if (result) {
                result = EngineOpenOnDevice(device, initParams);
                if (result) {
                    RwEngineInstance->engineStatus = rwENGINESTATUSOPENED;
                }
            }
        } else {
            RWERRORCORE((E_RW_NULLP));
        }
    } else {
        RWERRORCORE((E_RW_BADENGINESTATE));
    }
    return result;
}

/* Terminates an initialized engine once no engine is open */
RwBool RwEngineTerm(void) {
    RwBool result;

    result = (engineInstancesOpened == 0);
    if (result) {
        _rwPluginRegistryClose();
        _rwMemoryClose();
        RwEngineInstance->engineStatus = rwENGINESTATUSIDLE;
    }
    return result;
}

/* Initializes the engine: its free list functions, memory and string functions, plugin
 * registration and the core modules' plugins, then the device's plugins */
RwBool RwEngineInit(const RwMemoryFunctions *memFuncs, RwUInt32 initFlags, RwUInt32 resArenaSize) {
    RwBool result = FALSE;

    RwEngineInstance = &staticGlobals;
    if (initFlags & rwENGINEINITNOFREELISTS) {
        RwEngineInstance->rwfreelistalloc = MallocWrapper;
        RwEngineInstance->rwfreelistfree = FreeWrapper;
        _rwFreeListEnable(FALSE);
    } else {
        RwEngineInstance->rwfreelistalloc = _rwFreeListAllocReal;
        RwEngineInstance->rwfreelistfree = _rwFreeListFreeReal;
        _rwFreeListEnable(TRUE);
    }
    RwEngineInstance->resArenaInitSize = resArenaSize;

    if (RwEngineInstance->engineStatus == rwENGINESTATUSIDLE) {
        result = _rwStringOpen();
        if (result) {
            result = _rwMemoryOpen(memFuncs);
            if (result) {
                result = _rwPluginRegistryOpen();
                if (result) {
                    /* Each offset is negative if its registration failed */
                    RwInt32 offsets;

                    offsets = _rwPluginRegistryAddPlugin(&engineTKList, 8, rwID_ERRORMODULE,
                                                         _rwErrorOpen, _rwErrorClose, NULL);
                    offsets |= _rwPluginRegistryAddPlugin(&engineTKList, 8, rwID_VECTORMODULE,
                                                          _rwVectorOpen, _rwVectorClose, NULL);
                    offsets |= _rwPluginRegistryAddPlugin(&engineTKList, 0, rwID_COLORMODULE,
                                                          _rwColorOpen, _rwColorClose, NULL);
                    offsets |= _rwPluginRegistryAddPlugin(&engineTKList, 0x18, rwID_MATRIXMODULE,
                                                          _rwMatrixOpen, _rwMatrixClose, NULL);
                    offsets |= _rwPluginRegistryAddPlugin(&engineTKList, 4, rwID_FRAMEMODULE,
                                                          _rwFrameOpen, _rwFrameClose, NULL);
                    offsets |=
                        _rwPluginRegistryAddPlugin(&engineTKList, 4, rwID_STREAMMODULE,
                                                   _rwStreamModuleOpen, _rwStreamModuleClose, NULL);
                    offsets |= _rwPluginRegistryAddPlugin(&engineTKList, 4, rwID_CAMERAMODULE,
                                                          _rwCameraOpen, _rwCameraClose, NULL);
                    offsets |= _rwPluginRegistryAddPlugin(&engineTKList, 0x220, rwID_IMAGEMODULE,
                                                          _rwImageOpen, _rwImageClose, NULL);
                    offsets |= _rwPluginRegistryAddPlugin(&engineTKList, 0x64, rwID_RASTERMODULE,
                                                          _rwRasterOpen, _rwRasterClose, NULL);
                    offsets |= _rwPluginRegistryAddPlugin(&engineTKList, 0x34, rwID_TEXTUREMODULE,
                                                          _rwTextureOpen, _rwTextureClose, NULL);
                    offsets |= _rwPluginRegistryAddPlugin(&engineTKList, sizeof(rwPipeGlobals),
                                                          rwID_PIPEMODULE, _rwRenderPipelineOpen,
                                                          _rwRenderPipelineClose, NULL);
                    offsets |=
                        _rwPluginRegistryAddPlugin(&engineTKList, 4, rwID_CHUNKGROUPMODULE,
                                                   _rwChunkGroupOpen, _rwChunkGroupClose, NULL);
                    offsets |= _rwPipeAttach();
                    offsets |= _rwPluginRegistryAddPlugin(&engineTKList, 0x74, rwID_IMMEDIATEMODULE,
                                                          _rwIm3DOpen, _rwIm3DClose, NULL);
                    offsets |= _rwPluginRegistryAddPlugin(&engineTKList, sizeof(RwResourcesGlobals),
                                                          rwID_RESOURCESMODULE, _rwResourcesOpen,
                                                          _rwResourcesClose, NULL);

                    result = !(offsets < 0);
                    if (result) {
                        result = _rwDeviceRegisterPlugin();
                        if (result) {
                            RwEngineInstance->engineStatus = rwENGINESTATUSINITED;
                            return result;
                        }
                    }
                    _rwPluginRegistryClose();
                }
                _rwMemoryClose();
            }
            _rwStringClose();
        }
    }
    return result;
}
