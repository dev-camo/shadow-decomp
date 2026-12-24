/* RenderWare material effects plugin (plugin ID 0x120): the engine plugin (the material data free
 * list and the platform pipelines), the material, atomic and world sector plugin data and their
 * streams, the bumped texture made for a bump map, the plugin attachment, and the effect setters
 * and getters. */
#include "rw/rpmatfx.h"
#include <string.h>

#define rwMEMHINT_MATFX (rwMEMHINTDUR_EVENT | rpID_MATFXPLUGIN)

/* The addressing in a texture's filterAddressing word when both directions share one, else 0
 * (name inferred) */
static inline RwTextureAddressMode MatFXTextureAddressing(RwUInt32 filterAddressing) {
    RwTextureAddressMode addressing = rwTEXTUREADDRESSNATEXTUREADDRESS;

    if (((filterAddressing & rwTEXTUREADDRESSINGUMASK) >> 8) ==
        ((filterAddressing & rwTEXTUREADDRESSINGVMASK) >> 12)) {
        addressing = (filterAddressing & rwTEXTUREADDRESSINGVMASK) >> 12;
    }
    return addressing;
}

/* The plugin's globals (inferred) */
typedef struct rpMatFXGlobals {
    /* 0x0 */ RwModuleInfo module;
    /* 0x8 */ RwFreeList *freeList; /* of rpMatFXMaterialData */
} rpMatFXGlobals;
CHECK_SIZEOF(rpMatFXGlobals, 0xC);

rpMatFXGlobals MatFXInfo = {{0, 0}, NULL};
/* material data free list entries per block */
static RwInt32 _rpMatFXMaterialDataFreeListBlockSize = 128;
/* material data free list blocks to preallocate */
static RwInt32 _rpMatFXMaterialDataFreeListPreallocBlocks = 1;
static RwFreeList _rpMatFXMaterialDataFreeList;

/* declared in reverse address order (the compiler places them in .sbss last first) */
static RwInt32 MatFXWorldSectorDataOffset;
static RwInt32 MatFXAtomicDataOffset; /* atomic plugin offset */
RwInt32 MatFXMaterialDataOffset;

/* the plugin data of an atomic and of a world sector: whether its material effects are rendered */
#define MATFXATOMICGETDATA(atomic) RWPLUGINOFFSET(RwBool, atomic, MatFXAtomicDataOffset)
#define MATFXWORLDSECTORGETDATA(sector) RWPLUGINOFFSET(RwBool, sector, MatFXWorldSectorDataOffset)

/* The slot of a material's effects that has an effect, or NULL (name inferred) */
static inline MatFXEffectData *MatFXMaterialDataGetSlot(rpMatFXMaterialData *data,
                                                        RpMatFXMaterialFlags flag) {
    RwUInt8 i;

    for (i = 0; i < rpMATFXNUMSLOTS; i++) {
        if (data->data[i].flag == flag) {
            return &data->data[i];
        }
    }
    return NULL;
}

/* A material's effects, made empty when it has none, or NULL when they cannot be allocated
 * (name inferred) */
static inline rpMatFXMaterialData *MatFXMaterialDataCreate(RpMaterial *material) {
    rpMatFXMaterialData *data = *MATFXMATERIALGETDATA(material);

    if (data == NULL) {
        data = RwFreeListAlloc(MatFXInfo.freeList, rwMEMHINT_MATFX);
        if (data == NULL) {
            return NULL;
        }
        memset(data, 0, sizeof(rpMatFXMaterialData));
        *MATFXMATERIALGETDATA(material) = data;
    }
    return data;
}

/* Releases the textures of a material's effects and clears them */
static inline void MatFXMaterialDataClean(rpMatFXMaterialData *data) {
    MatFXEffectData *effect;
    RwUInt8 i;

    for (i = 0; i < rpMATFXNUMSLOTS; i++) {
        effect = &data->data[i];
        switch (effect->flag) {
        case rpMATFXEFFECTBUMPMAP:
            if (effect->data.bumpMap.bumpedTexture != NULL) {
                RwTextureDestroy(effect->data.bumpMap.bumpedTexture);
            }
            if (effect->data.bumpMap.texture != NULL) {
                RwTextureDestroy(effect->data.bumpMap.texture);
            }
            break;
        case rpMATFXEFFECTENVMAP:
            if (effect->data.envMap.texture != NULL) {
                RwTextureDestroy(effect->data.envMap.texture);
            }
            break;
        case rpMATFXEFFECTDUAL:
            if (effect->data.dual.texture != NULL) {
                RwTextureDestroy(effect->data.dual.texture);
            }
            break;
        case rpMATFXEFFECTUVTRANSFORM:
            effect->data.uvAnim.baseTransform = NULL;
            effect->data.uvAnim.dualTransform = NULL;
            break;
        }
    }
    memset(data, 0, sizeof(rpMatFXMaterialData));
}

/* Writes the name of the bumped texture made from a base texture (or none) and a bump map texture:
 * the characters of the two textures' names interleaved, up to 30 of them (name inferred) */
