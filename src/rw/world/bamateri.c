/* RenderWare materials: the material rights stream extension, the material module's free list,
 * creating and destroying materials, their textures, and reading a material from a stream. */
#include "rw/rpworld.h"
#include <string.h>
#include "layout_check.h"

/* The stream header of a material (0x1C bytes) */
typedef struct RpMaterialChunkInfo {
    /* 0x00 */ RwInt32 flags;
    /* 0x04 */ RwRGBA color; /* bytes, not converted */
    /* 0x08 */ RwInt32 unused;
    /* 0x0C */ RwBool textured;
    /* 0x10 */ RwSurfaceProperties surfaceProps;
} RpMaterialChunkInfo;
CHECK_SIZEOF(RpMaterialChunkInfo, 0x1C);

/* The material module's globals in the engine (inferred) */
typedef struct MaterialGlobals {
    /* 0x0 */ RwFreeList *materialFreeList;
} MaterialGlobals;
CHECK_SIZEOF(MaterialGlobals, 0x4);

#define MATERIALGLOBALS()                                                                          \
    RWPLUGINOFFSET(MaterialGlobals, RwEngineInstance, materialModule.globalsOffset)
#define MATERIALGLOBAL(var) (MATERIALGLOBALS()->var)

static RwPluginRegistry materialTKList = {sizeof(RpMaterial), sizeof(RpMaterial), 0, 0, NULL, NULL};

/* the surface properties of a new material */
static RwSurfaceProperties defaultSurfaceProperties = {1.0f, 1.0f, 1.0f};

static RwFreeList _rpMaterialFreeList;

static RwInt32 _rpMaterialFreeListBlockSize = 256;    /* material free list entries per block */
static RwInt32 _rpMaterialFreeListPreallocBlocks = 1; /* material free list blocks to preallocate */

/* declared in reverse address order (the compiler places them in .sbss last first) */
static RwModuleInfo materialModule;
/* material pipeline plugin, from the last material stream's rights */
static RwUInt32 lastSeenRightsPluginId;
static RwUInt32 lastSeenExtraData; /* material pipeline plugin data */

