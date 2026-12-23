/* RenderWare multi-texturing (part of the material effects plugin, plugin ID 0x120): the engine
 * plugin (plugin ID 0x12C), each platform's material plugin with a material's texture set for the
 * platform and its stream, and the texture set accessors. */
#include "rw/rpmatfx.h"
#include <string.h>

#define rwMEMHINT_MULTITEXTURE (rwMEMHINTDUR_EVENT | rwMEMHINTFLAG_RESIZABLE | rpID_MULTITEXPLUGIN)

/* The bytes after the library version in a texture set's stream */
typedef struct MultiTextureStreamHeader {
    /* 0x0 */ RwUInt8 platformID;
    /* 0x1 */ RwUInt8 numTextures;
    /* 0x2 */ RwUInt8 hasEffect;
    /* 0x3 */ RwUInt8 pad;
} MultiTextureStreamHeader;
CHECK_SIZEOF(MultiTextureStreamHeader, 0x4);

RwModuleInfo _rpMultiTextureModule = {0, 0};
rpMultiTexturePlatform RegEntries[rpMTNUMPLATFORMS]; /* each platform's material plugin */

/* Creates an empty texture set of numTextures textures for a platform (name inferred) */
static inline RpMultiTexture *MultiTextureCreate(rpMultiTexturePlatform *platform,
                                                 RwUInt32 numTextures) {
    RwInt32 size;
    RpMultiTexture *multiTexture;

    size = sizeof(RpMultiTexture) + platform->dataSize;
    multiTexture = RwMalloc(size, rwMEMHINT_MULTITEXTURE);

    if (multiTexture == NULL) {
        RWERRORPLUGIN(rpID_MATFXPLUGIN, (E_RW_NOMEM, size));
        return NULL;
    }
    memset(multiTexture, 0, size);
    multiTexture->platform = platform;
    multiTexture->numTextures = numTextures;
    if (platform->dataSize != 0) {
        multiTexture->platformData = multiTexture + 1;
    }
    return multiTexture;
}

/* Releases a texture set's textures and effect and frees it (name inferred) */
static inline void MultiTextureDestroy(RpMultiTexture *multiTexture) {
    RwUInt32 i;

    for (i = 0; i < multiTexture->numTextures; i++) {
        if (multiTexture->textures[i] != NULL) {
            RwTextureDestroy(multiTexture->textures[i]);
            multiTexture->textures[i] = NULL;
        }
    }
    if (multiTexture->effect != NULL) {
        RpMTEffectDestroy(multiTexture->effect);
        multiTexture->effect = NULL;
    }
    RwFree(multiTexture);
}

static void *MultiTextureOpen(void *instance, RwInt32 offset, RwInt32 size) {
    _rpMultiTextureModule.numInstances++;
    _rpMTEffectOpen();
    return instance;
}

static void *MultiTextureClose(void *instance, RwInt32 offset, RwInt32 size) {
    _rpMTEffectClose();
    _rpMultiTextureModule.numInstances--;
    return instance;
}

static void *MultiTextureConstructor(void *object, RwInt32 offset, RwInt32 size) {
    *RWPLUGINOFFSET(RpMultiTexture *, object, offset) = NULL;
    return object;
}

static void *MultiTextureDestructor(void *object, RwInt32 offset, RwInt32 size) {
    RpMultiTexture *multiTexture = *RWPLUGINOFFSET(RpMultiTexture *, object, offset);

    if (multiTexture != NULL) {
        MultiTextureDestroy(multiTexture);
        *RWPLUGINOFFSET(RpMultiTexture *, object, offset) = NULL;
    }
    return object;
}

static void *MultiTextureCopy(void *dstObject, const void *srcObject, RwInt32 offset,
                              RwInt32 size) {
    const RpMultiTexture *src = *RWPLUGINOFFSET(RpMultiTexture *, srcObject, offset);
    RpMultiTexture *dst;
    RwUInt32 i;

    if (src == NULL) {
        return dstObject;
    }
    dst = MultiTextureCreate(src->platform, src->numTextures);
    if (dst == NULL) {
        return NULL;
    }
    *RWPLUGINOFFSET(RpMultiTexture *, dstObject, offset) = dst;

    for (i = 0; i < src->numTextures; i++) {
        RpMultiTextureSetTexture(dst, i, RpMultiTextureGetTexture(src, i));
        RpMultiTextureSetCoords(dst, i, RpMultiTextureGetCoords(src, i));
    }
    RpMultiTextureSetEffect(dst, RpMultiTextureGetEffect(src));
    return dstObject;
}