static inline void MatFXBumpedTextureName(RwChar *name, const RwTexture *baseTexture,
                                          const RwTexture *bumpTexture) {
    const RwChar *names[2];
    RwInt32 count = 0;
    RwChar *out = name;
    RwInt32 j;

    if (baseTexture != NULL) {
        names[0] = baseTexture->name;
        names[1] = bumpTexture->name;
    } else {
        names[0] = names[1] = bumpTexture->name;
    }
    while (count < rwTEXTUREBASENAMELENGTH - 2 && (*names[0] != '\0' || *names[1] != '\0')) {
        for (j = 0; j < 2; j++) {
            if (*names[j] != '\0') {
                *out++ = *names[j]++;
                count++;
            }
        }
    }
    *out = '\0';
}

static void *MatFXClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (--MatFXInfo.module.numInstances == 0) {
        _rpMatFXPipelinesDestroy();
    }
    if (MatFXInfo.freeList != NULL) {
        RwFreeListDestroy(MatFXInfo.freeList);
        MatFXInfo.freeList = NULL;
    }
    return instance;
}

static void *MatFXOpen(void *instance, RwInt32 offset, RwInt32 size) {
    if (MatFXInfo.module.numInstances == 0) {
        MatFXInfo.freeList = RwFreeListCreateAndPreallocateSpace(
            sizeof(rpMatFXMaterialData), _rpMatFXMaterialDataFreeListBlockSize, 4,
            _rpMatFXMaterialDataFreeListPreallocBlocks, &_rpMatFXMaterialDataFreeList,
            rwMEMHINTDUR_GLOBAL | rpID_MATFXPLUGIN);
        if (MatFXInfo.freeList == NULL) {
            return NULL;
        }
        if (!_rpMatFXPipelinesCreate()) {
            return NULL;
        }
    }
    MatFXInfo.module.numInstances++;
    return instance;
}

static void *MatFXMaterialConstructor(void *object, RwInt32 offset, RwInt32 size) {
    *MATFXMATERIALGETDATA(object) = NULL;
    return object;
}

static void *MatFXMaterialDestructor(void *object, RwInt32 offset, RwInt32 size) {
    rpMatFXMaterialData *data = *MATFXMATERIALGETDATA(object);

    if (data != NULL) {
        MatFXMaterialDataClean(data);
        RwFreeListFree(MatFXInfo.freeList, data);
        *MATFXMATERIALGETDATA(object) = NULL;
    }
    return object;
}

/* The two materials must have storage for the registered plugin pointer. The source
 * slots must agree with the material effect, since the getters and setters assume they
 * can find each effect. For a bump map, the copy takes a reference to each non-null
 * texture. It does not copy invBumpWidth from the source. */
static void *MatFXMaterialCopy(void *dstObject, const void *srcObject, RwInt32 offset,
                               RwInt32 size) {
    const RpMaterial *srcMaterial;
    const rpMatFXMaterialData *srcData;
    RpMaterial *dstMaterial;
    RpMatFXMaterialFlags effectType;
    RwUInt8 i;
    rpMatFXMaterialData *dstData;

    srcMaterial = srcObject;
    dstMaterial = dstObject;
    srcData = *MATFXMATERIALGETDATA(srcMaterial);

    if (srcData == NULL) {
        return NULL;
    }
    dstData = MatFXMaterialDataCreate(dstMaterial);
    if (dstData == NULL) {
        return NULL;
    }

    /* Set up the material's effect first. A combined effect such as BUMPENVMAP
     * selects a different effect in each slot. */
    effectType = srcData->flags;
    RpMatFXMaterialSetEffects(dstMaterial, effectType);

    for (i = 0; i < rpMATFXNUMSLOTS; i++) {
        effectType = srcData->data[i].flag;
        switch (effectType) {
        case rpMATFXEFFECTBUMPMAP: {
            const MatFXBumpMapData *srcBump = &srcData->data[i].data.bumpMap;
            MatFXBumpMapData *dstBump = &dstData->data[i].data.bumpMap;
            RwFrame *frame = RpMatFXMaterialGetBumpMapFrame(srcMaterial);
            RwReal coef = RpMatFXMaterialGetBumpMapCoefficient(srcMaterial);

            RpMatFXMaterialSetBumpMapFrame(dstMaterial, frame);
            RpMatFXMaterialSetBumpMapCoefficient(dstMaterial, coef);
            dstBump->bumpedTexture = srcBump->bumpedTexture;
            dstBump->texture = srcBump->texture;
            if (dstBump->bumpedTexture != NULL) {
                dstBump->bumpedTexture->refCount++;
            }
            if (dstBump->texture != NULL) {
                dstBump->texture->refCount++;
            }
            break;
        }
        case rpMATFXEFFECTENVMAP: {
            RwTexture *texture = RpMatFXMaterialGetEnvMapTexture(srcMaterial);
            RwFrame *frame = RpMatFXMaterialGetEnvMapFrame(srcMaterial);
            RwReal coef = RpMatFXMaterialGetEnvMapCoefficient(srcMaterial);
            RwBool useFrameBufferAlpha = RpMatFXMaterialGetEnvMapFrameBufferAlpha(srcMaterial);

            if (texture != NULL) {
                RpMatFXMaterialSetEnvMapTexture(dstMaterial, texture);
            }
            RpMatFXMaterialSetEnvMapFrame(dstMaterial, frame);
            RpMatFXMaterialSetEnvMapFrameBufferAlpha(dstMaterial, useFrameBufferAlpha);
            RpMatFXMaterialSetEnvMapCoefficient(dstMaterial, coef);
            break;
        }
        case rpMATFXEFFECTDUAL: {
            RwTexture *texture = RpMatFXMaterialGetDualTexture(srcMaterial);
            RwBlendFunction srcBlendMode;
            RwBlendFunction dstBlendMode;

            RpMatFXMaterialGetDualBlendModes(srcMaterial, &srcBlendMode, &dstBlendMode);
            if (texture != NULL) {
                RpMatFXMaterialSetDualTexture(dstMaterial, texture);
            }
            RpMatFXMaterialSetDualBlendModes(dstMaterial, srcBlendMode, dstBlendMode);
            break;
        }
        case rpMATFXEFFECTUVTRANSFORM: {
            RwMatrix *baseTransform;
            RwMatrix *dualTransform;

            /* the returned materials replace both pointers for the following slots */
            srcMaterial =
                RpMatFXMaterialGetUVTransformMatrices(srcMaterial, &baseTransform, &dualTransform);
            dstMaterial =
                RpMatFXMaterialSetUVTransformMatrices(dstMaterial, baseTransform, dualTransform);
            break;
        }
        }
    }
    return dstObject;
}

