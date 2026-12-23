/* RenderWare materials: the material rights stream extension, the material module's free list,
 * creating and destroying materials, their textures, and reading a material from a stream. */
#include "rw/rpworld.h"
#include <string.h>
#include "layout_check.h"

/* The stream header of a material (0x1C bytes) */
typedef struct MaterialChunk {
    /* 0x00 */ RwInt32 flags;
    /* 0x04 */ RwRGBA color; /* bytes, not converted */
    /* 0x08 */ RwInt32 unused;
    /* 0x0C */ RwBool textured;
    /* 0x10 */ RwSurfaceProperties surfaceProps;
} MaterialChunk;
CHECK_SIZEOF(MaterialChunk, 0x1C);

/* The material module's globals in the engine (inferred) */
typedef struct MaterialGlobals {
    /* 0x0 */ RwFreeList *materialFreeList;
} MaterialGlobals;
CHECK_SIZEOF(MaterialGlobals, 0x4);

#define MATERIALGLOBALS()                                                                          \
    RWPLUGINOFFSET(MaterialGlobals, RwEngineInstance, lbl_805F14E8.globalsOffset)
#define MATERIALGLOBAL(var) (MATERIALGLOBALS()->var)

static RwPluginRegistry lbl_8056D840 = {sizeof(RpMaterial), sizeof(RpMaterial), 0, 0, NULL, NULL};

/* the surface properties of a new material */
static RwSurfaceProperties lbl_8056D858 = {1.0f, 1.0f, 1.0f};

static RwFreeList lbl_805E15F0; /* the material free list */

static RwInt32 lbl_805EDDB8 = 256; /* material free list entries per block */
static RwInt32 lbl_805EDDBC = 1;   /* material free list blocks to preallocate */

/* declared in reverse address order (the compiler places them in .sbss last first) */
static RwModuleInfo lbl_805F14E8;
static RwUInt32 lbl_805F14E4; /* material pipeline plugin, from the last material stream's rights */
static RwUInt32 lbl_805F14E0; /* material pipeline plugin data */

/* material rights stream read */
RwStream *fn_8045AF28(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                      RwInt32 size) {
    if (RwStreamReadInt32(stream, (RwInt32 *)&lbl_805F14E4, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (length == 8 &&
        RwStreamReadInt32(stream, (RwInt32 *)&lbl_805F14E0, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    return stream;
}

/* material rights stream write */
RwStream *fn_8045AFA4(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                      RwInt32 size) {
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
RwInt32 fn_8045B020(const void *object, RwInt32 offset, RwInt32 size) {
    const RpMaterial *material = object;
    const RxPipeline *pipeline = material->pipeline;

    if (pipeline != NULL && pipeline->pluginId != 0) {
        return 8;
    }
    return 0;
}

/* engine plugin constructor: the material free list */
void *fn_8045B048(void *instance, RwInt32 offset, RwInt32 size) {
    lbl_805F14E8.globalsOffset = offset;
    MATERIALGLOBAL(materialFreeList) = RwFreeListCreateAndPreallocateSpace(
        lbl_8056D840.sizeOfStruct, lbl_805EDDB8, 4, lbl_805EDDBC, &lbl_805E15F0,
        rwMEMHINTDUR_GLOBAL | rwID_MATERIAL);
    if (MATERIALGLOBAL(materialFreeList) == NULL) {
        return NULL;
    }
    lbl_805F14E8.numInstances++;
    return instance;
}

/* engine plugin destructor */
void *fn_8045B0D8(void *instance, RwInt32 offset, RwInt32 size) {
    if (MATERIALGLOBAL(materialFreeList) != NULL) {
        RwFreeListDestroy(MATERIALGLOBAL(materialFreeList));
        MATERIALGLOBAL(materialFreeList) = NULL;
    }
    lbl_805F14E8.numInstances--;
    return instance;
}

RpMaterial *fn_8045B13C(void) {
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
    material->surfaceProps = lbl_8056D858;
    _rwPluginRegistryInitObject(&lbl_8056D840, material);
    return material;
}

/* Releases a material; the last reference drops its texture and frees it */
RwBool fn_8045B1F4(RpMaterial *material) {
    if (material->refCount == 1) {
        _rwPluginRegistryDeInitObject(&lbl_8056D840, material);
        fn_8045B270(material, NULL);
        RwFreeListFree(MATERIALGLOBAL(materialFreeList), material);
    } else {
        material->refCount--;
    }
    return TRUE;
}

/* Sets a material's texture, taking a reference to the new one and releasing the old one */
RpMaterial *fn_8045B270(RpMaterial *material, RwTexture *texture) {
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
RwInt32 fn_8045B2CC(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructor,
                    RwPluginObjectDestructor destructor, RwPluginObjectCopy copy) {
    return _rwPluginRegistryAddPlugin(&lbl_8056D840, size, pluginID, constructor, destructor, copy);
}

RwInt32 fn_8045B30C(RwUInt32 pluginID, RwPluginDataChunkReadCallBack read,
                    RwPluginDataChunkWriteCallBack write,
                    RwPluginDataChunkGetSizeCallBack getSize) {
    return _rwPluginRegistryAddPluginStream(&lbl_8056D840, pluginID, read, write, getSize);
}

/* Reads a material: its header, its texture, then its plugin data and rights */
RpMaterial *fn_8045B348(RwStream *stream) {
    RwUInt32 length;
    RwUInt32 version;
    MaterialChunk header;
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

        material = fn_8045B13C();
        if (material == NULL) {
            return NULL;
        }
        material->color = header.color;
        material->surfaceProps = header.surfaceProps;
        material->texture = NULL;

        if (header.textured) {
            if (!RwStreamFindChunk(stream, rwID_TEXTURE, NULL, &version)) {
                fn_8045B1F4(material);
                return NULL;
            }
            if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
                material->texture = RwTextureStreamRead(stream);
            } else {
                fn_8045B1F4(material);
                RPWORLDERROR((E_RW_BADVERSION));
                return NULL;
            }
        }

        lbl_805F14E4 = 0;
        lbl_805F14E0 = 0;
        if (_rwPluginRegistryReadDataChunks(&lbl_8056D840, stream, material) == NULL) {
            fn_8045B1F4(material);
            return NULL;
        }
        if (lbl_805F14E4 != 0) {
            _rwPluginRegistryInvokeRights(&lbl_8056D840, lbl_805F14E4, material, lbl_805F14E0);
        }
        return material;
    }
    RPWORLDERROR((E_RW_BADVERSION));
    return NULL;
}