static RwInt32 MultiTextureStreamGetSize(const void *object, RwInt32 offset, RwInt32 size) {
    const RpMultiTexture *multiTexture = *RWPLUGINOFFSET(RpMultiTexture *, object, offset);
    RwInt32 streamSize = 0;
    RwUInt32 i;

    if (multiTexture != NULL) {
        /* the library version, the header and the coordinate sets */
        streamSize = multiTexture->numTextures + sizeof(RwInt32) + sizeof(MultiTextureStreamHeader);
        for (i = 0; i < multiTexture->numTextures; i++) {
            streamSize += _rpMatFXStreamSizeTexture(multiTexture->textures[i]);
        }
        if (multiTexture->effect != NULL) {
            streamSize += _rwStringStreamGetSize(multiTexture->effect->name) + rwCHUNKHEADERSIZE;
        }
    }
    return streamSize;
}

static RwStream *MultiTextureStreamWrite(RwStream *stream, RwInt32 length, const void *object,
                                         RwInt32 offset, RwInt32 size) {
    const RpMultiTexture *multiTexture = *RWPLUGINOFFSET(RpMultiTexture *, object, offset);
    RwInt32 version;
    MultiTextureStreamHeader header;
    RwUInt32 i;

    if (multiTexture != NULL) {
        version = RwEngineGetVersion();
        if (RwStreamWriteInt32(stream, &version, sizeof(version)) == NULL) {
            return NULL;
        }

        header.platformID = multiTexture->platform->platformID;
        header.numTextures = multiTexture->numTextures;
        header.hasEffect = multiTexture->effect != NULL;
        header.pad = 0;
        if (RwStreamWrite(stream, &header, sizeof(header)) == NULL) {
            return NULL;
        }

        if (multiTexture->numTextures != 0) {
            if (RwStreamWrite(stream, multiTexture->coords, multiTexture->numTextures) == NULL) {
                return NULL;
            }
            for (i = 0; i < multiTexture->numTextures; i++) {
                _rpMatFXStreamWriteTexture(stream, multiTexture->textures[i]);
            }
        }

        if (multiTexture->effect != NULL) {
            if (_rwStringStreamWrite(multiTexture->effect->name, stream) == NULL) {
                return NULL;
            }
        }
    }
    return stream;
}

static RwStream *MultiTextureStreamRead(RwStream *stream, RwInt32 length, void *object,
                                        RwInt32 offset, RwInt32 size) {
    RpMultiTexture *multiTexture;
    rpMultiTexturePlatform *platform;
    RwInt32 version;
    MultiTextureStreamHeader header;
    RwChar effectName[rpMTEFFECTNAMELENGTH];
    RpMTEffect *effect;
    RwUInt32 i;

    if (RwStreamReadInt32(stream, &version, sizeof(version)) == NULL) {
        return NULL;
    }
    if (RwStreamRead(stream, &header, sizeof(header)) == 0) {
        return NULL;
    }

    platform = &RegEntries[header.platformID];
    multiTexture = MultiTextureCreate(platform, header.numTextures);
    if (multiTexture == NULL) {
        return NULL;
    }

    if (header.numTextures != 0) {
        if (RwStreamRead(stream, multiTexture->coords, multiTexture->numTextures) == 0) {
            MultiTextureDestroy(multiTexture);
            return NULL;
        }
        for (i = 0; i < multiTexture->numTextures; i++) {
            if (_rpMatFXStreamReadTexture(stream, &multiTexture->textures[i]) == NULL) {
                MultiTextureDestroy(multiTexture);
                return NULL;
            }
        }
    }

    if (header.hasEffect & 1) {
        if (_rwStringStreamFindAndRead(effectName, stream) == NULL) {
            MultiTextureDestroy(multiTexture);
            return NULL;
        }

        /* an effect that cannot be found is replaced by a dummy of its name */
        effect = RpMTEffectFind(effectName);
        if (effect == NULL) {
            effect = RpMTEffectCreateDummy();
            if (effect == NULL) {
                MultiTextureDestroy(multiTexture);
                return NULL;
            }
            RpMTEffectSetName(effect, effectName);
        }
        RpMultiTextureSetEffect(multiTexture, effect);
        RpMTEffectDestroy(effect);
    }

    *RWPLUGINOFFSET(RpMultiTexture *, object, offset) = multiTexture;
    return stream;
}