RwStream *_rpMatFXStreamWriteTexture(RwStream *stream, const RwTexture *texture) {
    RwBool hasTexture = texture != NULL;

    if (RwStreamWriteInt32(stream, &hasTexture, sizeof(hasTexture)) == NULL) {
        return NULL;
    }
    if (hasTexture) {
        if (RwTextureStreamWrite(texture, stream) == NULL) {
            return NULL;
        }
    }
    return stream;
}

RwStream *_rpMatFXStreamReadTexture(RwStream *stream, RwTexture **texture) {
    RwBool hasTexture;
    RwError error;

    if (RwStreamReadInt32(stream, &hasTexture, sizeof(hasTexture)) == NULL) {
        return NULL;
    }
    if (hasTexture) {
        if (!RwStreamFindChunk(stream, rwID_TEXTURE, NULL, NULL)) {
            return NULL;
        }

        /* a texture that cannot be read is no error, unless reading it reported one other than
         * E_RW_READTEXMASK (the texture read callback returned NULL) */
        RwErrorGet(&error);
        *texture = RwTextureStreamRead(stream);
        if (*texture == NULL) {
            RwErrorGet(&error);
            if (error.errorCode != E_RW_NOERROR && error.errorCode != E_RW_READTEXMASK) {
                RwErrorSet(&error);
                return NULL;
            }
        }
    } else {
        *texture = NULL;
    }
    return stream;
}

RwUInt32 _rpMatFXStreamSizeTexture(const RwTexture *texture) {
    RwUInt32 size = sizeof(RwBool);

    if (texture != NULL) {
        size = RwTextureStreamGetSize(texture) + rwCHUNKHEADERSIZE + sizeof(RwBool);
    }
    return size;
}

static RwStream *MatFXMaterialStreamWrite(RwStream *stream, RwInt32 length, const void *object,
                                          RwInt32 offset, RwInt32 size) {
    const rpMatFXMaterialData *data = *MATFXMATERIALGETDATA(object);
    RwInt32 value;
    RpMatFXMaterialFlags flag;
    RwReal coef;
    RwUInt8 i;

    value = data->flags;
    if (RwStreamWriteInt32(stream, &value, sizeof(value)) == NULL) {
        return NULL;
    }

    for (i = 0; i < rpMATFXNUMSLOTS; i++) {
        const MatFXEffectData *effect = &data->data[i];

        flag = effect->flag;
        if (RwStreamWriteInt32(stream, (RwInt32 *)&flag, sizeof(flag)) == NULL) {
            return NULL;
        }

        switch (flag) {
        case rpMATFXEFFECTBUMPMAP:
            coef = -effect->data.bumpMap.coef;
            if (RwStreamWriteReal(stream, &coef, sizeof(coef)) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamWriteTexture(stream, effect->data.bumpMap.bumpedTexture) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamWriteTexture(stream, effect->data.bumpMap.texture) == NULL) {
                return NULL;
            }
            break;
        case rpMATFXEFFECTENVMAP:
            if (RwStreamWriteReal(stream, &effect->data.envMap.coef, sizeof(RwReal)) == NULL) {
                return NULL;
            }
            value = effect->data.envMap.useFrameBufferAlpha;
            if (RwStreamWriteInt32(stream, &value, sizeof(value)) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamWriteTexture(stream, effect->data.envMap.texture) == NULL) {
                return NULL;
            }
            break;
        case rpMATFXEFFECTDUAL:
            value = effect->data.dual.srcBlendMode;
            if (RwStreamWriteInt32(stream, &value, sizeof(value)) == NULL) {
                return NULL;
            }
            value = effect->data.dual.dstBlendMode;
            if (RwStreamWriteInt32(stream, &value, sizeof(value)) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamWriteTexture(stream, effect->data.dual.texture) == NULL) {
                return NULL;
            }
            break;
        case rpMATFXEFFECTUVTRANSFORM:
            break;
        }
    }
    return stream;
}

