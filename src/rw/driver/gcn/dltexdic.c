/* RenderWare GameCube driver: the size, writing and reading of native textures in streams. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <string.h>
#include "layout_check.h"

/* The texture part of a native texture's struct chunk (names inferred): the platform, the filter
 * mode and addressing, the GX LOD parameters and the names */
typedef struct _rwDlNativeTexture {
    /* 0x00 */ RwInt32 id; /* an RwPlatformID */
    /* 0x04 */ RwInt32 filterAndAddress;
    /* 0x08 */ RwUInt32 maxAniso;
    /* 0x0C */ RwBool biasClamp;
    /* 0x10 */ RwBool edgeLod;
    /* 0x14 */ RwReal lodBias;
    /* 0x18 */ RwChar name[rwTEXTUREBASENAMELENGTH];
    /* 0x38 */ RwChar mask[rwTEXTUREBASENAMELENGTH];
} _rwDlNativeTexture;
CHECK_SIZEOF(_rwDlNativeTexture, 0x58);

/* The raster part that follows it (names inferred): the raster create flags (type and format), the
 * size, depth and mip levels, the GX texture and TLUT formats and the raster plugin data flags.
 * The palette, the byte size of the texels and the texels follow. */
typedef struct _rwDlNativeRaster {
    /* 0x00 */ RwInt32 formatType;
    /* 0x04 */ RwUInt16 width;
    /* 0x06 */ RwUInt16 height;
    /* 0x08 */ RwUInt8 depth;
    /* 0x09 */ RwUInt8 numMipLevels;
    /* 0x0A */ RwUInt8 format;
    /* 0x0B */ RwUInt8 tlutFormat;
    /* 0x0C */ RwInt32 alpha;
} _rwDlNativeRaster;
CHECK_SIZEOF(_rwDlNativeRaster, 0x10);

/* The bytes of a palettized raster's palette */
#define PALETTESIZE(raster) ((1 << (raster)->depth) * sizeof(RwUInt16))

/* Gets the stream size of a native texture: sizeIn is the size and textureIn the texture. A texture
 * without a raster is counted with the texture part only. */
RwBool _rwDlNativeTextureGetSize(void *sizeIn, void *textureIn, RwInt32 numIn) {
    RwInt32 *size = (RwInt32 *)sizeIn;
    RwRaster *raster = ((RwTexture *)textureIn)->raster;
    RwInt32 total;

    if (raster == NULL) {
        *size = rwCHUNKHEADERSIZE + sizeof(_rwDlNativeTexture);
        return TRUE;
    }

    total = rwCHUNKHEADERSIZE + sizeof(_rwDlNativeTexture) + sizeof(_rwDlNativeRaster);
    if (RwRasterGetFormat(raster) & rwRASTERFORMATPALMASK) {
        total += PALETTESIZE(raster);
    }
    total += sizeof(RwUInt32);
    total += _rwDlRasterGetSize(raster);
    *size = total;
    return TRUE;
}

/* Writes a native texture to a stream: textureIn is the texture */
RwBool _rwDlNativeTextureWrite(void *streamIn, void *textureIn, RwInt32 numIn) {
    RwTexture *texture = (RwTexture *)textureIn;
    RwUInt32 size;
    RwInt32 bytesLeftToWrite;
    _rwDlNativeRaster nativeRaster;
    _rwDlNativeTexture nativeTexture;
    _rwDlTextureExt *texExt;
    RwRaster *raster;
    RwGameCubeRasterExtension *rasExt;
    RwUInt32 paletteSize;

    /* bytesLeftToWrite counts down the bytes of the struct chunk left to write; it is updated after
     * every write but never checked */
    _rwDlNativeTextureGetSize(&bytesLeftToWrite, texture, 0);
    bytesLeftToWrite -= rwCHUNKHEADERSIZE;
    if (_rwStreamWriteVersionedChunkHeader(streamIn, rwID_STRUCT, bytesLeftToWrite,
                                           RW_STREAM_VERSION, RW_STREAM_BUILD) == NULL) {
        return FALSE;
    }

    nativeTexture.id = rwID_GAMECUBE;
    texExt = RWPLUGINOFFSET(_rwDlTextureExt, texture, _RwGameCubeTextureExtOffset);
    nativeTexture.filterAndAddress =
        (RwTextureGetFilterMode(texture) & rwTEXTUREFILTERMODEMASK) |
        ((RwTextureGetAddressingU(texture) << 8) & rwTEXTUREADDRESSINGUMASK) |
        ((RwTextureGetAddressingV(texture) << 12) & rwTEXTUREADDRESSINGVMASK);
    if (texExt->flags & rwGAMECUBETEXTURENOTBUILT) {
        nativeTexture.maxAniso = GX_ANISO_1;
        nativeTexture.biasClamp = TRUE;
        nativeTexture.edgeLod = TRUE;
        nativeTexture.lodBias = 0.0f;
    } else {
        nativeTexture.maxAniso = GXGetTexObjMaxAniso((GXTexObj *)texExt->texObj);
        nativeTexture.biasClamp = GXGetTexObjBiasClamp((GXTexObj *)texExt->texObj);
        nativeTexture.edgeLod = GXGetTexObjEdgeLOD((GXTexObj *)texExt->texObj);
        nativeTexture.lodBias = GXGetTexObjLODBias((GXTexObj *)texExt->texObj);
    }
    memcpy(nativeTexture.name, texture->name, rwTEXTUREBASENAMELENGTH);
    memcpy(nativeTexture.mask, texture->mask, rwTEXTUREBASENAMELENGTH);
    if (RwStreamWrite(streamIn, &nativeTexture, sizeof(nativeTexture)) == NULL) {
        return FALSE;
    }
    bytesLeftToWrite -= sizeof(nativeTexture);

    raster = texture->raster;
    rasExt = RWPLUGINOFFSET(RwGameCubeRasterExtension, raster->parent, _RwGameCubeRasterExtOffset);
    nativeRaster.formatType = (raster->cFormat << 8) | raster->cType;
    nativeRaster.width = raster->width;
    nativeRaster.height = raster->height;
    nativeRaster.depth = raster->depth;
    nativeRaster.numMipLevels = RwRasterGetNumLevels(raster);
    nativeRaster.format = rasExt->format;
    nativeRaster.tlutFormat = rasExt->tlutFmt;
    nativeRaster.alpha = rasExt->flags & rwGAMECUBERASTERHASALPHA;
    if (RwStreamWrite(streamIn, &nativeRaster, sizeof(nativeRaster)) == NULL) {
        return FALSE;
    }
    bytesLeftToWrite -= sizeof(nativeRaster);

    if (RwRasterGetFormat(raster) & rwRASTERFORMATPALMASK) {
        paletteSize = PALETTESIZE(raster);
        if (RwStreamWrite(streamIn, rasExt->palette, paletteSize) == NULL) {
            return FALSE;
        }
        bytesLeftToWrite -= paletteSize;
    }

    size = _rwDlRasterGetSize(raster);
    if (RwStreamWrite(streamIn, &size, sizeof(size)) == NULL) {
        return FALSE;
    }
    bytesLeftToWrite -= sizeof(size);
    if (RwStreamWrite(streamIn, rasExt->pixels, size) == NULL) {
        return FALSE;
    }
    bytesLeftToWrite -= size;
    return TRUE;
}