/* material rights stream read */
RwStream *_rpReadMaterialRights(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                                RwInt32 size) {
    if (RwStreamReadInt32(stream, (RwInt32 *)&lastSeenRightsPluginId, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (length == 8 &&
        RwStreamReadInt32(stream, (RwInt32 *)&lastSeenExtraData, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    return stream;
}

/* material rights stream write */
RwStream *_rpWriteMaterialRights(RwStream *stream, RwInt32 length, const void *object,
                                 RwInt32 offset, RwInt32 size) {
    const RpMaterial *material = object;

    if (RwStreamWriteInt32(stream, (RwInt32 *)&material->pipeline->pluginId, sizeof(RwInt32)) ==
        NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(stream, (RwInt32 *)&material->pipeline->pluginData, sizeof(RwInt32)) !=
        NULL) {
        return stream;
    }
    return NULL;
}

/* material rights stream size: only for a pipeline that a plugin owns */
RwInt32 _rpSizeMaterialRights(const void *object, RwInt32 offset, RwInt32 size) {
    const RpMaterial *material = object;
    const RxPipeline *pipeline = material->pipeline;

    if (pipeline != NULL && pipeline->pluginId != 0) {
        return 8;
    }
    return 0;
}

/* engine plugin constructor: the material free list */
void *_rpMaterialOpen(void *instance, RwInt32 offset, RwInt32 size) {
    materialModule.globalsOffset = offset;
    MATERIALGLOBAL(materialFreeList) = RwFreeListCreateAndPreallocateSpace(
        materialTKList.sizeOfStruct, _rpMaterialFreeListBlockSize, 4,
        _rpMaterialFreeListPreallocBlocks, &_rpMaterialFreeList,
        rwMEMHINTDUR_GLOBAL | rwID_MATERIAL);
    if (MATERIALGLOBAL(materialFreeList) == NULL) {
        return NULL;
    }
    materialModule.numInstances++;
    return instance;
}

/* engine plugin destructor */
void *_rpMaterialClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (MATERIALGLOBAL(materialFreeList) != NULL) {
        RwFreeListDestroy(MATERIALGLOBAL(materialFreeList));
        MATERIALGLOBAL(materialFreeList) = NULL;
    }
    materialModule.numInstances--;
    return instance;
}

RpMaterial *RpMaterialCreate(void) {
    RpMaterial *material =
        RwFreeListAlloc(MATERIALGLOBAL(materialFreeList), rwMEMHINTDUR_EVENT | rwID_MATERIAL);
    RwRGBA white;

    if (material == NULL) {
        return NULL;
    }
    material->refCount = 1;
    white.red = 255;
    white.green = 255;
    white.blue = 255;
    white.alpha = 255;
    material->color = white;
    material->texture = NULL;
    material->pipeline = NULL;
    material->surfaceProps = defaultSurfaceProperties;
    _rwPluginRegistryInitObject(&materialTKList, material);
    return material;
}

/* Releases a material; the last reference drops its texture and frees it */
RwBool RpMaterialDestroy(RpMaterial *material) {
    if (material->refCount == 1) {
        _rwPluginRegistryDeInitObject(&materialTKList, material);
        RpMaterialSetTexture(material, NULL);
        RwFreeListFree(MATERIALGLOBAL(materialFreeList), material);
    } else {
        material->refCount--;
    }
    return TRUE;
}

/* Sets a material's texture, taking a reference to the new one and releasing the old one */
RpMaterial *RpMaterialSetTexture(RpMaterial *material, RwTexture *texture) {
    if (texture != NULL) {
        texture->refCount++;
    }
    if (material->texture != NULL) {
        RwTextureDestroy(material->texture);
    }
    material->texture = texture;
    return material;
}

/* plugin registration with materials */
RwInt32 RpMaterialRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                                 RwPluginObjectConstructor constructor,
                                 RwPluginObjectDestructor destructor, RwPluginObjectCopy copy) {
    return _rwPluginRegistryAddPlugin(&materialTKList, size, pluginID, constructor, destructor,
                                      copy);
}

RwInt32 RpMaterialRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack read,
                                       RwPluginDataChunkWriteCallBack write,
                                       RwPluginDataChunkGetSizeCallBack getSize) {
    return _rwPluginRegistryAddPluginStream(&materialTKList, pluginID, read, write, getSize);
}

/* Reads a material: its header, its texture, then its plugin data and rights */
RpMaterial *RpMaterialStreamRead(RwStream *stream) {
    RwUInt32 length;
    RwUInt32 version;
    RpMaterialChunkInfo header;
    RwRGBA color;
    RpMaterial *material;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &length, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        memset(&header, 0, sizeof(header));
        if (length != RwStreamRead(stream, &header, length)) {
            return NULL;
        }
        /* the colour is bytes, which the conversion must not touch */
        color = header.color;
        RwMemNative32(&header, sizeof(header));
        header.color = color;

        material = RpMaterialCreate();
        if (material == NULL) {
            return NULL;
        }
        material->color = header.color;
        material->surfaceProps = header.surfaceProps;
        material->texture = NULL;

        if (header.textured) {
            if (!RwStreamFindChunk(stream, rwID_TEXTURE, NULL, &version)) {
                RpMaterialDestroy(material);
                return NULL;
            }
            if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
                material->texture = RwTextureStreamRead(stream);
            } else {
                RpMaterialDestroy(material);
                RPWORLDERROR((E_RW_BADVERSION));
                return NULL;
            }
        }

        lastSeenRightsPluginId = 0;
        lastSeenExtraData = 0;
        if (_rwPluginRegistryReadDataChunks(&materialTKList, stream, material) == NULL) {
            RpMaterialDestroy(material);
            return NULL;
        }
        if (lastSeenRightsPluginId != 0) {
            _rwPluginRegistryInvokeRights(&materialTKList, lastSeenRightsPluginId, material,
                                          lastSeenExtraData);
        }
        return material;
    }
    RPWORLDERROR((E_RW_BADVERSION));
    return NULL;
}