static RwStream *MatFXMaterialStreamRead(RwStream *stream, RwInt32 length, void *object,
                                         RwInt32 offset, RwInt32 size) {
    RpMaterial *material;
    rpMatFXMaterialData *data;
    RpMatFXMaterialFlags flags;
    RpMatFXMaterialFlags flag;
    RwUInt8 i;

    material = object;
    data = MatFXMaterialDataCreate(material);

    if (data == NULL) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, (RwInt32 *)&flags, sizeof(flags)) == NULL) {
        return NULL;
    }
    RpMatFXMaterialSetEffects(material, flags);

    for (i = 0; i < rpMATFXNUMSLOTS; i++) {
        if (RwStreamReadInt32(stream, (RwInt32 *)&flag, sizeof(flag)) == NULL) {
            return NULL;
        }

        switch (flag) {
        case rpMATFXEFFECTBUMPMAP: {
            RwTexture *bumpedTexture = NULL;
            RwTexture *texture = NULL;
            MatFXEffectData *effect = &data->data[i];
            RwReal coef;

            if (RwStreamReadReal(stream, &coef, sizeof(coef)) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamReadTexture(stream, &bumpedTexture) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamReadTexture(stream, &texture) == NULL) {
                if (bumpedTexture != NULL) {
                    RwTextureDestroy(bumpedTexture);
                }
                return NULL;
            }

            /* without the bumped texture, it is made again from the texture */
            if (bumpedTexture != NULL) {
                effect->data.bumpMap.bumpedTexture = bumpedTexture;
                effect->data.bumpMap.texture = texture;
                effect->data.bumpMap.invBumpWidth =
                    1.0f / effect->data.bumpMap.bumpedTexture->raster->width;
            } else if (texture != NULL) {
                RpMatFXMaterialSetBumpMapTexture(material, texture);
                RwTextureDestroy(texture);
            } else {
                effect->data.bumpMap.bumpedTexture = NULL;
                effect->data.bumpMap.texture = NULL;
            }
            RpMatFXMaterialSetBumpMapCoefficient(material, coef);
            break;
        }
        case rpMATFXEFFECTENVMAP: {
            RwTexture *texture = NULL;
            RwReal coef;
            RwBool useFrameBufferAlpha;

            if (RwStreamReadReal(stream, &coef, sizeof(coef)) == NULL) {
                return NULL;
            }
            if (RwStreamReadInt32(stream, &useFrameBufferAlpha, sizeof(useFrameBufferAlpha)) ==
                NULL) {
                return NULL;
            }
            if (_rpMatFXStreamReadTexture(stream, &texture) == NULL) {
                return NULL;
            }
            if (texture != NULL) {
                RpMatFXMaterialSetEnvMapTexture(material, texture);
                RwTextureDestroy(texture);
            }
            RpMatFXMaterialSetEnvMapCoefficient(material, coef);
            RpMatFXMaterialSetEnvMapFrameBufferAlpha(material, useFrameBufferAlpha);
            break;
        }
        case rpMATFXEFFECTDUAL: {
            RwTexture *texture = NULL;
            RwBlendFunction blendModes[2]; /* source, destination */

            if (RwStreamReadInt32(stream, (RwInt32 *)blendModes, sizeof(blendModes)) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamReadTexture(stream, &texture) == NULL) {
                return NULL;
            }
            if (texture != NULL) {
                RpMatFXMaterialSetDualTexture(material, texture);
                RwTextureDestroy(texture);
            }
            RpMatFXMaterialSetDualBlendModes(material, blendModes[0], blendModes[1]);
            break;
        }
        case rpMATFXEFFECTUVTRANSFORM:
            break;
        }
    }
    return stream;
}

static RwInt32 MatFXMaterialStreamGetSize(const void *object, RwInt32 offset, RwInt32 size) {
    const MatFXEffectData *effect;
    const rpMatFXMaterialData *data;
    RwInt32 streamSize;
    RwUInt8 i;

    data = *MATFXMATERIALGETDATA(object);
    if (data == NULL || data->flags == rpMATFXEFFECTNULL) {
        return 0;
    }

    streamSize = sizeof(RwInt32);
    for (i = 0; i < rpMATFXNUMSLOTS; i++) {
        effect = &data->data[i];
        streamSize += sizeof(RwInt32);
        switch (effect->flag) {
        case rpMATFXEFFECTBUMPMAP:
            streamSize += sizeof(RwReal);
            streamSize += _rpMatFXStreamSizeTexture(effect->data.bumpMap.bumpedTexture);
            streamSize += _rpMatFXStreamSizeTexture(effect->data.bumpMap.texture);
            break;
        case rpMATFXEFFECTENVMAP:
            streamSize += sizeof(RwReal) + sizeof(RwBool);
            streamSize += _rpMatFXStreamSizeTexture(effect->data.envMap.texture);
            break;
        case rpMATFXEFFECTDUAL:
            streamSize += sizeof(RwInt32) + sizeof(RwInt32);
            streamSize += _rpMatFXStreamSizeTexture(effect->data.dual.texture);
            break;
        case rpMATFXEFFECTUVTRANSFORM:
            break;
        }
    }
    return streamSize;
}

static void *MatFXAtomicConstructor(void *object, RwInt32 offset, RwInt32 size) {
    *MATFXATOMICGETDATA(object) = FALSE;
    return object;
}