RwBool _rpMultiTexturePluginAttach(void) {
    RwInt32 offset;

    if (!_rpMTEffectSystemInit()) {
        return FALSE;
    }
    memset(RegEntries, 0, sizeof(RegEntries));
    offset = RwEngineRegisterPlugin(sizeof(rpMultiTextureGlobals), rpID_MULTITEXPLUGIN,
                                    MultiTextureOpen, MultiTextureClose);
    _rpMultiTextureModule.globalsOffset = offset;
    if (offset < 0) {
        return FALSE;
    }
    return TRUE;
}

RwBool _rpMaterialRegisterMultiTexturePlugin(RwPlatformID platformID, RwUInt32 pluginID,
                                             RwUInt32 size) {
    rpMultiTexturePlatform *platform;
    RwInt32 offset;

    offset = RpMaterialRegisterPlugin(sizeof(RpMultiTexture *), pluginID, MultiTextureConstructor,
                                      MultiTextureDestructor, MultiTextureCopy);
    if (offset < 0) {
        return FALSE;
    }
    platform = &RegEntries[platformID];
    platform->offset = offset;

    offset = RpMaterialRegisterPluginStream(pluginID, MultiTextureStreamRead,
                                            MultiTextureStreamWrite, MultiTextureStreamGetSize);
    if (offset < 0) {
        return FALSE;
    }
    platform->platformID = platformID;
    platform->pluginID = pluginID;
    platform->dataSize = size;
    return TRUE;
}

/* Sets the effect, which the texture set holds a reference to */
RpMultiTexture *RpMultiTextureSetEffect(RpMultiTexture *multiTexture, RpMTEffect *effect) {
    if (multiTexture->effect != NULL) {
        RpMTEffectDestroy(multiTexture->effect);
    }
    multiTexture->effect = effect;
    if (effect != NULL) {
        RpMTEffectAddRef(multiTexture->effect);
    }
    return multiTexture;
}

RpMTEffect *RpMultiTextureGetEffect(const RpMultiTexture *multiTexture) {
    return multiTexture->effect;
}

/* Sets a texture, which the texture set holds a reference to */
RpMultiTexture *RpMultiTextureSetTexture(RpMultiTexture *multiTexture, RwUInt32 index,
                                         RwTexture *texture) {
    if (multiTexture->textures[index] != NULL) {
        RwTextureDestroy(multiTexture->textures[index]);
    }
    multiTexture->textures[index] = texture;
    if (texture != NULL) {
        texture->refCount++;
    }
    return multiTexture;
}

RwTexture *RpMultiTextureGetTexture(const RpMultiTexture *multiTexture, RwUInt32 index) {
    return multiTexture->textures[index];
}

RpMultiTexture *RpMultiTextureSetCoords(RpMultiTexture *multiTexture, RwUInt32 index,
                                        RwUInt32 texCoordIndex) {
    multiTexture->coords[index] = texCoordIndex;
    return multiTexture;
}

RwUInt32 RpMultiTextureGetCoords(const RpMultiTexture *multiTexture, RwUInt32 index) {
    return multiTexture->coords[index];
}

RpMultiTexture *RpMaterialGetMultiTexture(const RpMaterial *material, RwPlatformID platformID) {
    rpMultiTexturePlatform *platform = &RegEntries[platformID];

    if (platform->pluginID != 0) {
        return *RWPLUGINOFFSET(RpMultiTexture *, material, platform->offset);
    }
    return NULL;
}
