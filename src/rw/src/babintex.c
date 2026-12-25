/* RenderWare textures and texture dictionaries in streams. */
#include "rw/rwcore.h"
#include <string.h>
#include "layout_check.h"

/* The characters a texture name is read into */
#define rwTEXTURENAMEBUFFERLENGTH (rwTEXTUREBASENAMELENGTH * 4)

/* A texture dictionary's stream data, as it is in memory once read */
typedef struct _rwStreamTexDictionary {
    /* 0x0 */ RwUInt16 deviceId; /* 0 for any device */
    /* 0x2 */ RwUInt16 numTextures;
} _rwStreamTexDictionary;
CHECK_SIZEOF(_rwStreamTexDictionary, 0x4);

/* The data of a texture's chunk: its filtering and addressing, and in bits 16 to 23 its
 * RwTextureStreamFlags */
typedef struct _rwStreamTexture {
    /* 0x0 */ RwUInt32 filterAndAddress;
} _rwStreamTexture;
CHECK_SIZEOF(_rwStreamTexture, 0x4);

/* Registers a texture plugin's stream chunk callbacks */
RwInt32 RwTextureRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                      RwPluginDataChunkWriteCallBack writeCB,
                                      RwPluginDataChunkGetSizeCallBack getSizeCB) {
    RwInt32 plug =
        _rwPluginRegistryAddPluginStream(&textureTKList, pluginID, readCB, writeCB, getSizeCB);

    return plug;
}

/* The size of a texture's chunk data: its flags, name and mask, and its plugins' data */
RwUInt32 RwTextureStreamGetSize(const RwTexture *texture) {
    RwUInt32 size = rwCHUNKHEADERSIZE + sizeof(RwUInt32);

    size += rwCHUNKHEADERSIZE + _rwStringStreamGetSize(texture->name);
    size += rwCHUNKHEADERSIZE + _rwStringStreamGetSize(texture->mask);
    size += rwCHUNKHEADERSIZE + _rwPluginRegistryGetSize(&textureTKList, texture);
    return size;
}

/* Writes a texture chunk: its flags, name and mask, and its plugins' data */
const RwTexture *RwTextureStreamWrite(const RwTexture *texture, RwStream *stream) {
    RwTextureStreamFlags flags;
    _rwStreamTexture texFiltAddr;

    if (!_rwStreamWriteVersionedChunkHeader(stream, rwID_TEXTURE, RwTextureStreamGetSize(texture),
                                            RW_STREAM_VERSION, RW_STREAM_BUILD)) {
        return NULL;
    }
    if (!_rwStreamWriteVersionedChunkHeader(stream, rwID_STRUCT, sizeof(texFiltAddr),
                                            RW_STREAM_VERSION, RW_STREAM_BUILD)) {
        return NULL;
    }
    if (texture->raster != NULL && !(texture->raster->cFormat & (rwRASTERFORMATAUTOMIPMAP >> 8))) {
        flags = rwTEXTURESTREAMFLAGSUSERMIPMAPS;
    } else {
        flags = rwNATEXTURESTREAMFLAG;
    }
    texFiltAddr.filterAndAddress =
        (texture->filterAddressing & (rwTEXTUREFILTERMODEMASK | rwTEXTUREADDRESSINGMASK)) |
        ((flags & 0xFF) << 16);
    RwMemLittleEndian32(&texFiltAddr, sizeof(texFiltAddr));
    if (!RwStreamWrite(stream, &texFiltAddr, sizeof(texFiltAddr))) {
        return NULL;
    }
    if (!_rwStringStreamWrite(texture->name, stream)) {
        return NULL;
    }
    if (!_rwStringStreamWrite(texture->mask, stream)) {
        return NULL;
    }
    if (_rwPluginRegistryWriteDataChunks(&textureTKList, stream, texture)) {
        return texture;
    }
    return NULL;
}

/* Reads a texture chunk, finding or loading the texture by its name and mask with the mipmap
 * settings it was written with */
