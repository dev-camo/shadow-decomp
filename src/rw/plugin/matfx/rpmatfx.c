/* RenderWare material effects plugin (plugin ID 0x120): the engine plugin (the material data free
 * list and the platform pipelines), the material, atomic and world sector plugin data and their
 * streams, the bumped texture made for a bump map, the plugin attachment, and the effect setters
 * and getters. */
#include "rw/rpmatfx.h"
#include <string.h>

#define rwMEMHINT_MATFX (rwMEMHINTDUR_EVENT | rpID_MATFXPLUGIN)

/* The plugin's globals (inferred) */
typedef struct RwMatFXInfo {
    /* 0x0 */ RwModuleInfo Module;
    /* 0x8 */ RwFreeList *MaterialData; /* of rpMatFXMaterialData */
} RwMatFXInfo;
CHECK_SIZEOF(RwMatFXInfo, 0xC);

RwInt32 MatFXMaterialDataOffset = 0; /* material plugin offset */
RwMatFXInfo MatFXInfo = {{0, 0}, NULL};
static RwInt32 MatFXAtomicDataOffset = 0;      /* atomic plugin offset */
static RwInt32 MatFXWorldSectorDataOffset = 0; /* world sector plugin offset */

/* material data free list entries per block */
static RwInt32 _rpMatFXMaterialDataFreeListBlockSize = 128;
/* material data free list blocks to preallocate */
static RwInt32 _rpMatFXMaterialDataFreeListPreallocBlocks = 1;
static RwFreeList _rpMatFXMaterialDataFreeList;

/* The plugin data of an atomic: whether its material effects are rendered */
typedef struct MatFXAtomicData {
    /* 0x0 */ RwBool enabled;
} MatFXAtomicData;
CHECK_SIZEOF(MatFXAtomicData, 0x4);

/* The plugin data of a world sector: whether its material effects are rendered */
typedef struct MatFXWorldSectorData {
    /* 0x0 */ RwBool enabled;
} MatFXWorldSectorData;
CHECK_SIZEOF(MatFXWorldSectorData, 0x4);

#define MATFXATOMICGETDATA(atomic) RWPLUGINOFFSET(MatFXAtomicData, atomic, MatFXAtomicDataOffset)
#define MATFXWORLDSECTORGETDATA(sector)                                                            \
    RWPLUGINOFFSET(MatFXWorldSectorData, sector, MatFXWorldSectorDataOffset)

/* The data of an effect of a material, or NULL when the material has not got it */
static MatFXEffectUnion *MatFXGetData(RpMaterial *material, RpMatFXMaterialFlags flags) {
    rpMatFXMaterialData *materialData = *MATFXMATERIALGETDATA(material);
    RwUInt8 pass;

    for (pass = 0; pass < rpMATFXNUMSLOTS; pass++) {
        if (materialData->data[pass].flag == flags) {
            return &materialData->data[pass].data;
        }
    }
    return NULL;
}

static const MatFXEffectUnion *MatFXGetConstData(const RpMaterial *material,
                                                 RpMatFXMaterialFlags flags) {
    const rpMatFXMaterialData *materialData = *MATFXMATERIALGETDATA(material);
    RwUInt8 pass;

    for (pass = 0; pass < rpMATFXNUMSLOTS; pass++) {
        if (materialData->data[pass].flag == flags) {
            return &materialData->data[pass].data;
        }
    }
    return NULL;
}

static void *MatFXClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (--MatFXInfo.Module.numInstances == 0) {
        _rpMatFXPipelinesDestroy();
    }
    if (MatFXInfo.MaterialData != NULL) {
        RwFreeListDestroy(MatFXInfo.MaterialData);
        MatFXInfo.MaterialData = NULL;
    }
    return instance;
}

static void *MatFXOpen(void *instance, RwInt32 offset, RwInt32 size) {
    if (MatFXInfo.Module.numInstances == 0) {
        MatFXInfo.MaterialData = RwFreeListCreateAndPreallocateSpace(
            sizeof(rpMatFXMaterialData), _rpMatFXMaterialDataFreeListBlockSize, 4,
            _rpMatFXMaterialDataFreeListPreallocBlocks, &_rpMatFXMaterialDataFreeList,
            rwMEMHINTDUR_GLOBAL | rpID_MATFXPLUGIN);
        if (MatFXInfo.MaterialData == NULL) {
            return NULL;
        }
        if (!_rpMatFXPipelinesCreate()) {
            return NULL;
        }
    }
    MatFXInfo.Module.numInstances++;
    return instance;
}

static void *MatFXMaterialConstructor(void *object, RwInt32 offset, RwInt32 size) {
    *MATFXMATERIALGETDATA(object) = NULL;
    return object;
}

