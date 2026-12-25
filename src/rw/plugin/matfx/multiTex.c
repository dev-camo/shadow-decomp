/* RenderWare multi-texturing (part of the material effects plugin, plugin ID 0x120): the engine
 * plugin (plugin ID 0x12C), each platform's material plugin with a material's texture set for the
 * platform and its stream, and the texture set accessors. */
#include "rw/rpmatfx.h"
#include <string.h>

#define rwMEMHINT_MULTITEXTURE (rwMEMHINTDUR_EVENT | rwMEMHINTFLAG_RESIZABLE | rpID_MULTITEXPLUGIN)

/* The bytes after the library version in a texture set's stream */
typedef struct _MultiTextureStreamHdr {
    /* 0x0 */ RwUInt8 platformID;
    /* 0x1 */ RwUInt8 numTextures;
    /* 0x2 */ RwUInt8 flags;
    /* 0x3 */ RwUInt8 pad;
} _MultiTextureStreamHdr;
CHECK_SIZEOF(_MultiTextureStreamHdr, 0x4);

/* The plugin data of a material: its texture set for the platform, or NULL */
typedef struct _MultiTextureExt {
    /* 0x0 */ RpMultiTexture *multiTexture;
} _MultiTextureExt;
CHECK_SIZEOF(_MultiTextureExt, 0x4);

RwModuleInfo _rpMultiTextureModule = {0, 0};
rpMultiTextureRegEntry RegEntries[rpMTNUMPLATFORMS]; /* each platform's material plugin */

static void *MultiTextureOpen(void *object, RwInt32 offset, RwInt32 size) {
    _rpMultiTextureModule.numInstances++;
    _rpMTEffectOpen();
    return object;
}

static void *MultiTextureClose(void *object, RwInt32 offset, RwInt32 size) {
    _rpMTEffectClose();
    _rpMultiTextureModule.numInstances--;
    return object;
}

/* Creates an empty texture set of numTextures textures for a platform */
static RpMultiTexture *MultiTextureCreate(rpMultiTextureRegEntry *regEntry, RwUInt32 numTextures) {
    RwUInt32 size;
    RpMultiTexture *multiTexture;

    size = sizeof(RpMultiTexture) + regEntry->extensionSize;
    multiTexture = RwMalloc(size, rwMEMHINT_MULTITEXTURE);

    if (multiTexture == NULL) {
        RWERRORPLUGIN(rpID_MATFXPLUGIN, (E_RW_NOMEM, size));
        return NULL;
    }
    memset(multiTexture, 0, size);
    multiTexture->regEntry = regEntry;
    multiTexture->numTextures = numTextures;
    if (regEntry->extensionSize != 0) {
        multiTexture->extension = multiTexture + 1;
    }
    return multiTexture;
}