/* Reads a native texture from a stream; the texture is returned through textureIn */
RwBool _rwDlNativeTextureRead(void *streamIn, void *textureIn, RwInt32 numIn) {
    RwUInt32 length;
    RwUInt32 version;
    _rwDlNativeTexture nativeTexture;
    _rwDlNativeRaster nativeRaster;
    RwRaster *raster;
    RwGameCubeRasterExtension *rasExt;
    RwUInt32 paletteSize;
    RwUInt32 autoMipmap;
    RwUInt32 size;
    RwTexture *texture;

    if (!RwStreamFindChunk(streamIn, rwID_STRUCT, &length, &version)) {
        return FALSE;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        return FALSE;
    }
    if (RwStreamRead(streamIn, &nativeTexture, sizeof(nativeTexture)) != sizeof(nativeTexture)) {
        return FALSE;
    }
    if (nativeTexture.id != rwID_GAMECUBE) {
        return FALSE;
    }
    if (RwStreamRead(streamIn, &nativeRaster, sizeof(nativeRaster)) != sizeof(nativeRaster)) {
        return FALSE;
    }

    /* The raster is created without pixels, which are allocated with its mip levels below */
    raster = RwRasterCreate(nativeRaster.width, nativeRaster.height, nativeRaster.depth,
                            nativeRaster.formatType | rwRASTERDONTALLOCATE);
    if (raster == NULL) {
        return FALSE;
    }
    rasExt = RWPLUGINOFFSET(RwGameCubeRasterExtension, raster, _RwGameCubeRasterExtOffset);
    rasExt->format = nativeRaster.format;
    rasExt->tlutFmt = nativeRaster.tlutFormat;
    rasExt->flags = nativeRaster.alpha != 0;
    if (!_rwDlTextureRasterCreate(raster, nativeRaster.numMipLevels)) {
        RwRasterDestroy(raster);
        return FALSE;
    }
    raster->cFlags &= ~rwRASTERDONTALLOCATE;

    if (RwRasterGetFormat(raster) & rwRASTERFORMATPALMASK) {
        paletteSize = PALETTESIZE(raster);
        if (RwStreamRead(streamIn, rasExt->palette, paletteSize) != paletteSize) {
            return FALSE;
        }
        DCFlushRange(rasExt->palette, PALETTESIZE(raster));
    }

    /* The texels are read as they are, so the raster must not regenerate its mip levels meanwhile */
    autoMipmap = raster->cFormat & (rwRASTERFORMATAUTOMIPMAP >> 8);
    raster->cFormat &= ~autoMipmap;
    if (RwStreamRead(streamIn, &size, sizeof(size)) != sizeof(size)) {
        return FALSE;
    }
    if (RwStreamRead(streamIn, rasExt->pixels, size) != size) {
        return FALSE;
    }
    DCFlushRange(rasExt->pixels, size);
    GXInvalidateTexAll();
    raster->cFormat |= autoMipmap;

    texture = RwTextureCreate(raster);
    if (texture == NULL) {
        RwRasterDestroy(raster);
        return FALSE;
    }
    /* the filter mode is the low byte */
    RwTextureSetFilterMode(texture, (RwUInt8)nativeTexture.filterAndAddress);
    RwTextureSetAddressingU(texture,
                            (nativeTexture.filterAndAddress & rwTEXTUREADDRESSINGUMASK) >> 8);
    RwTextureSetAddressingV(texture,
                            (nativeTexture.filterAndAddress & rwTEXTUREADDRESSINGVMASK) >> 12);
    RwTextureSetName(texture, nativeTexture.name);
    RwTextureSetMaskName(texture, nativeTexture.mask);
    RwGameCubeTextureSetLOD(texture, nativeTexture.lodBias, nativeTexture.biasClamp,
                            nativeTexture.edgeLod, nativeTexture.maxAniso);
    *(RwTexture **)textureIn = texture;
    return TRUE;
}