static void *MatFXAtomicDestructor(void *object, RwInt32 offset, RwInt32 size) {
    *MATFXATOMICGETDATA(object) = FALSE;
    return object;
}

static void *MatFXAtomicCopy(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size) {
    if (*MATFXATOMICGETDATA(srcObject)) {
        *MATFXATOMICGETDATA(dstObject) = TRUE;
    }
    return dstObject;
}

static RwStream *MatFXAtomicStreamWrite(RwStream *stream, RwInt32 length, const void *object,
                                        RwInt32 offset, RwInt32 size) {
    RwBool enabled = *MATFXATOMICGETDATA(object);

    return RwStreamWriteInt32(stream, &enabled, sizeof(enabled));
}

static RwStream *MatFXAtomicStreamRead(RwStream *stream, RwInt32 length, void *object,
                                       RwInt32 offset, RwInt32 size) {
    RwBool enabled;

    if (RwStreamReadInt32(stream, &enabled, sizeof(enabled)) == NULL) {
        return NULL;
    }
    if (enabled) {
        RpMatFXAtomicEnableEffects(object);
    }
    return stream;
}

static RwInt32 MatFXAtomicStreamGetSize(const void *object, RwInt32 offset, RwInt32 size) {
    return *MATFXATOMICGETDATA(object) == FALSE ? 0 : sizeof(RwBool);
}

static void *MatFXWorldSectorConstructor(void *object, RwInt32 offset, RwInt32 size) {
    *MATFXWORLDSECTORGETDATA(object) = FALSE;
    return object;
}

static void *MatFXWorldSectorDestructor(void *object, RwInt32 offset, RwInt32 size) {
    *MATFXWORLDSECTORGETDATA(object) = FALSE;
    return object;
}

static void *MatFXWorldSectorCopy(void *dstObject, const void *srcObject, RwInt32 offset,
                                  RwInt32 size) {
    if (*MATFXWORLDSECTORGETDATA(srcObject)) {
        *MATFXWORLDSECTORGETDATA(dstObject) = TRUE;
    }
    return dstObject;
}

static RwStream *MatFXWorldSectorStreamWrite(RwStream *stream, RwInt32 length, const void *object,
                                             RwInt32 offset, RwInt32 size) {
    RwBool enabled = *MATFXWORLDSECTORGETDATA(object);

    return RwStreamWriteInt32(stream, &enabled, sizeof(enabled));
}

static RwStream *MatFXWorldSectorStreamRead(RwStream *stream, RwInt32 length, void *object,
                                            RwInt32 offset, RwInt32 size) {
    RwBool enabled;

    if (RwStreamReadInt32(stream, &enabled, sizeof(enabled)) == NULL) {
        return NULL;
    }
    if (enabled) {
        RpMatFXWorldSectorEnableEffects(object);
    }
    return stream;
}

static RwInt32 MatFXWorldSectorStreamGetSize(const void *object, RwInt32 offset, RwInt32 size) {
    return *MATFXWORLDSECTORGETDATA(object) == FALSE ? 0 : sizeof(RwBool);
}

/* Makes the texture rendered for a bump map: the base texture (white without one) with the bump
 * map's brightness, resampled to the base texture's size, as its alpha. It takes the base
 * texture's filtering and addressing and both textures' names. */
RwTexture *_rpMatFXTextureMaskCreate(RwTexture *baseTexture, RwTexture *bumpTexture) {
    RwRaster *baseRaster;
    RwRaster *bumpRaster;
    RwInt32 bumpWidth;
    RwInt32 bumpHeight;
    RwInt32 width;
    RwInt32 height;
    RwImage *bumpImage;
    RwImage *image;
    RwImage *resampled;
    RwInt32 rasterWidth;
    RwInt32 rasterHeight;
    RwInt32 rasterDepth;
    RwInt32 rasterFormat;
    RwRaster *raster;
    RwTexture *texture;
    RwTextureAddressMode addressing;
    RwTextureFilterMode filtering;

    bumpRaster = bumpTexture->raster;
    baseRaster = NULL;
    bumpWidth = bumpRaster->width;
    bumpHeight = bumpRaster->height;
    bumpImage = RwImageCreate(bumpWidth, bumpHeight, 32);
    RwImageAllocatePixels(bumpImage);
    RwImageSetFromRaster(bumpImage, bumpRaster);

    if (baseTexture != NULL) {
        baseRaster = baseTexture->raster;
        width = baseRaster->width;
        height = baseRaster->height;
        image = RwImageCreate(width, height, 32);
        RwImageAllocatePixels(image);
        RwImageSetFromRaster(image, baseRaster);
    } else {
        RwInt32 x;
        RwInt32 y;

        width = bumpRaster->width;
        height = bumpRaster->height;
        image = RwImageCreate(width, height, 32);
        RwImageAllocatePixels(image);
        for (y = 0; y < height; y++) {
            for (x = 0; x < width; x++) {
                *(RwUInt32 *)(image->cpPixels + image->stride * y + (x << 2)) = 0xFFFFFFFF;
            }
        }
    }

    if (width != bumpWidth || height != bumpHeight) {
        resampled = RwImageCreate(width, height, 32);
        RwImageAllocatePixels(resampled);
        RwImageResample(resampled, bumpImage);
        RwImageDestroy(bumpImage);
        bumpImage = resampled;
    }
    RwImageMakeMask(bumpImage);
    RwImageApplyMask(image, bumpImage);

    RwImageFindRasterFormat(image, rwRASTERTYPETEXTURE, &rasterWidth, &rasterHeight, &rasterDepth,
                            &rasterFormat);
    if ((baseTexture != NULL ? RwRasterGetFormat(baseRaster) : RwRasterGetFormat(bumpRaster)) &
        rwRASTERFORMATMIPMAP) {
        rasterFormat |= rwRASTERFORMATMIPMAP | rwRASTERFORMATAUTOMIPMAP;
    }
    raster = RwRasterCreate(rasterWidth, rasterHeight, rasterDepth, rasterFormat);
    RwRasterSetFromImage(raster, image);
    texture = RwTextureCreate(raster);

    if (baseTexture != NULL) {
        filtering = RwTextureGetFilterMode(baseTexture);
        addressing = MatFXTextureAddressing(baseTexture->filterAddressing);
    } else {
        filtering = RwTextureGetFilterMode(bumpTexture);
        addressing = MatFXTextureAddressing(bumpTexture->filterAddressing);
    }
    RwTextureSetAddressing(texture, addressing);
    RwTextureSetFilterMode(texture, filtering);

    RwImageDestroy(image);
    RwImageDestroy(bumpImage);

    /* the name buffer's initializer runs after the images are destroyed, so it is declared in this
     * block */
    {
        RwChar name[rwTEXTUREBASENAMELENGTH] = {0};

        MatFXBumpedTextureName(name, baseTexture, bumpTexture);
        RwTextureSetName(texture, name);
    }
    return texture;
}

