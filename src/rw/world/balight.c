/* RenderWare lights: the light module's free list, creating, destroying and reading lights, and
 * their radius, colour and cone angle. */
#include "rw/rpworld.h"
#include "rw/rwmath.h"
#include <math.h>
#include <string.h>
#include "layout_check.h"

/* the first stream version that stores minusCosAngle itself (inferred) */
#define rwSTREAMLIGHTCONEVERSION 0x30300

/* The stream header of a light (0x18 bytes) */
typedef struct RpLightChunkInfo {
    /* 0x00 */ RwReal radius;
    /* 0x04 */ RwReal red;
    /* 0x08 */ RwReal green;
    /* 0x0C */ RwReal blue;
    /* 0x10 */ RwReal minusCosAngle;
    /* 0x14 */ RwUInt32 typeAndFlags; /* the type in bits 16-23, the flags in the low byte */
} RpLightChunkInfo;
CHECK_SIZEOF(RpLightChunkInfo, 0x18);

/* The light module's globals in the engine (inferred) */
typedef struct LightGlobals {
    /* 0x0 */ RwFreeList *lightFreeList;
} LightGlobals;
CHECK_SIZEOF(LightGlobals, 0x4);

#define LIGHTGLOBALS() RWPLUGINOFFSET(LightGlobals, RwEngineInstance, lightModule.globalsOffset)
#define LIGHTGLOBAL(var) (LIGHTGLOBALS()->var)

static RwPluginRegistry lightTKList = {sizeof(RpLight), sizeof(RpLight), 0, 0, NULL, NULL};

static RwFreeList _rpLightFreeList;

static RwInt32 _rpLightFreeListBlockSize = 32;     /* light free list entries per block */
static RwInt32 _rpLightFreeListPreallocBlocks = 1; /* light free list blocks to preallocate */

static RwModuleInfo lightModule;

/* the free list callback that destroys the lights still in use when the module closes */
static void LightTidyDestroyLight(void *light, void *data) {
    RpLightDestroy(light);
}

/* the light's frame sync: nothing to do */
static void *LightSync(void *object) {
    return object;
}

/* Sets a light's radius */
RpLight *RpLightSetRadius(RpLight *light, RwReal radius) {
    RwFrame *frame = light->object.object.parent;

    light->radius = radius;
    if (frame != NULL) {
        RwFrameUpdateObjects(frame);
    }
    return light;
}

/* Sets a light's colour, noting whether it is grey */
RpLight *RpLightSetColor(RpLight *light, const RwRGBAReal *color) {
    light->color = *color;
    if (light->color.red == light->color.green && light->color.red == light->color.blue) {
        light->object.object.privateFlags = rpLIGHTPRIVATENOCHROMA;
    } else {
        light->object.object.privateFlags = 0;
    }
    return light;
}

/* The cone angle of a spot light, in radians */
RwReal RpLightGetConeAngle(const RpLight *light) {
    RwReal angle;

    RwACosMacro(angle, -light->minusCosAngle);
    return angle;
}

/* Sets the cone angle of a spot light: 0 to pi/2 radians */
RpLight *RpLightSetConeAngle(RpLight *light, RwReal angle) {
    if (angle < 0.0f || angle > 1.5707964f) {
        return NULL;
    }
    light->minusCosAngle = -(RwReal)cos(angle);
    return light;
}

/* plugin registration with lights */
RwInt32 RpLightRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                              RwPluginObjectConstructor constructor,
                              RwPluginObjectDestructor destructor, RwPluginObjectCopy copy) {
    return _rwPluginRegistryAddPlugin(&lightTKList, size, pluginID, constructor, destructor, copy);
}

RwInt32 RpLightRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack read,
                                    RwPluginDataChunkWriteCallBack write,
                                    RwPluginDataChunkGetSizeCallBack getSize) {
    return _rwPluginRegistryAddPluginStream(&lightTKList, pluginID, read, write, getSize);
}

