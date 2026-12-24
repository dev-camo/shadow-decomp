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
    return _rwPluginRegistryAddPluginStream(&textureTKList, pluginID, readCB, writeCB, getSizeCB);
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
    _rwStreamTexture texFiltAddr;
    RwChar name[rwTEXTURENAMEBUFFERLENGTH];
    RwChar mask[rwTEXTURENAMEBUFFERLENGTH];
    RwTextureFilterMode filtering;
    RwBool mipmapping;
    RwBool autoMipmapping;
    RwTexture *texture;
    RwTextureAddressMode addressingU;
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

        /* Without a V addressing mode, V uses U's */
        if (((texFiltAddr.filterAndAddress >> 12) & (rwTEXTUREADDRESSINGVMASK >> 12)) == 0) {
            texFiltAddr.filterAndAddress |= (addressingU << 12) & rwTEXTUREADDRESSINGVMASK;
        }
        flags = (texFiltAddr.filterAndAddress >> 16) & 0xFF;

        mipmapping = RwTextureGetMipmapping();
        autoMipmapping = RwTextureGetAutoMipmapping();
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

        if (!_rwStringStreamFindAndRead(name, stream)) {
            RwTextureSetMipmapping(mipmapping);
            RwTextureSetAutoMipmapping(autoMipmapping);
            return NULL;
        }
        if (!_rwStringStreamFindAndRead(mask, stream)) {
            RwTextureSetMipmapping(mipmapping);
            RwTextureSetAutoMipmapping(autoMipmapping);
            return NULL;
        }

        texture = RwTextureRead(name, mask);
        if (texture == NULL) {
            _rwPluginRegistrySkipDataChunks(&textureTKList, stream);
            RwTextureSetMipmapping(mipmapping);
            RwTextureSetAutoMipmapping(autoMipmapping);
            return NULL;
        }
        RwTextureSetMipmapping(mipmapping);
        RwTextureSetAutoMipmapping(autoMipmapping);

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
    _rwStreamTexDictionary binDict;
    RwTexture *texture;
    RwUInt16 deviceId;
    RwDevice *device;
    RwTexDictionary *dict;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        device = &RwEngineInstance->dOpenDevice;
        memset(&binDict, 0, sizeof(binDict));
        if (size != RwStreamRead(stream, &binDict, size)) {
            return NULL;
        }
        RwMemNative32(&binDict, sizeof(binDict));

        /* Textures for another device cannot be read */
        deviceId = 0;
        _rwDeviceSystemRequest(device, rwDEVICESYSTEMGETID, &deviceId, NULL, 0);
        deviceId &= 0xFF;
        if (deviceId != 0 && binDict.deviceId != 0 && deviceId != binDict.deviceId) {
            return NULL;
        }

        dict = RwTexDictionaryCreate();
        if (dict == NULL) {
            return NULL;
        }
        while (binDict.numTextures--) {
            if (!RwStreamFindChunk(stream, rwID_TEXTURENATIVE, &size, &version)) {
                RwTexDictionaryForAllTextures(dict, destroyTexture, NULL);
                RwTexDictionaryDestroy(dict);
                return NULL;
            }
            if (!(version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION)) {
                RwTexDictionaryForAllTextures(dict, destroyTexture, NULL);
                RwTexDictionaryDestroy(dict);
                RWERRORCORE((E_RW_BADVERSION));
                return NULL;
            }
            if (!RwEngineInstance->stdFunc[rwSTANDARDNATIVETEXTUREREAD](stream, &texture, size)) {
                RwTexDictionaryForAllTextures(dict, destroyTexture, NULL);
                RwTexDictionaryDestroy(dict);
                return NULL;
            }
            /* cppcheck-suppress uninitvar ; _rwDlNativeTextureRead sets texture before it returns
             * TRUE */
            if (texture == NULL) {
                RwTexDictionaryForAllTextures(dict, destroyTexture, NULL);
                RwTexDictionaryDestroy(dict);
                return NULL;
            }
            if (!_rwPluginRegistryReadDataChunks(&textureTKList, stream, texture)) {
                RwTexDictionaryForAllTextures(dict, destroyTexture, NULL);
                RwTexDictionaryDestroy(dict);
                return NULL;
            }
            RwTexDictionaryAddTexture(dict, texture);
        }

        if (!_rwPluginRegistryReadDataChunks(&texDictTKList, stream, dict)) {
            RwTexDictionaryForAllTextures(dict, destroyTexture, NULL);
            RwTexDictionaryDestroy(dict);
            return NULL;
        }
        return dict;
    }
    RWERRORCORE((E_RW_BADVERSION));
    return NULL;
}