RwBool RpMatFXPluginAttach(void) {
    if (RwEngineRegisterPlugin(0, rpID_MATFXPLUGIN, MatFXOpen, MatFXClose) < 0) {
        return FALSE;
    }

    MatFXMaterialDataOffset = RpMaterialRegisterPlugin(sizeof(rpMatFXMaterialData *),
                                                       rpID_MATFXPLUGIN, MatFXMaterialConstructor,
                                                       MatFXMaterialDestructor, MatFXMaterialCopy);
    if (MatFXMaterialDataOffset < 0) {
        return FALSE;
    }
    if (RpMaterialRegisterPluginStream(rpID_MATFXPLUGIN, MatFXMaterialStreamRead,
                                       MatFXMaterialStreamWrite, MatFXMaterialStreamGetSize) < 0) {
        return FALSE;
    }

    MatFXAtomicDataOffset =
        RpAtomicRegisterPlugin(sizeof(RwBool), rpID_MATFXPLUGIN, MatFXAtomicConstructor,
                               MatFXAtomicDestructor, MatFXAtomicCopy);
    if (MatFXAtomicDataOffset < 0) {
        return FALSE;
    }
    if (RpAtomicRegisterPluginStream(rpID_MATFXPLUGIN, MatFXAtomicStreamRead,
                                     MatFXAtomicStreamWrite, MatFXAtomicStreamGetSize) < 0) {
        return FALSE;
    }

    MatFXWorldSectorDataOffset =
        RpWorldSectorRegisterPlugin(sizeof(RwBool), rpID_MATFXPLUGIN, MatFXWorldSectorConstructor,
                                    MatFXWorldSectorDestructor, MatFXWorldSectorCopy);
    if (MatFXWorldSectorDataOffset < 0) {
        return FALSE;
    }
    if (RpWorldSectorRegisterPluginStream(rpID_MATFXPLUGIN, MatFXWorldSectorStreamRead,
                                          MatFXWorldSectorStreamWrite,
                                          MatFXWorldSectorStreamGetSize) < 0) {
        return FALSE;
    }

    return _rpMultiTexturePlatformPluginsAttach() != FALSE;
}

RpAtomic *RpMatFXAtomicEnableEffects(RpAtomic *atomic) {
    RwBool *enabled = MATFXATOMICGETDATA(atomic);

    if (!*enabled) {
        if (_rpMatFXPipelineAtomicSetup(atomic) == NULL) {
            return NULL;
        }
        *enabled = TRUE;
    }
    return atomic;
}

RwBool RpMatFXAtomicQueryEffects(RpAtomic *atomic) {
    return *MATFXATOMICGETDATA(atomic);
}

RpWorldSector *RpMatFXWorldSectorEnableEffects(RpWorldSector *worldSector) {
    RwBool *enabled = MATFXWORLDSECTORGETDATA(worldSector);

    if (!*enabled) {
        if (_rpMatFXPipelineWorldSectorSetup(worldSector) == NULL) {
            return NULL;
        }
        *enabled = TRUE;
    }
    return worldSector;
}