/* Reads a light: its header, then its plugin data */
RpLight *RpLightStreamRead(RwStream *stream) {
    RwUInt32 length;
    RwUInt32 version;
    RpLightChunkInfo header;
    RpLight *light;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &length, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        memset(&header, 0, sizeof(header));
        if (length != RwStreamRead(stream, &header, length)) {
            return NULL;
        }
        RwMemNative32(&header, sizeof(header));

        light = RpLightCreate((header.typeAndFlags >> 16) & 0xFF);
        if (light == NULL) {
            return NULL;
        }
        light->radius = header.radius;
        light->color.red = header.red;
        light->color.green = header.green;
        light->color.blue = header.blue;
        if (version < rwSTREAMLIGHTCONEVERSION) {
            /* older streams store the tangent of the cone angle */
            light->minusCosAngle =
                -_rwSqrt(1.0f / (1.0f + header.minusCosAngle * header.minusCosAngle));
        } else {
            light->minusCosAngle = header.minusCosAngle;
        }
        if (light->color.red == light->color.green && light->color.red == light->color.blue) {
            light->object.object.privateFlags = rpLIGHTPRIVATENOCHROMA;
        } else {
            light->object.object.privateFlags = 0;
        }
        light->object.object.flags = header.typeAndFlags;

        if (_rwPluginRegistryReadDataChunks(&lightTKList, stream, light) == NULL) {
            return NULL;
        }
        return light;
    }
    RPWORLDERROR((E_RW_BADVERSION));
    return NULL;
}

RwBool RpLightDestroy(RpLight *light) {
    _rwPluginRegistryDeInitObject(&lightTKList, light);
    _rwObjectHasFrameReleaseFrame(light);
    RwFreeListFree(LIGHTGLOBAL(lightFreeList), light);
    return TRUE;
}

RpLight *RpLightCreate(RwInt32 type) {
    RpLight *light = RwFreeListAlloc(LIGHTGLOBAL(lightFreeList), rwMEMHINTDUR_EVENT | rwID_LIGHT);

    if (light == NULL) {
        return NULL;
    }
    RWOBJECTINITIALIZE(&light->object.object, rpLIGHT, type);
    light->object.sync = LightSync;
    light->radius = 0.0f;
    light->minusCosAngle = 0.0f;
    light->color.red = 1.0f;
    light->color.green = 1.0f;
    light->color.blue = 1.0f;
    light->color.alpha = 1.0f;
    light->object.object.privateFlags = rpLIGHTPRIVATENOCHROMA;
    rwLinkListInitialize(&light->WorldSectorsInLight);
    light->inWorld.prev = NULL;
    light->inWorld.next = NULL;
    light->lightFrame = RwEngineInstance->lightFrame - 1;
    light->object.object.flags = rpLIGHTLIGHTATOMICS | rpLIGHTLIGHTWORLD;
    _rwPluginRegistryInitObject(&lightTKList, light);
    return light;
}

/* engine plugin destructor: destroys the lights still in use, then the free list */
void *_rpLightClose(void *instance, RwInt32 offset, RwInt32 size) {
    RwFreeListForAllUsed(LIGHTGLOBAL(lightFreeList), LightTidyDestroyLight, NULL);
    RwFreeListDestroy(LIGHTGLOBAL(lightFreeList));
    LIGHTGLOBAL(lightFreeList) = NULL;
    lightModule.numInstances--;
    return instance;
}

/* engine plugin constructor: the light free list */
void *_rpLightOpen(void *instance, RwInt32 offset, RwInt32 size) {
    lightModule.globalsOffset = offset;
    LIGHTGLOBAL(lightFreeList) = RwFreeListCreateAndPreallocateSpace(
        lightTKList.sizeOfStruct, _rpLightFreeListBlockSize, 4, _rpLightFreeListPreallocBlocks,
        &_rpLightFreeList, rwMEMHINTDUR_GLOBAL | rwID_LIGHT);
    if (LIGHTGLOBAL(lightFreeList) != NULL) {
        lightModule.numInstances++;
        return instance;
    }
    return NULL;
}