/* Releases the textures of a material's effects and clears them */
static rpMatFXMaterialData *MatFXMaterialDataClean(rpMatFXMaterialData *materialData) {
    RwUInt8 pass;

    for (pass = 0; pass < rpMATFXNUMSLOTS; pass++) {
        switch (materialData->data[pass].flag) {
        case rpMATFXEFFECTBUMPMAP: {
            MatFXBumpMapData *bumpMapData = &materialData->data[pass].data.bumpMap;

            if (bumpMapData->texture != NULL) {
                RwTextureDestroy(bumpMapData->texture);
            }
            if (bumpMapData->bumpTexture != NULL) {
                RwTextureDestroy(bumpMapData->bumpTexture);
            }
            break;
        }
        case rpMATFXEFFECTENVMAP: {
            MatFXEnvMapData *envMapData = &materialData->data[pass].data.envMap;

            if (envMapData->texture != NULL) {
                RwTextureDestroy(envMapData->texture);
            }
            break;
        }
        case rpMATFXEFFECTDUAL: {
            MatFXDualData *dualData = &materialData->data[pass].data.dual;

            if (dualData->texture != NULL) {
                RwTextureDestroy(dualData->texture);
            }
            break;
        }
        case rpMATFXEFFECTUVTRANSFORM: {
            MatFXUVAnimData *uvAnimData = &materialData->data[pass].data.uvAnim;

            uvAnimData->baseTransform = NULL;
            uvAnimData->dualTransform = NULL;
            break;
        }
        }
    }
    memset(materialData, 0, sizeof(rpMatFXMaterialData));
    return materialData;
}

static void *MatFXMaterialDestructor(void *object, RwInt32 offset, RwInt32 size) {
    rpMatFXMaterialData *materialData = *MATFXMATERIALGETDATA(object);

    if (materialData != NULL) {
        MatFXMaterialDataClean(materialData);
        RwFreeListFree(MatFXInfo.MaterialData, materialData);
        *MATFXMATERIALGETDATA(object) = NULL;
    }
    return object;
}

/* A material's effects, made empty when it has none, or NULL when they cannot be allocated */
static rpMatFXMaterialData *MatFXMaterialGetData(RpMaterial *material) {
    rpMatFXMaterialData *materialData = *MATFXMATERIALGETDATA(material);

    if (materialData == NULL) {
        materialData = RwFreeListAlloc(MatFXInfo.MaterialData, rwMEMHINT_MATFX);
        if (materialData == NULL) {
            return NULL;
        }
        memset(materialData, 0, sizeof(rpMatFXMaterialData));
        *MATFXMATERIALGETDATA(material) = materialData;
    }
    return materialData;
}

/* The two materials must have storage for the registered plugin pointer. The source
 * slots must agree with the material effect, since the getters and setters assume they
 * can find each effect. For a bump map, the copy takes a reference to each non-null
 * texture. It does not copy invBumpWidth from the source. */