/* Sets the effects, clearing the slots when they change; a dual pass blends by source alpha */
RpMaterial *RpMatFXMaterialSetEffects(RpMaterial *material, RpMatFXMaterialFlags flags) {
    rpMatFXMaterialData *data = MatFXMaterialDataCreate(material);

    if (data == NULL) {
        return NULL;
    }
    if (flags == rpMATFXEFFECTNULL || (data->flags != rpMATFXEFFECTNULL && data->flags != flags)) {
        MatFXMaterialDataClean(data);
    }

    data->flags = flags;
    switch (data->flags) {
    case rpMATFXEFFECTNULL:
        break;
    case rpMATFXEFFECTBUMPMAP:
        data->data[0].flag = rpMATFXEFFECTBUMPMAP;
        break;
    case rpMATFXEFFECTENVMAP:
        data->data[0].flag = rpMATFXEFFECTENVMAP;
        break;
    case rpMATFXEFFECTBUMPENVMAP:
        data->data[0].flag = rpMATFXEFFECTBUMPMAP;
        data->data[1].flag = rpMATFXEFFECTENVMAP;
        break;
    case rpMATFXEFFECTDUAL:
        data->data[0].flag = rpMATFXEFFECTDUAL;
        RpMatFXMaterialSetDualBlendModes(material, rwBLENDSRCALPHA, rwBLENDINVSRCALPHA);
        break;
    case rpMATFXEFFECTUVTRANSFORM:
        data->data[0].flag = rpMATFXEFFECTUVTRANSFORM;
        break;
    case rpMATFXEFFECTDUALUVTRANSFORM:
        data->data[0].flag = rpMATFXEFFECTUVTRANSFORM;
        data->data[1].flag = rpMATFXEFFECTDUAL;
        RpMatFXMaterialSetDualBlendModes(material, rwBLENDSRCALPHA, rwBLENDINVSRCALPHA);
        break;
    }
    return material;
}

RpMatFXMaterialFlags RpMatFXMaterialGetEffects(const RpMaterial *material) {
    const rpMatFXMaterialData *data = *MATFXMATERIALGETDATA(material);

    if (data == NULL) {
        return rpMATFXEFFECTNULL;
    }
    return data->flags;
}

/* Sets the bump map texture, and the bumped texture made from it and the material's texture,
 * which is shared through the current texture dictionary */
RpMaterial *RpMatFXMaterialSetBumpMapTexture(RpMaterial *material, RwTexture *texture) {
    MatFXBumpMapData *bumpMap =
        &MatFXMaterialDataGetSlot(*MATFXMATERIALGETDATA(material), rpMATFXEFFECTBUMPMAP)
             ->data.bumpMap;
    RwTexture *baseTexture;

    if (bumpMap->texture != NULL) {
        RwTextureDestroy(bumpMap->texture);
        bumpMap->texture = NULL;
    }
    if (bumpMap->bumpedTexture != NULL) {
        RwTextureDestroy(bumpMap->bumpedTexture);
        bumpMap->bumpedTexture = NULL;
        bumpMap->invBumpWidth = 0.0f;
    }

    if (texture != NULL) {
        RwBool unsized;

        bumpMap->texture = texture;
        bumpMap->texture->refCount++;

        baseTexture = material->texture;
        unsized = texture->raster->width == 0;
        if (!unsized && baseTexture != NULL) {
            unsized = baseTexture->raster->width == 0;
        }
        if (!unsized) {
            RwChar name[rwTEXTUREBASENAMELENGTH] = {0};
            RwTexDictionary *dict;

            MatFXBumpedTextureName(name, baseTexture, texture);

            dict = RwTexDictionaryGetCurrent();
            bumpMap->bumpedTexture = NULL;
            if (dict != NULL) {
                bumpMap->bumpedTexture = RwTexDictionaryFindNamedTexture(dict, name);
            }
            if (bumpMap->bumpedTexture == NULL) {
                bumpMap->bumpedTexture = _rpMatFXSetupBumpMapTexture(baseTexture, texture);
                if (bumpMap->bumpedTexture == NULL) {
                    return NULL;
                }
                if (dict != NULL) {
                    RwTexDictionaryAddTexture(dict, bumpMap->bumpedTexture);
                }
            } else {
                bumpMap->bumpedTexture->refCount++;
            }
            bumpMap->invBumpWidth = 1.0f / bumpMap->bumpedTexture->raster->width;
        }
    } else {
        /* the material must have a texture here: a NULL one is dereferenced, as in the original */
        bumpMap->invBumpWidth = 1.0f / material->texture->raster->width;
    }
    return material;
}

/* the slot of a material's effects with an effect */
#define MATFXSLOT(material, flag)                                                                  \
    (&MatFXMaterialDataGetSlot(*MATFXMATERIALGETDATA(material), flag)->data)

RpMaterial *RpMatFXMaterialSetBumpMapFrame(RpMaterial *material, RwFrame *frame) {
    MATFXSLOT(material, rpMATFXEFFECTBUMPMAP)->bumpMap.frame = frame;
    return material;
}

RpMaterial *RpMatFXMaterialSetBumpMapCoefficient(RpMaterial *material, RwReal coef) {
    MATFXSLOT(material, rpMATFXEFFECTBUMPMAP)->bumpMap.coef = -coef;
    return material;
}

RwTexture *RpMatFXMaterialGetBumpMapTexture(const RpMaterial *material) {
    return MATFXSLOT(material, rpMATFXEFFECTBUMPMAP)->bumpMap.texture;
}

RwFrame *RpMatFXMaterialGetBumpMapFrame(const RpMaterial *material) {
    return MATFXSLOT(material, rpMATFXEFFECTBUMPMAP)->bumpMap.frame;
}