/* Releases a texture set's textures and effect and frees it */
static void MultiTextureDestroy(RpMultiTexture *multiTexture) {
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

static void *MultiTextureConstructor(void *object, RwInt32 offset, RwInt32 size) {
    _MultiTextureExt *ext = RWPLUGINOFFSET(_MultiTextureExt, object, offset);

    ext->multiTexture = NULL;
    return object;
}

static void *MultiTextureDestructor(void *object, RwInt32 offset, RwInt32 size) {
    _MultiTextureExt *ext = RWPLUGINOFFSET(_MultiTextureExt, object, offset);

    if (ext->multiTexture != NULL) {
        MultiTextureDestroy(ext->multiTexture);
        ext->multiTexture = NULL;
    }
    return object;
}

static void *MultiTextureCopy(void *dstObject, const void *srcObject, RwInt32 offset,
                              RwInt32 size) {
    const RpMultiTexture *srcMT = RWPLUGINOFFSET(_MultiTextureExt, srcObject, offset)->multiTexture;
    RpMultiTexture *dstMT;
    RwUInt32 i;

    if (srcMT == NULL) {
        return dstObject;
    }
    dstMT = MultiTextureCreate(srcMT->regEntry, srcMT->numTextures);
    if (dstMT == NULL) {
        return NULL;
    }
    RWPLUGINOFFSET(_MultiTextureExt, dstObject, offset)->multiTexture = dstMT;

    for (i = 0; i < srcMT->numTextures; i++) {
        RpMultiTextureSetTexture(dstMT, i, RpMultiTextureGetTexture(srcMT, i));
        RpMultiTextureSetCoords(dstMT, i, RpMultiTextureGetCoords(srcMT, i));
    }
    RpMultiTextureSetEffect(dstMT, RpMultiTextureGetEffect(srcMT));
    return dstObject;
}

static RwInt32 MultiTextureStreamGetSize(const void *object, RwInt32 offset, RwInt32 sizeInObject) {
    const RpMultiTexture *multiTexture =
        RWPLUGINOFFSET(_MultiTextureExt, object, offset)->multiTexture;
    RwUInt32 size = 0;
    RwUInt32 i;

    if (multiTexture != NULL) {
        /* the library version, the header and the coordinate sets */
        size = multiTexture->numTextures + sizeof(RwInt32) + sizeof(_MultiTextureStreamHdr);
        for (i = 0; i < multiTexture->numTextures; i++) {
            size += _rpMatFXStreamSizeTexture(multiTexture->textures[i]);
        }
        if (multiTexture->effect != NULL) {
            size += _rwStringStreamGetSize(multiTexture->effect->name) + rwCHUNKHEADERSIZE;
        }
    }
    return size;
}

static RwStream *MultiTextureStreamWrite(RwStream *stream, RwInt32 length, const void *object,
                                         RwInt32 offset, RwInt32 size) {
    const RpMultiTexture *multiTexture =
        RWPLUGINOFFSET(_MultiTextureExt, object, offset)->multiTexture;
    RwUInt32 version;
    _MultiTextureStreamHdr header;
    RwUInt32 i;

    if (multiTexture != NULL) {
        version = RwEngineGetVersion();
        if (RwStreamWriteInt32(stream, (RwInt32 *)&version, sizeof(version)) == NULL) {
            return NULL;
        }

        header.platformID = multiTexture->regEntry->platformID;
        header.numTextures = multiTexture->numTextures;
        header.flags = multiTexture->effect != NULL;
        header.pad = 0;
        if (RwStreamWrite(stream, &header, sizeof(header)) == NULL) {
            return NULL;
        }

        if (multiTexture->numTextures != 0) {
            if (RwStreamWrite(stream, multiTexture->coordMap, multiTexture->numTextures) == NULL) {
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
    RwUInt32 version;
    _MultiTextureStreamHdr header;
    rpMultiTextureRegEntry *regEntry;
    RpMultiTexture *multiTexture;
    RwUInt32 i;
    RwChar name[rpMTEFFECTNAMELENGTH];
    RpMTEffect *effect;

    if (RwStreamReadInt32(stream, (RwInt32 *)&version, sizeof(version)) == NULL) {
        return NULL;
    }
    if (RwStreamRead(stream, &header, sizeof(header)) == 0) {
        return NULL;
    }

    regEntry = &RegEntries[header.platformID];
    multiTexture = MultiTextureCreate(regEntry, header.numTextures);
    if (multiTexture == NULL) {
        return NULL;
    }

    if (header.numTextures != 0) {
        if (RwStreamRead(stream, multiTexture->coordMap, multiTexture->numTextures) == 0) {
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

    if (header.flags & 1) {
        if (_rwStringStreamFindAndRead(name, stream) == NULL) {
            MultiTextureDestroy(multiTexture);
            return NULL;
        }

        /* an effect that cannot be found is replaced by a dummy of its name */
        effect = RpMTEffectFind(name);
        if (effect == NULL) {
            effect = RpMTEffectCreateDummy();
            if (effect == NULL) {
                MultiTextureDestroy(multiTexture);
                return NULL;
            }
            RpMTEffectSetName(effect, name);
        }
        RpMultiTextureSetEffect(multiTexture, effect);
        RpMTEffectDestroy(effect);
    }

    RWPLUGINOFFSET(_MultiTextureExt, object, offset)->multiTexture = multiTexture;
    return stream;
}

RwBool _rpMultiTexturePluginAttach(void) {
    if (!_rpMTEffectSystemInit()) {
        return FALSE;
    }
    memset(RegEntries, 0, sizeof(RegEntries));
    _rpMultiTextureModule.globalsOffset = RwEngineRegisterPlugin(
        sizeof(rpMultiTextureGlobals), rpID_MULTITEXPLUGIN, MultiTextureOpen, MultiTextureClose);
    if (_rpMultiTextureModule.globalsOffset < 0) {
        return FALSE;
    }
    return TRUE;
}

RwBool _rpMaterialRegisterMultiTexturePlugin(RwPlatformID platformID, RwUInt32 pluginID,
                                             RwUInt32 extensionSize) {
    RwInt32 offset;
    rpMultiTextureRegEntry *regEntry;

    offset = RpMaterialRegisterPlugin(sizeof(RpMultiTexture *), pluginID, MultiTextureConstructor,
                                      MultiTextureDestructor, MultiTextureCopy);
    if (offset < 0) {
        return FALSE;
    }
    regEntry = &RegEntries[platformID];
    regEntry->materialOffset = offset;

    offset = RpMaterialRegisterPluginStream(pluginID, MultiTextureStreamRead,
                                            MultiTextureStreamWrite, MultiTextureStreamGetSize);
    if (offset < 0) {
        return FALSE;
    }
    regEntry->platformID = platformID;
    regEntry->pluginID = pluginID;
    regEntry->extensionSize = extensionSize;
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
    multiTexture->coordMap[index] = texCoordIndex;
    return multiTexture;
}

RwUInt32 RpMultiTextureGetCoords(const RpMultiTexture *multiTexture, RwUInt32 index) {
    return multiTexture->coordMap[index];
}

RpMultiTexture *RpMaterialGetMultiTexture(const RpMaterial *material, RwPlatformID platformID) {
    rpMultiTextureRegEntry *regEntry = &RegEntries[platformID];

    if (regEntry->pluginID != 0) {
        const _MultiTextureExt *ext =
            RWPLUGINOFFSET(_MultiTextureExt, material, regEntry->materialOffset);

        return ext->multiTexture;
    }
    return NULL;
}