static void *MatFXMaterialCopy(void *dstObject, const void *srcObject, RwInt32 offset,
                               RwInt32 size) {
    const RpMaterial *srcMaterial;
    const rpMatFXMaterialData *srcMaterialData;
    RpMaterial *dstMaterial;
    rpMatFXMaterialData *dstMaterialData;
    RwUInt8 pass;
    RpMatFXMaterialFlags effect;

    srcMaterial = srcObject;
    dstMaterial = dstObject;
    srcMaterialData = *MATFXMATERIALGETDATA(srcMaterial);

    if (srcMaterialData == NULL) {
        return NULL;
    }
    dstMaterialData = MatFXMaterialGetData(dstMaterial);
    if (dstMaterialData == NULL) {
        return NULL;
    }

    /* Set up the material's effect first. A combined effect such as BUMPENVMAP
     * selects a different effect in each slot. */
    effect = srcMaterialData->flags;
    RpMatFXMaterialSetEffects(dstMaterial, effect);

    for (pass = 0; pass < rpMATFXNUMSLOTS; pass++) {
        effect = srcMaterialData->data[pass].flag;
        switch (effect) {
        case rpMATFXEFFECTBUMPMAP: {
            const MatFXBumpMapData *srcBumpMapData = &srcMaterialData->data[pass].data.bumpMap;
            MatFXBumpMapData *dstBumpMapData = &dstMaterialData->data[pass].data.bumpMap;
            RwFrame *frame = RpMatFXMaterialGetBumpMapFrame(srcMaterial);
            RwReal coef = RpMatFXMaterialGetBumpMapCoefficient(srcMaterial);

            RpMatFXMaterialSetBumpMapFrame(dstMaterial, frame);
            RpMatFXMaterialSetBumpMapCoefficient(dstMaterial, coef);
            dstBumpMapData->texture = srcBumpMapData->texture;
            dstBumpMapData->bumpTexture = srcBumpMapData->bumpTexture;
            if (dstBumpMapData->texture != NULL) {
                dstBumpMapData->texture->refCount++;
            }
            if (dstBumpMapData->bumpTexture != NULL) {
                dstBumpMapData->bumpTexture->refCount++;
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
    RwBool present = texture != NULL;

    if (RwStreamWriteInt32(stream, &present, sizeof(present)) == NULL) {
        return NULL;
    }
    if (present) {
        if (RwTextureStreamWrite(texture, stream) == NULL) {
            return NULL;
        }
    }
    return stream;
}

RwStream *_rpMatFXStreamReadTexture(RwStream *stream, RwTexture **texture) {
    RwBool present;
    RwError err;

    if (RwStreamReadInt32(stream, &present, sizeof(present)) == NULL) {
        return NULL;
    }
    if (present) {
        if (!RwStreamFindChunk(stream, rwID_TEXTURE, NULL, NULL)) {
            return NULL;
        }

        /* a texture that cannot be read is no error, unless reading it reported one other than
         * E_RW_READTEXMASK (the texture read callback returned NULL) */
        RwErrorGet(&err);
        *texture = RwTextureStreamRead(stream);
        if (*texture == NULL) {
            RwErrorGet(&err);
            if (err.errorCode != E_RW_NOERROR && err.errorCode != E_RW_READTEXMASK) {
                RwErrorSet(&err);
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

static RwStream *MatFXMaterialStreamWrite(RwStream *stream, RwInt32 binaryLength,
                                          const void *object, RwInt32 offset, RwInt32 size) {
    const RpMaterial *material = object;
    const rpMatFXMaterialData *materialData = *MATFXMATERIALGETDATA(material);
    RwUInt8 pass;
    RwInt32 temp;

    temp = materialData->flags;
    if (RwStreamWriteInt32(stream, &temp, sizeof(temp)) == NULL) {
        return NULL;
    }

    for (pass = 0; pass < rpMATFXNUMSLOTS; pass++) {
        RpMatFXMaterialFlags effect = materialData->data[pass].flag;

        if (RwStreamWriteInt32(stream, (RwInt32 *)&effect, sizeof(effect)) == NULL) {
            return NULL;
        }

        switch (effect) {
        case rpMATFXEFFECTBUMPMAP: {
            const MatFXBumpMapData *bumpData = &materialData->data[pass].data.bumpMap;
            RwReal coef = -bumpData->coef;

            if (RwStreamWriteReal(stream, &coef, sizeof(coef)) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamWriteTexture(stream, bumpData->texture) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamWriteTexture(stream, bumpData->bumpTexture) == NULL) {
                return NULL;
            }
            break;
        }
        case rpMATFXEFFECTENVMAP: {
            const MatFXEnvMapData *envData = &materialData->data[pass].data.envMap;

            if (RwStreamWriteReal(stream, &envData->coef, sizeof(RwReal)) == NULL) {
                return NULL;
            }
            temp = envData->useFrameBufferAlpha;
            if (RwStreamWriteInt32(stream, &temp, sizeof(temp)) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamWriteTexture(stream, envData->texture) == NULL) {
                return NULL;
            }
            break;
        }
        case rpMATFXEFFECTDUAL: {
            const MatFXDualData *dualData = &materialData->data[pass].data.dual;

            temp = dualData->srcBlendMode;
            if (RwStreamWriteInt32(stream, &temp, sizeof(temp)) == NULL) {
                return NULL;
            }
            temp = dualData->dstBlendMode;
            if (RwStreamWriteInt32(stream, &temp, sizeof(temp)) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamWriteTexture(stream, dualData->texture) == NULL) {
                return NULL;
            }
            break;
        }
        case rpMATFXEFFECTUVTRANSFORM:
            break;
        }
    }
    return stream;
}

static RwStream *MatFXMaterialStreamRead(RwStream *stream, RwInt32 binaryLength, void *object,
                                         RwInt32 offset, RwInt32 size) {
    RpMaterial *material;
    rpMatFXMaterialData *materialData;
    RpMatFXMaterialFlags flags;
    RwUInt8 pass;

    material = object;
    materialData = MatFXMaterialGetData(material);

    if (materialData == NULL) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, (RwInt32 *)&flags, sizeof(flags)) == NULL) {
        return NULL;
    }
    RpMatFXMaterialSetEffects(material, flags);

    for (pass = 0; pass < rpMATFXNUMSLOTS; pass++) {
        RpMatFXMaterialFlags effect;

        if (RwStreamReadInt32(stream, (RwInt32 *)&effect, sizeof(effect)) == NULL) {
            return NULL;
        }

        switch (effect) {
        case rpMATFXEFFECTBUMPMAP: {
            RwReal coef;
            RwTexture *texture = NULL;
            RwTexture *bumpTexture = NULL;
            MatFXBumpMapData *bumpMapData = &materialData->data[pass].data.bumpMap;

            if (RwStreamReadReal(stream, &coef, sizeof(coef)) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamReadTexture(stream, &texture) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamReadTexture(stream, &bumpTexture) == NULL) {
                if (texture != NULL) {
                    RwTextureDestroy(texture);
                }
                return NULL;
            }

            /* without the bumped texture, it is made again from the texture */
            if (texture != NULL) {
                RwRaster *raster;
                RwInt32 nWidth;
                RwReal width;

                bumpMapData->texture = texture;
                bumpMapData->bumpTexture = bumpTexture;
                raster = bumpMapData->texture->raster;
                nWidth = raster->width;
                width = nWidth;
                bumpMapData->invBumpWidth = 1.0f / width;
            } else if (bumpTexture != NULL) {
                RpMatFXMaterialSetBumpMapTexture(material, bumpTexture);
                RwTextureDestroy(bumpTexture);
            } else {
                bumpMapData->texture = NULL;
                bumpMapData->bumpTexture = NULL;
            }
            RpMatFXMaterialSetBumpMapCoefficient(material, coef);
            break;
        }
        case rpMATFXEFFECTENVMAP: {
            RwReal coef;
            RwBool useFrameBufferAlpha;
            RwTexture *texture = NULL;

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
            RwBlendFunction blendFuncs[2]; /* source, destination */
            RwTexture *texture = NULL;

            if (RwStreamReadInt32(stream, (RwInt32 *)blendFuncs, sizeof(blendFuncs)) == NULL) {
                return NULL;
            }
            if (_rpMatFXStreamReadTexture(stream, &texture) == NULL) {
                return NULL;
            }
            if (texture != NULL) {
                RpMatFXMaterialSetDualTexture(material, texture);
                RwTextureDestroy(texture);
            }
            RpMatFXMaterialSetDualBlendModes(material, blendFuncs[0], blendFuncs[1]);
            break;
        }
        case rpMATFXEFFECTUVTRANSFORM:
            break;
        }
    }
    return stream;
}

static RwInt32 MatFXMaterialStreamGetSize(const void *object, RwInt32 offset,
                                          RwInt32 sizeInObject) {
    const RpMaterial *material = object;
    const rpMatFXMaterialData *materialData;
    RwInt32 size;
    RwUInt8 pass;

    materialData = *MATFXMATERIALGETDATA(material);
    if (materialData == NULL || materialData->flags == rpMATFXEFFECTNULL) {
        return 0;
    }

    size = sizeof(RwInt32);
    for (pass = 0; pass < rpMATFXNUMSLOTS; pass++) {
        RpMatFXMaterialFlags effect = materialData->data[pass].flag;

        size += sizeof(RwInt32);
        switch (effect) {
        case rpMATFXEFFECTBUMPMAP:
            size += sizeof(RwReal);
            size += _rpMatFXStreamSizeTexture(materialData->data[pass].data.bumpMap.texture);
            size += _rpMatFXStreamSizeTexture(materialData->data[pass].data.bumpMap.bumpTexture);
            break;
        case rpMATFXEFFECTENVMAP:
            size += sizeof(RwReal) + sizeof(RwBool);
            size += _rpMatFXStreamSizeTexture(materialData->data[pass].data.envMap.texture);
            break;
        case rpMATFXEFFECTDUAL:
            size += sizeof(RwInt32) + sizeof(RwInt32);
            size += _rpMatFXStreamSizeTexture(materialData->data[pass].data.dual.texture);
            break;
        case rpMATFXEFFECTUVTRANSFORM:
            break;
        }
    }
    return size;
}

static void *MatFXAtomicConstructor(void *object, RwInt32 offset, RwInt32 size) {
    MatFXAtomicData *atomicData = MATFXATOMICGETDATA(object);

    atomicData->enabled = FALSE;
    return object;
}

static void *MatFXAtomicDestructor(void *object, RwInt32 offset, RwInt32 size) {
    MatFXAtomicData *atomicData = MATFXATOMICGETDATA(object);

    atomicData->enabled = FALSE;
    return object;
}

static void *MatFXAtomicCopy(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size) {
    const RpAtomic *srcAtomic = srcObject;
    const MatFXAtomicData *srcAtomicData = MATFXATOMICGETDATA(srcAtomic);
    RpAtomic *dstAtomic = dstObject;
    MatFXAtomicData *dstAtomicData = MATFXATOMICGETDATA(dstAtomic);

    if (srcAtomicData->enabled) {
        dstAtomicData->enabled = TRUE;
    }
    return dstObject;
}

static RwStream *MatFXAtomicStreamWrite(RwStream *stream, RwInt32 binaryLength, const void *object,
                                        RwInt32 offset, RwInt32 size) {
    const MatFXAtomicData *atomicData = MATFXATOMICGETDATA(object);
    RwStream *streamOut;
    RwBool temp = atomicData->enabled;

    streamOut = RwStreamWriteInt32(stream, &temp, sizeof(temp));
    return streamOut;
}

static RwStream *MatFXAtomicStreamRead(RwStream *stream, RwInt32 binaryLength, void *object,
                                       RwInt32 offset, RwInt32 size) {
    RpAtomic *atomic = object;
    RwBool enabled;

    if (RwStreamReadInt32(stream, &enabled, sizeof(enabled)) == NULL) {
        return NULL;
    }
    if (enabled) {
        RpMatFXAtomicEnableEffects(atomic);
    }
    return stream;
}

static RwInt32 MatFXAtomicStreamGetSize(const void *object, RwInt32 offset, RwInt32 size) {
    const MatFXAtomicData *atomicData = MATFXATOMICGETDATA(object);

    return atomicData->enabled == FALSE ? 0 : sizeof(RwBool);
}

static void *MatFXWorldSectorConstructor(void *object, RwInt32 offset, RwInt32 size) {
    MatFXWorldSectorData *worldSectorData = MATFXWORLDSECTORGETDATA(object);

    worldSectorData->enabled = FALSE;
    return object;
}

static void *MatFXWorldSectorDestructor(void *object, RwInt32 offset, RwInt32 size) {
    MatFXWorldSectorData *worldSectorData = MATFXWORLDSECTORGETDATA(object);

    worldSectorData->enabled = FALSE;
    return object;
}

static void *MatFXWorldSectorCopy(void *dstObject, const void *srcObject, RwInt32 offset,
                                  RwInt32 size) {
    const RpWorldSector *srcWorldSector = srcObject;
    const MatFXWorldSectorData *srcWorldSectorData = MATFXWORLDSECTORGETDATA(srcWorldSector);
    RpWorldSector *dstWorldSector = dstObject;
    MatFXWorldSectorData *dstWorldSectorData = MATFXWORLDSECTORGETDATA(dstWorldSector);

    if (srcWorldSectorData->enabled) {
        dstWorldSectorData->enabled = TRUE;
    }
    return dstObject;
}

static RwStream *MatFXWorldSectorStreamWrite(RwStream *stream, RwInt32 binaryLength,
                                             const void *object, RwInt32 offset, RwInt32 size) {
    RwStream *streamOut;
    RwBool temp;
    const MatFXWorldSectorData *sectorData = MATFXWORLDSECTORGETDATA(object);

    temp = sectorData->enabled;
    streamOut = RwStreamWriteInt32(stream, &temp, sizeof(temp));
    return streamOut;
}

static RwStream *MatFXWorldSectorStreamRead(RwStream *stream, RwInt32 binaryLength, void *object,
                                            RwInt32 offset, RwInt32 size) {
    RpWorldSector *worldSector = object;
    RwBool enabled;

    if (RwStreamReadInt32(stream, &enabled, sizeof(enabled)) == NULL) {
        return NULL;
    }
    if (enabled) {
        RpMatFXWorldSectorEnableEffects(worldSector);
    }
    return stream;
}

static RwInt32 MatFXWorldSectorStreamGetSize(const void *object, RwInt32 offset, RwInt32 size) {
    const MatFXWorldSectorData *sectorData = MATFXWORLDSECTORGETDATA(object);

    return sectorData->enabled == FALSE ? 0 : sizeof(RwBool);
}

/* Writes the name of the bumped texture made from a base texture (or none) and a bump map texture:
 * the characters of the two textures' names interleaved, up to 30 of them */
static void GenBumpedTextureName(RwChar *bumpedTexName, const RwTexture *baseTexture,
                                 const RwTexture *maskTexture) {
    RwInt32 i = 0;
    RwInt32 j;
    const RwChar *oldName[2];
    RwChar *newPtr = bumpedTexName;

    if (baseTexture != NULL) {
        oldName[0] = baseTexture->name;
        oldName[1] = maskTexture->name;
    } else {
        oldName[0] = oldName[1] = maskTexture->name;
    }
    while (i < rwTEXTUREBASENAMELENGTH - 2 && (*oldName[0] != '\0' || *oldName[1] != '\0')) {
        for (j = 0; j < 2; j++) {
            if (*oldName[j] != '\0') {
                *newPtr++ = *oldName[j]++;
                i++;
            }
        }
    }
    *newPtr = '\0';
}

/* Makes the texture rendered for a bump map: the base texture (white without one) with the bump
 * map's brightness, resampled to the base texture's size, as its alpha. It takes the base
 * texture's filtering and addressing and both textures' names. */
RwTexture *_rpMatFXTextureMaskCreate(const RwTexture *baseTexture, const RwTexture *maskTexture) {
    RwRaster *baseRaster;
    RwRaster *maskRaster;
    RwRaster *newRaster;
    RwInt32 maskX;
    RwInt32 maskY;
    RwInt32 baseX;
    RwInt32 baseY;
    RwImage *maskImage;
    RwImage *baseImage;
    RwTexture *result;
    RwTextureFilterMode filterMode;
    RwTextureAddressMode addrsMode;
    RwInt32 x;
    RwInt32 y;
    RwImage *resampleImage;
    RwInt32 rasterWidth;
    RwInt32 rasterHeight;
    RwInt32 rasterDepth;
    RwInt32 rasterFlags;
    RwInt32 rasterBaseFlags;

    maskRaster = maskTexture->raster;
    baseRaster = NULL;
    maskX = maskRaster->width;
    maskY = maskRaster->height;
    maskImage = RwImageCreate(maskX, maskY, 32);
    RwImageAllocatePixels(maskImage);
    RwImageSetFromRaster(maskImage, maskRaster);

    if (baseTexture != NULL) {
        baseRaster = baseTexture->raster;
        baseX = baseRaster->width;
        baseY = baseRaster->height;
        baseImage = RwImageCreate(baseX, baseY, 32);
        RwImageAllocatePixels(baseImage);
        RwImageSetFromRaster(baseImage, baseRaster);
    } else {
        baseX = maskRaster->width;
        baseY = maskRaster->height;
        baseImage = RwImageCreate(baseX, baseY, 32);
        RwImageAllocatePixels(baseImage);
        for (y = 0; y < baseY; y++) {
            for (x = 0; x < baseX; x++) {
                *(RwUInt32 *)(baseImage->cpPixels + baseImage->stride * y + (x << 2)) = 0xFFFFFFFF;
            }
        }
    }

    if (baseX != maskX || baseY != maskY) {
        resampleImage = RwImageCreate(baseX, baseY, 32);
        RwImageAllocatePixels(resampleImage);
        RwImageResample(resampleImage, maskImage);
        RwImageDestroy(maskImage);
        maskImage = resampleImage;
    }
    RwImageMakeMask(maskImage);
    RwImageApplyMask(baseImage, maskImage);

    RwImageFindRasterFormat(baseImage, rwRASTERTYPETEXTURE, &rasterWidth, &rasterHeight,
                            &rasterDepth, &rasterFlags);
    rasterBaseFlags =
        baseTexture != NULL ? RwRasterGetFormat(baseRaster) : RwRasterGetFormat(maskRaster);
    if (rasterBaseFlags & rwRASTERFORMATMIPMAP) {
        rasterFlags |= rwRASTERFORMATMIPMAP | rwRASTERFORMATAUTOMIPMAP;
    }
    newRaster = RwRasterCreate(rasterWidth, rasterHeight, rasterDepth, rasterFlags);
    RwRasterSetFromImage(newRaster, baseImage);
    result = RwTextureCreate(newRaster);

    if (baseTexture != NULL) {
        filterMode = RwTextureGetFilterMode(baseTexture);
        addrsMode = RwTextureGetAddressing(baseTexture);
    } else {
        filterMode = RwTextureGetFilterMode(maskTexture);
        addrsMode = RwTextureGetAddressing(maskTexture);
    }
    RwTextureSetAddressing(result, addrsMode);
    RwTextureSetFilterMode(result, filterMode);

    RwImageDestroy(baseImage);
    RwImageDestroy(maskImage);

    /* the name buffer's initializer runs after the images are destroyed, so it is declared in this
     * block */
    {
        RwChar newName[rwTEXTUREBASENAMELENGTH] = {0};

        GenBumpedTextureName(newName, baseTexture, maskTexture);
        RwTextureSetName(result, newName);
    }
    return result;
}

RwBool RpMatFXPluginAttach(void) {
    RwInt32 offset;

    offset = RwEngineRegisterPlugin(0, rpID_MATFXPLUGIN, MatFXOpen, MatFXClose);
    if (offset < 0) {
        return FALSE;
    }

    MatFXMaterialDataOffset = RpMaterialRegisterPlugin(sizeof(rpMatFXMaterialData *),
                                                       rpID_MATFXPLUGIN, MatFXMaterialConstructor,
                                                       MatFXMaterialDestructor, MatFXMaterialCopy);
    if (MatFXMaterialDataOffset < 0) {
        return FALSE;
    }
    offset = RpMaterialRegisterPluginStream(rpID_MATFXPLUGIN, MatFXMaterialStreamRead,
                                            MatFXMaterialStreamWrite, MatFXMaterialStreamGetSize);
    if (offset < 0) {
        return FALSE;
    }

    MatFXAtomicDataOffset =
        RpAtomicRegisterPlugin(sizeof(RwBool), rpID_MATFXPLUGIN, MatFXAtomicConstructor,
                               MatFXAtomicDestructor, MatFXAtomicCopy);
    if (MatFXAtomicDataOffset < 0) {
        return FALSE;
    }
    offset = RpAtomicRegisterPluginStream(rpID_MATFXPLUGIN, MatFXAtomicStreamRead,
                                          MatFXAtomicStreamWrite, MatFXAtomicStreamGetSize);
    if (offset < 0) {
        return FALSE;
    }

    MatFXWorldSectorDataOffset =
        RpWorldSectorRegisterPlugin(sizeof(RwBool), rpID_MATFXPLUGIN, MatFXWorldSectorConstructor,
                                    MatFXWorldSectorDestructor, MatFXWorldSectorCopy);
    if (MatFXWorldSectorDataOffset < 0) {
        return FALSE;
    }
    offset = RpWorldSectorRegisterPluginStream(rpID_MATFXPLUGIN, MatFXWorldSectorStreamRead,
                                               MatFXWorldSectorStreamWrite,
                                               MatFXWorldSectorStreamGetSize);
    if (offset < 0) {
        return FALSE;
    }

    return _rpMultiTexturePlatformPluginsAttach() != FALSE;
}

RpAtomic *RpMatFXAtomicEnableEffects(RpAtomic *atomic) {
    MatFXAtomicData *atomicData = MATFXATOMICGETDATA(atomic);

    if (!atomicData->enabled) {
        if (_rpMatFXPipelineAtomicSetup(atomic) == NULL) {
            return NULL;
        }
        atomicData->enabled = TRUE;
    }
    return atomic;
}

RwBool RpMatFXAtomicQueryEffects(RpAtomic *atomic) {
    const MatFXAtomicData *atomicData = MATFXATOMICGETDATA(atomic);

    return atomicData->enabled;
}

RpWorldSector *RpMatFXWorldSectorEnableEffects(RpWorldSector *worldSector) {
    MatFXWorldSectorData *worldSectorData = MATFXWORLDSECTORGETDATA(worldSector);

    if (!worldSectorData->enabled) {
        if (_rpMatFXPipelineWorldSectorSetup(worldSector) == NULL) {
            return NULL;
        }
        worldSectorData->enabled = TRUE;
    }
    return worldSector;
}

/* Sets the effects, clearing the slots when they change; a dual pass blends by source alpha */
RpMaterial *RpMatFXMaterialSetEffects(RpMaterial *material, RpMatFXMaterialFlags flags) {
    rpMatFXMaterialData *materialData = MatFXMaterialGetData(material);

    if (materialData == NULL) {
        return NULL;
    }
    if (flags == rpMATFXEFFECTNULL ||
        (materialData->flags != rpMATFXEFFECTNULL && materialData->flags != flags)) {
        MatFXMaterialDataClean(materialData);
    }

    materialData->flags = flags;
    switch (materialData->flags) {
    case rpMATFXEFFECTNULL:
        break;
    case rpMATFXEFFECTBUMPMAP:
        materialData->data[0].flag = rpMATFXEFFECTBUMPMAP;
        break;
    case rpMATFXEFFECTENVMAP:
        materialData->data[0].flag = rpMATFXEFFECTENVMAP;
        break;
    case rpMATFXEFFECTBUMPENVMAP:
        materialData->data[0].flag = rpMATFXEFFECTBUMPMAP;
        materialData->data[1].flag = rpMATFXEFFECTENVMAP;
        break;
    case rpMATFXEFFECTDUAL:
        materialData->data[0].flag = rpMATFXEFFECTDUAL;
        RpMatFXMaterialSetDualBlendModes(material, rwBLENDSRCALPHA, rwBLENDINVSRCALPHA);
        break;
    case rpMATFXEFFECTUVTRANSFORM:
        materialData->data[0].flag = rpMATFXEFFECTUVTRANSFORM;
        break;
    case rpMATFXEFFECTDUALUVTRANSFORM:
        materialData->data[0].flag = rpMATFXEFFECTUVTRANSFORM;
        materialData->data[1].flag = rpMATFXEFFECTDUAL;
        RpMatFXMaterialSetDualBlendModes(material, rwBLENDSRCALPHA, rwBLENDINVSRCALPHA);
        break;
    }
    return material;
}

RpMatFXMaterialFlags RpMatFXMaterialGetEffects(const RpMaterial *material) {
    const rpMatFXMaterialData *materialData = *MATFXMATERIALGETDATA(material);

    if (materialData == NULL) {
        return rpMATFXEFFECTNULL;
    }
    return materialData->flags;
}

/* Sets the bump map texture, and the bumped texture made from it and the material's texture,
 * which is shared through the current texture dictionary */
RpMaterial *RpMatFXMaterialSetBumpMapTexture(RpMaterial *material, RwTexture *bumpTexture) {
    MatFXBumpMapData *bumpMapData = &MatFXGetData(material, rpMATFXEFFECTBUMPMAP)->bumpMap;

    if (bumpMapData->bumpTexture != NULL) {
        RwTextureDestroy(bumpMapData->bumpTexture);
        bumpMapData->bumpTexture = NULL;
    }
    if (bumpMapData->texture != NULL) {
        RwTextureDestroy(bumpMapData->texture);
        bumpMapData->texture = NULL;
        bumpMapData->invBumpWidth = 0.0f;
    }

    if (bumpTexture != NULL) {
        RwBool dummyTextures;
        RwRaster *bumpRaster;
        RwTexture *baseTexture;
        RwRaster *baseRaster;

        bumpMapData->bumpTexture = bumpTexture;
        bumpMapData->bumpTexture->refCount++;

        baseTexture = material->texture;
        bumpRaster = bumpTexture->raster;
        dummyTextures = bumpRaster->width == 0;
        if (!dummyTextures && baseTexture != NULL) {
            baseRaster = baseTexture->raster;
            dummyTextures = baseRaster->width == 0;
        }
        if (!dummyTextures) {
            RwChar bumpedName[rwTEXTUREBASENAMELENGTH] = {0};
            RwTexDictionary *dict;
            RwRaster *bumpedRaster;

            GenBumpedTextureName(bumpedName, baseTexture, bumpTexture);

            dict = RwTexDictionaryGetCurrent();
            bumpMapData->texture = NULL;
            if (dict != NULL) {
                bumpMapData->texture = RwTexDictionaryFindNamedTexture(dict, bumpedName);
            }
            if (bumpMapData->texture == NULL) {
                bumpMapData->texture = _rpMatFXSetupBumpMapTexture(baseTexture, bumpTexture);
                if (bumpMapData->texture == NULL) {
                    return NULL;
                }
                if (dict != NULL) {
                    RwTexDictionaryAddTexture(dict, bumpMapData->texture);
                }
            } else {
                bumpMapData->texture->refCount++;
            }
            bumpedRaster = bumpMapData->texture->raster;
            bumpMapData->invBumpWidth = 1.0f / bumpedRaster->width;
        }
    } else {
        /* the material must have a texture here: a NULL one is dereferenced, as in the original */
        RwTexture *baseTexture = material->texture;
        RwRaster *raster = baseTexture->raster;

        bumpMapData->invBumpWidth = 1.0f / raster->width;
    }
    return material;
}

RpMaterial *RpMatFXMaterialSetBumpMapFrame(RpMaterial *material, RwFrame *frame) {
    MatFXBumpMapData *bumpMapData = &MatFXGetData(material, rpMATFXEFFECTBUMPMAP)->bumpMap;

    bumpMapData->frame = frame;
    return material;
}

RpMaterial *RpMatFXMaterialSetBumpMapCoefficient(RpMaterial *material, RwReal coef) {
    MatFXBumpMapData *bumpMapData = &MatFXGetData(material, rpMATFXEFFECTBUMPMAP)->bumpMap;

    bumpMapData->coef = -coef;
    return material;
}

RwTexture *RpMatFXMaterialGetBumpMapTexture(const RpMaterial *material) {
    const MatFXBumpMapData *bumpMapData =
        &MatFXGetConstData(material, rpMATFXEFFECTBUMPMAP)->bumpMap;

    return bumpMapData->bumpTexture;
}

RwFrame *RpMatFXMaterialGetBumpMapFrame(const RpMaterial *material) {
    const MatFXBumpMapData *bumpMapData =
        &MatFXGetConstData(material, rpMATFXEFFECTBUMPMAP)->bumpMap;

    return bumpMapData->frame;
}

RwReal RpMatFXMaterialGetBumpMapCoefficient(const RpMaterial *material) {
    const MatFXBumpMapData *bumpMapData =
        &MatFXGetConstData(material, rpMATFXEFFECTBUMPMAP)->bumpMap;

    return -bumpMapData->coef;
}

RpMaterial *RpMatFXMaterialSetEnvMapTexture(RpMaterial *material, RwTexture *texture) {
    MatFXEnvMapData *envMapData = &MatFXGetData(material, rpMATFXEFFECTENVMAP)->envMap;

    texture->refCount++;
    if (envMapData->texture != NULL) {
        RwTextureDestroy(envMapData->texture);
        envMapData->texture = NULL;
    }
    envMapData->texture = texture;
    return material;
}

RpMaterial *RpMatFXMaterialSetEnvMapFrame(RpMaterial *material, RwFrame *frame) {
    MatFXEnvMapData *envMapData = &MatFXGetData(material, rpMATFXEFFECTENVMAP)->envMap;

    envMapData->frame = frame;
    return material;
}

RpMaterial *RpMatFXMaterialSetEnvMapFrameBufferAlpha(RpMaterial *material,
                                                     RwBool useFrameBufferAlpha) {
    MatFXEnvMapData *envMapData = &MatFXGetData(material, rpMATFXEFFECTENVMAP)->envMap;

    envMapData->useFrameBufferAlpha = useFrameBufferAlpha;
    return material;
}

RpMaterial *RpMatFXMaterialSetEnvMapCoefficient(RpMaterial *material, RwReal coef) {
    MatFXEnvMapData *envMapData = &MatFXGetData(material, rpMATFXEFFECTENVMAP)->envMap;

    envMapData->coef = coef;
    return material;
}

RwTexture *RpMatFXMaterialGetEnvMapTexture(const RpMaterial *material) {
    const MatFXEnvMapData *envMapData = &MatFXGetConstData(material, rpMATFXEFFECTENVMAP)->envMap;

    return envMapData->texture;
}

RwFrame *RpMatFXMaterialGetEnvMapFrame(const RpMaterial *material) {
    const MatFXEnvMapData *envMapData = &MatFXGetConstData(material, rpMATFXEFFECTENVMAP)->envMap;

    return envMapData->frame;
}

RwBool RpMatFXMaterialGetEnvMapFrameBufferAlpha(const RpMaterial *material) {
    const MatFXEnvMapData *envMapData = &MatFXGetConstData(material, rpMATFXEFFECTENVMAP)->envMap;

    return envMapData->useFrameBufferAlpha;
}

RwReal RpMatFXMaterialGetEnvMapCoefficient(const RpMaterial *material) {
    const MatFXEnvMapData *envMapData = &MatFXGetConstData(material, rpMATFXEFFECTENVMAP)->envMap;

    return envMapData->coef;
}

RpMaterial *RpMatFXMaterialSetDualTexture(RpMaterial *material, RwTexture *texture) {
    MatFXDualData *dualData = &MatFXGetData(material, rpMATFXEFFECTDUAL)->dual;

    texture->refCount++;
    if (dualData->texture != NULL) {
        RwTextureDestroy(dualData->texture);
        dualData->texture = NULL;
    }
    dualData->texture = texture;
    _rpMatFXSetupDualRenderState(dualData, rwRENDERSTATETEXTUREADDRESS);
    _rpMatFXSetupDualRenderState(dualData, rwRENDERSTATETEXTURERASTER);
    return material;
}

RpMaterial *RpMatFXMaterialSetDualBlendModes(RpMaterial *material, RwBlendFunction srcBlendMode,
                                             RwBlendFunction dstBlendMode) {
    MatFXDualData *dualData = &MatFXGetData(material, rpMATFXEFFECTDUAL)->dual;

    dualData->srcBlendMode = srcBlendMode;
    dualData->dstBlendMode = dstBlendMode;
    _rpMatFXSetupDualRenderState(dualData, rwRENDERSTATESRCBLEND);
    _rpMatFXSetupDualRenderState(dualData, rwRENDERSTATEDESTBLEND);
    return material;
}

RwTexture *RpMatFXMaterialGetDualTexture(const RpMaterial *material) {
    const MatFXDualData *dualData = &MatFXGetConstData(material, rpMATFXEFFECTDUAL)->dual;

    return dualData->texture;
}

const RpMaterial *RpMatFXMaterialGetDualBlendModes(const RpMaterial *material,
                                                   RwBlendFunction *srcBlendMode,
                                                   RwBlendFunction *dstBlendMode) {
    const MatFXDualData *dualData = &MatFXGetConstData(material, rpMATFXEFFECTDUAL)->dual;

    *srcBlendMode = dualData->srcBlendMode;
    *dstBlendMode = dualData->dstBlendMode;
    return material;
}

RpMaterial *RpMatFXMaterialSetUVTransformMatrices(RpMaterial *material, RwMatrix *baseTransform,
                                                  RwMatrix *dualTransform) {
    MatFXUVAnimData *uvAnimData = &MatFXGetData(material, rpMATFXEFFECTUVTRANSFORM)->uvAnim;

    uvAnimData->baseTransform = baseTransform;
    uvAnimData->dualTransform = dualTransform;
    return material;
}

const RpMaterial *RpMatFXMaterialGetUVTransformMatrices(const RpMaterial *material,
                                                        RwMatrix **baseTransform,
                                                        RwMatrix **dualTransform) {
    const MatFXUVAnimData *uvAnimData =
        &MatFXGetConstData(material, rpMATFXEFFECTUVTRANSFORM)->uvAnim;

    if (baseTransform != NULL) {
        *baseTransform = uvAnimData->baseTransform;
    }
    if (dualTransform != NULL) {
        *dualTransform = uvAnimData->dualTransform;
    }
    return material;
}