RwTexture *RwTextureStreamRead(RwStream *stream) {
    RwUInt32 size;
    RwUInt32 version;
    RwTexture *texture;
    RwChar textureName[rwTEXTURENAMEBUFFERLENGTH];
    RwChar textureMask[rwTEXTURENAMEBUFFERLENGTH];
    RwTextureFilterMode filtering;
    RwTextureAddressMode addressingU;
    RwTextureAddressMode addressingV;
    _rwStreamTexture texFiltAddr;
    RwBool mipmapState;
    RwBool autoMipmapState;
    RwTextureStreamFlags flags;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        memset(&texFiltAddr, 0, sizeof(texFiltAddr));
        if (size != RwStreamRead(stream, &texFiltAddr, size)) {
            return NULL;
        }
        RwMemNative32(&texFiltAddr, sizeof(texFiltAddr));

        filtering = texFiltAddr.filterAndAddress & rwTEXTUREFILTERMODEMASK;
        addressingU = (texFiltAddr.filterAndAddress >> 8) & (rwTEXTUREADDRESSINGUMASK >> 8);
        addressingV = (texFiltAddr.filterAndAddress >> 12) & (rwTEXTUREADDRESSINGVMASK >> 12);

        /* Without a V addressing mode, V uses U's */
        if (addressingV == rwTEXTUREADDRESSNATEXTUREADDRESS) {
            texFiltAddr.filterAndAddress |= (addressingU << 12) & rwTEXTUREADDRESSINGVMASK;
        }
        flags = (texFiltAddr.filterAndAddress >> 16) & 0xFF;

        mipmapState = RwTextureGetMipmapping();
        autoMipmapState = RwTextureGetAutoMipmapping();
        if (filtering == rwFILTERMIPNEAREST || filtering == rwFILTERMIPLINEAR ||
            filtering == rwFILTERLINEARMIPNEAREST || filtering == rwFILTERLINEARMIPLINEAR) {
            RwTextureSetMipmapping(TRUE);
            if (flags & rwTEXTURESTREAMFLAGSUSERMIPMAPS) {
                RwTextureSetAutoMipmapping(FALSE);
            } else {
                RwTextureSetAutoMipmapping(TRUE);
            }
        } else {
            RwTextureSetMipmapping(FALSE);
            RwTextureSetAutoMipmapping(FALSE);
        }

        if (!_rwStringStreamFindAndRead(textureName, stream)) {
            RwTextureSetMipmapping(mipmapState);
            RwTextureSetAutoMipmapping(autoMipmapState);
            return NULL;
        }
        if (!_rwStringStreamFindAndRead(textureMask, stream)) {
            RwTextureSetMipmapping(mipmapState);
            RwTextureSetAutoMipmapping(autoMipmapState);
            return NULL;
        }

        texture = RwTextureRead(textureName, textureMask);
        if (texture == NULL) {
            _rwPluginRegistrySkipDataChunks(&textureTKList, stream);
            RwTextureSetMipmapping(mipmapState);
            RwTextureSetAutoMipmapping(autoMipmapState);
            return NULL;
        }
        RwTextureSetMipmapping(mipmapState);
        RwTextureSetAutoMipmapping(autoMipmapState);

        /* A texture already loaded keeps its flags and plugins' data */
        if (texture->refCount == 1) {
            texture->filterAddressing =
                texFiltAddr.filterAndAddress & (rwTEXTUREFILTERMODEMASK | rwTEXTUREADDRESSINGMASK);
            if (!_rwPluginRegistryReadDataChunks(&textureTKList, stream, texture)) {
                return NULL;
            }
        } else if (!_rwPluginRegistrySkipDataChunks(&textureTKList, stream)) {
            return NULL;
        }
        return texture;
    }
    RWERRORCORE((E_RW_BADVERSION));
    return NULL;
}

/* Destroys a texture of a texture dictionary being freed */
static RwTexture *destroyTexture(RwTexture *texture, void *data) {
    RwTextureDestroy(texture);
    return texture;
}

/* Reads a texture dictionary: its native textures, then its plugins' data */
RwTexDictionary *RwTexDictionaryStreamRead(RwStream *stream) {
    RwUInt32 size;
    RwUInt32 version;
    RwTexDictionary *texDict;
    _rwStreamTexDictionary binTexDict;
    RwDevice *device;
    RwUInt16 myId;
    RwTexture *newTex;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        device = &RwEngineInstance->dOpenDevice;
        memset(&binTexDict, 0, sizeof(binTexDict));
        if (size != RwStreamRead(stream, &binTexDict, size)) {
            return NULL;
        }
        RwMemNative32(&binTexDict, sizeof(binTexDict));

        /* Textures for another device cannot be read */
        myId = 0;
        _rwDeviceSystemRequest(device, rwDEVICESYSTEMGETID, &myId, NULL, 0);
        myId &= 0xFF;
        if (myId != 0 && binTexDict.deviceId != 0 && myId != binTexDict.deviceId) {
            return NULL;
        }

        texDict = RwTexDictionaryCreate();
        if (texDict == NULL) {
            return NULL;
        }
        while (binTexDict.numTextures--) {
            if (!RwStreamFindChunk(stream, rwID_TEXTURENATIVE, &size, &version)) {
                RwTexDictionaryForAllTextures(texDict, destroyTexture, NULL);
                RwTexDictionaryDestroy(texDict);
                return NULL;
            }
            if (!(version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION)) {
                RwTexDictionaryForAllTextures(texDict, destroyTexture, NULL);
                RwTexDictionaryDestroy(texDict);
                RWERRORCORE((E_RW_BADVERSION));
                return NULL;
            }
            if (!RwEngineInstance->stdFunc[rwSTANDARDNATIVETEXTUREREAD](stream, &newTex, size)) {
                RwTexDictionaryForAllTextures(texDict, destroyTexture, NULL);
                RwTexDictionaryDestroy(texDict);
                return NULL;
            }
            /* cppcheck-suppress uninitvar ; _rwDlNativeTextureRead sets newTex before it returns
             * TRUE */
            if (newTex == NULL) {
                RwTexDictionaryForAllTextures(texDict, destroyTexture, NULL);
                RwTexDictionaryDestroy(texDict);
                return NULL;
            }
            if (!_rwPluginRegistryReadDataChunks(&textureTKList, stream, newTex)) {
                RwTexDictionaryForAllTextures(texDict, destroyTexture, NULL);
                RwTexDictionaryDestroy(texDict);
                return NULL;
            }
            RwTexDictionaryAddTexture(texDict, newTex);
        }

        if (!_rwPluginRegistryReadDataChunks(&texDictTKList, stream, texDict)) {
            RwTexDictionaryForAllTextures(texDict, destroyTexture, NULL);
            RwTexDictionaryDestroy(texDict);
            return NULL;
        }
        return texDict;
    }
    RWERRORCORE((E_RW_BADVERSION));
    return NULL;
}