RwReal RpMatFXMaterialGetBumpMapCoefficient(const RpMaterial *material) {
    return -MATFXSLOT(material, rpMATFXEFFECTBUMPMAP)->bumpMap.coef;
}

RpMaterial *RpMatFXMaterialSetEnvMapTexture(RpMaterial *material, RwTexture *texture) {
    MatFXEnvMapData *envMap = &MATFXSLOT(material, rpMATFXEFFECTENVMAP)->envMap;

    texture->refCount++;
    if (envMap->texture != NULL) {
        RwTextureDestroy(envMap->texture);
        envMap->texture = NULL;
    }
    envMap->texture = texture;
    return material;
}

RpMaterial *RpMatFXMaterialSetEnvMapFrame(RpMaterial *material, RwFrame *frame) {
    MATFXSLOT(material, rpMATFXEFFECTENVMAP)->envMap.frame = frame;
    return material;
}

RpMaterial *RpMatFXMaterialSetEnvMapFrameBufferAlpha(RpMaterial *material,
                                                     RwBool useFrameBufferAlpha) {
    MATFXSLOT(material, rpMATFXEFFECTENVMAP)->envMap.useFrameBufferAlpha = useFrameBufferAlpha;
    return material;
}

RpMaterial *RpMatFXMaterialSetEnvMapCoefficient(RpMaterial *material, RwReal coef) {
    MATFXSLOT(material, rpMATFXEFFECTENVMAP)->envMap.coef = coef;
    return material;
}

RwTexture *RpMatFXMaterialGetEnvMapTexture(const RpMaterial *material) {
    return MATFXSLOT(material, rpMATFXEFFECTENVMAP)->envMap.texture;
}

RwFrame *RpMatFXMaterialGetEnvMapFrame(const RpMaterial *material) {
    return MATFXSLOT(material, rpMATFXEFFECTENVMAP)->envMap.frame;
}

RwBool RpMatFXMaterialGetEnvMapFrameBufferAlpha(const RpMaterial *material) {
    return MATFXSLOT(material, rpMATFXEFFECTENVMAP)->envMap.useFrameBufferAlpha;
}

RwReal RpMatFXMaterialGetEnvMapCoefficient(const RpMaterial *material) {
    return MATFXSLOT(material, rpMATFXEFFECTENVMAP)->envMap.coef;
}

RpMaterial *RpMatFXMaterialSetDualTexture(RpMaterial *material, RwTexture *texture) {
    MatFXDualData *dual = &MATFXSLOT(material, rpMATFXEFFECTDUAL)->dual;

    texture->refCount++;
    if (dual->texture != NULL) {
        RwTextureDestroy(dual->texture);
        dual->texture = NULL;
    }
    dual->texture = texture;
    _rpMatFXSetupDualRenderState(dual, rwRENDERSTATETEXTUREADDRESS);
    _rpMatFXSetupDualRenderState(dual, rwRENDERSTATETEXTURERASTER);
    return material;
}

RpMaterial *RpMatFXMaterialSetDualBlendModes(RpMaterial *material, RwBlendFunction srcBlendMode,
                                             RwBlendFunction dstBlendMode) {
    MatFXDualData *dual = &MATFXSLOT(material, rpMATFXEFFECTDUAL)->dual;

    dual->srcBlendMode = srcBlendMode;
    dual->dstBlendMode = dstBlendMode;
    _rpMatFXSetupDualRenderState(dual, rwRENDERSTATESRCBLEND);
    _rpMatFXSetupDualRenderState(dual, rwRENDERSTATEDESTBLEND);
    return material;
}

RwTexture *RpMatFXMaterialGetDualTexture(const RpMaterial *material) {
    return MATFXSLOT(material, rpMATFXEFFECTDUAL)->dual.texture;
}

const RpMaterial *RpMatFXMaterialGetDualBlendModes(const RpMaterial *material,
                                                   RwBlendFunction *srcBlendMode,
                                                   RwBlendFunction *dstBlendMode) {
    const MatFXDualData *dual = &MATFXSLOT(material, rpMATFXEFFECTDUAL)->dual;

    *srcBlendMode = dual->srcBlendMode;
    *dstBlendMode = dual->dstBlendMode;
    return material;
}

RpMaterial *RpMatFXMaterialSetUVTransformMatrices(RpMaterial *material, RwMatrix *baseTransform,
                                                  RwMatrix *dualTransform) {
    MatFXUVAnimData *uvAnim = &MATFXSLOT(material, rpMATFXEFFECTUVTRANSFORM)->uvAnim;

    uvAnim->baseTransform = baseTransform;
    uvAnim->dualTransform = dualTransform;
    return material;
}

const RpMaterial *RpMatFXMaterialGetUVTransformMatrices(const RpMaterial *material,
                                                        RwMatrix **baseTransform,
                                                        RwMatrix **dualTransform) {
    const MatFXUVAnimData *uvAnim = &MATFXSLOT(material, rpMATFXEFFECTUVTRANSFORM)->uvAnim;

    if (baseTransform != NULL) {
        *baseTransform = uvAnim->baseTransform;
    }
    if (dualTransform != NULL) {
        *dualTransform = uvAnim->dualTransform;
    }
    return material;
}
