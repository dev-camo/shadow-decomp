/* RenderWare GameCube rasters: the raster plugin data, mip level sizes and strides, conversion
 * between linear pixels and GX texture tiles, locking and unlocking rasters and their palettes,
 * choosing a raster's GX texture format, creating and destroying rasters, setting a texture's
 * raster and sub rasters. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <stdint.h>
#include <string.h>

/* The memory hint of raster memory (inferred) */
#define rwMEMHINT_RASTER (rwMEMHINTDUR_EVENT | rwID_DRIVERMODULE)

/* The raster plugin's offset */
RwInt32 _RwGameCubeRasterExtOffset;

/* The raster plugin data of a raster's parent */
#define RASTEREXT(raster)                                                                          \
    RWPLUGINOFFSET(RwGameCubeRasterExtension, (raster)->parent, _RwGameCubeRasterExtOffset)

/* Registers the raster plugin data */
void _rwDlRasterPluginAttach(void) {
    _RwGameCubeRasterExtOffset = RwRasterRegisterPlugin(sizeof(RwGameCubeRasterExtension),
                                                        rwID_DEVICEMODULE, NULL, NULL, NULL);
}

/* The size of a raster's mip level in GX tiles, 32-byte aligned; the whole raster's size while it
 * is locked */
static RwUInt32 DlRasterGetMipLevelSize(RwRaster *raster, RwUInt8 mipLevel) {
    RwUInt32 width;
    RwUInt32 height;
    RwUInt32 size;
    RwRaster *parent = raster->parent;

    if (raster->privateFlags & rwRASTERPIXELLOCKED) {
        width = parent->width;
        height = parent->height;
    } else {
        width = parent->width >> mipLevel;
        height = parent->height >> mipLevel;
        width = width != 0 ? width : 1;
        height = height != 0 ? height : 1;
    }

    switch (raster->depth) {
    case 4:
        width = (width + 7) & ~7;
        height = (height + 7) & ~7;
        size = (width * height) >> 1;
        break;
    case 8:
        width = (width + 7) & ~7;
        height = (height + 3) & ~3;
        size = width * height;
        break;
    case 16:
        width = (width + 3) & ~3;
        height = (height + 3) & ~3;
        size = (width * height) << 1;
        break;
    case 32:
        width = (width + 3) & ~3;
        height = (height + 3) & ~3;
        size = (width * height) << 2;
        break;
    case 24:
    default:
        RWERRORCORE((E_RW_INVRASTERDEPTH));
        return 0;
    }
    return (size + 31) & ~31;
}

/* The offset of a mip level in a raster's texels, which hold the larger levels first */
static RwUInt32 DlRasterGetMipLevelOffset(RwRaster *raster, RwUInt8 level) {
    RwUInt32 offset = 0;

    while (level--) {
        offset += DlRasterGetMipLevelSize(raster, level);
    }
    return offset;
}

/* The size of all of a raster's mip levels */
RwUInt32 _rwDlRasterGetSize(RwRaster *raster) {
    RwUInt32 size = 0;
    RwInt32 numMipLevels;

    _rwDlRasterGetNumMipLevels(&numMipLevels, raster, 0);
    while (numMipLevels--) {
        size += DlRasterGetMipLevelSize(raster, numMipLevels);
    }
    return size;
}

/* The stride of a raster's mip level in GX tiles */
RwUInt32 _rwDlRasterGetStride(RwRaster *raster, RwUInt8 level) {
    RwUInt32 stride;
    RwInt32 width = raster->parent->width >> level;

    width = width != 0 ? width : 1;
    switch (raster->depth) {
    case 4:
        stride = ((width + 7) & ~7) >> 1;
        break;
    case 8:
        stride = (width + 7) & ~7;
        break;
    case 16:
        stride = ((width + 3) & ~3) << 1;
        break;
    case 32:
        stride = ((width + 3) & ~3) << 2;
        break;
    case 24:
    default:
        RWERRORCORE((E_RW_INVRASTERDEPTH));
        return 0;
    }
    return stride;
}

/* The number of mip levels of a raster: down to one texel when it is mipmapped, else one */
static RwUInt8 DlRasterFindNumMipLevels(RwRaster *raster) {
    if (RwRasterGetFormat(raster) & rwRASTERFORMATMIPMAP) {
        if (raster->width > raster->height) {
            return (RwUInt8)_rwDlFindMSB(raster->width) + 1;
        } else {
            return (RwUInt8)_rwDlFindMSB(raster->height) + 1;
        }
    } else {
        return 1;
    }
}

/* Gives the number of a raster's mip levels: mipLevels is the number and rasterIn the raster */
RwBool _rwDlRasterGetNumMipLevels(void *mipLevels, void *rasterIn, RwInt32 numIn) {
    RwGameCubeRasterExtension *rasExt = RASTEREXT((RwRaster *)rasterIn);

    if (rasExt->maxLOD != 0xFF) {
        *(RwInt32 *)mipLevels = rasExt->maxLOD + 1;
    } else {
        *(RwInt32 *)mipLevels = DlRasterFindNumMipLevels((RwRaster *)rasterIn);
    }
    return TRUE;
}

/* Copies linear pixels into GX texture tiles: 8x8 texel tiles of 4 bits, 8x4 of 8 bits, and 4x4 of
 * 16 bits or 32 bits (the alpha and red, then green and blue halves) */
static void DlRasterTile(void *dstBuffer, void *srcBuffer, RwInt32 width, RwInt32 height,
                         RwInt32 depth, RwInt32 stride) {
    switch (depth) {
    case 4: {
        RwInt32 tilesX = ((width + 7) & ~7) >> 3;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt8 *line = (RwUInt8 *)srcBuffer + y * stride;
            RwInt32 tiles = tilesX * (y >> 3);
            RwInt32 tdy = (y & 7) << 3;
            RwInt32 x;

            for (x = 0; x < width; x += 8) {
                RwUInt32 numPixels = tdy + ((tiles + (x >> 3)) << 6);
                RwUInt32 byteOffset = numPixels >> 1;

                memcpy((RwUInt8 *)dstBuffer + byteOffset, line + (x >> 1), 4);
            }
        }
        break;
    }
    case 8: {
        RwInt32 tilesX = ((width + 7) & ~7) >> 3;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt8 *line = (RwUInt8 *)srcBuffer + y * stride;
            RwInt32 tiles = tilesX * (y >> 2);
            RwInt32 tdy = (y & 3) << 3;
            RwInt32 x;

            for (x = 0; x < width; x += 8) {
                RwUInt32 numPixels = tdy + ((tiles + (x >> 3)) << 5);
                RwUInt32 byteOffset = numPixels;

                memcpy((RwUInt8 *)dstBuffer + byteOffset, line + x, 8);
            }
        }
        break;
    }
    case 16: {
        RwInt32 tilesX = ((width + 3) & ~3) >> 2;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt16 *line = (RwUInt16 *)((RwUInt8 *)srcBuffer + y * stride);
            RwInt32 tiles = tilesX * (y >> 2);
            RwInt32 tdy = (y & 3) << 2;
            RwInt32 x;

            for (x = 0; x < width; x += 4) {
                RwUInt32 numPixels = tdy + ((tiles + (x >> 2)) << 4);
                RwUInt32 byteOffset = numPixels << 1;

                memcpy((RwUInt8 *)dstBuffer + byteOffset, line + x, 8);
            }
        }
        break;
    }
    case 32: {
        RwInt32 tilesX = ((width + 3) & ~3) >> 2;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt8 *line = (RwUInt8 *)srcBuffer + y * stride;
            RwInt32 tiles = tilesX * (y >> 2);
            RwInt32 tdy = (y & 3) << 2;
            RwInt32 x;
            RwUInt32 tb = 0;

            for (x = 0; x < width; x++) {
                RwUInt32 index;

                if ((x & 3) == 0) {
                    tb = (tiles + (x >> 2)) << 4;
                }
                index = (tb << 2) + ((tdy + (x & 3)) << 1);
                *(RwUInt16 *)&((RwUInt8 *)dstBuffer)[index] = ((RwUInt16 *)line)[x << 1];
                *(RwUInt16 *)&((RwUInt8 *)dstBuffer)[index + 32] = ((RwUInt16 *)line)[(x << 1) + 1];
            }
        }
        break;
    }
    case 24:
    default:
        RWERRORCORE((E_RW_INVRASTERDEPTH));
        break;
    }
}

/* Copies GX texture tiles into linear pixels: the inverse of DlRasterTile */
static void DlRasterUntile(void *dstBuffer, void *srcBuffer, RwInt32 width, RwInt32 height,
                           RwInt32 depth, RwInt32 stride) {
    switch (depth) {
    case 4: {
        RwInt32 tilesX = ((width + 7) & ~7) >> 3;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt8 *line = (RwUInt8 *)dstBuffer + y * stride;
            RwInt32 tiles = tilesX * (y >> 3);
            RwInt32 tdy = (y & 7) << 3;
            RwInt32 x;

            for (x = 0; x < width; x += 8) {
                RwUInt32 numPixels = tdy + ((tiles + (x >> 3)) << 6);
                RwUInt32 byteOffset = numPixels >> 1;

                memcpy(line + (x >> 1), (RwUInt8 *)srcBuffer + byteOffset, 4);
            }
        }
        break;
    }
    case 8: {
        RwInt32 tilesX = ((width + 7) & ~7) >> 3;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt8 *line = (RwUInt8 *)dstBuffer + y * stride;
            RwInt32 tiles = tilesX * (y >> 2);
            RwInt32 tdy = (y & 3) << 3;
            RwInt32 x;

            for (x = 0; x < width; x += 8) {
                RwUInt32 numPixels = tdy + ((tiles + (x >> 3)) << 5);
                RwUInt32 byteOffset = numPixels;

                memcpy(line + x, (RwUInt8 *)srcBuffer + byteOffset, 8);
            }
        }
        break;
    }
    case 16: {
        RwInt32 tilesX = ((width + 3) & ~3) >> 2;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt16 *line = (RwUInt16 *)((RwUInt8 *)dstBuffer + y * stride);
            RwInt32 tiles = tilesX * (y >> 2);
            RwInt32 tdy = (y & 3) << 2;
            RwInt32 x;

            for (x = 0; x < width; x += 4) {
                RwUInt32 numPixels = tdy + ((tiles + (x >> 2)) << 4);
                RwUInt32 byteOffset = numPixels << 1;

                memcpy(line + x, (RwUInt8 *)srcBuffer + byteOffset, 8);
            }
        }
        break;
    }
    case 32: {
        RwInt32 tilesX = ((width + 3) & ~3) >> 2;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt8 *line = (RwUInt8 *)dstBuffer + y * stride;
            RwInt32 tiles = tilesX * (y >> 2);
            RwInt32 tdy = (y & 3) << 2;
            RwInt32 x;
            RwUInt32 tb = 0;

            for (x = 0; x < width; x++) {
                RwUInt32 index;

                if ((x & 3) == 0) {
                    tb = (tiles + (x >> 2)) << 4;
                }
                index = (tb << 2) + ((tdy + (x & 3)) << 1);
                ((RwUInt16 *)line)[x << 1] = *(RwUInt16 *)&((RwUInt8 *)srcBuffer)[index];
                ((RwUInt16 *)line)[(x << 1) + 1] = *(RwUInt16 *)&((RwUInt8 *)srcBuffer)[index + 32];
            }
        }
        break;
    }
    case 24:
    default:
        RWERRORCORE((E_RW_INVRASTERDEPTH));
        break;
    }
}

/* Locks a mip level of a raster: pixelsIn is the pixels, rasterIn the raster and accessMode the
 * lock mode with the level above it. Without rwRASTERLOCKRAW the level is converted through a
 * linear buffer */
RwBool _rwDlRasterLock(void *pixelsIn, void *rasterIn, RwInt32 accessMode) {
    RwUInt8 **pixels = (RwUInt8 **)pixelsIn;
    RwRaster *raster = (RwRaster *)rasterIn;
    RwRaster *parentRaster;
    RwGameCubeRasterExtension *rasExt;
    RwUInt8 *lockedPixels;
    RwInt32 pitch;
    RwUInt8 mipLevel;

    mipLevel = (accessMode >> 8) & 0xFF;
    parentRaster = raster->parent;
    rasExt = RWPLUGINOFFSET(RwGameCubeRasterExtension, parentRaster, _RwGameCubeRasterExtOffset);

    switch (raster->cType & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE: {
        lockedPixels = rasExt->pixels + DlRasterGetMipLevelOffset(raster, mipLevel);
        pitch = _rwDlRasterGetStride(raster, mipLevel);

        if (!(accessMode & rwRASTERLOCKRAW)) {
            RwInt32 height = parentRaster->height >> mipLevel;

            height = height != 0 ? height : 1;
            rasExt->lockedBuffer = RwMalloc(pitch * height, rwMEMHINT_RASTER);
            if (rasExt->lockedBuffer == NULL) {
                return FALSE;
            }
        }

        if (parentRaster == raster) {
            RwInt32 width = raster->width >> mipLevel;
            RwInt32 height = raster->height >> mipLevel;

            width = width != 0 ? width : 1;
            height = height != 0 ? height : 1;
            raster->originalWidth = raster->width;
            raster->originalHeight = raster->height;
            raster->width = width;
            raster->height = height;
            if (!(accessMode & rwRASTERLOCKRAW)) {
                raster->cpPixels = rasExt->lockedBuffer;
            } else {
                raster->cpPixels = lockedPixels;
            }
        } else if (!(accessMode & rwRASTERLOCKRAW)) {
            switch (raster->depth) {
            case 4:
                raster->cpPixels =
                    rasExt->lockedBuffer + pitch * raster->nOffsetY + (raster->nOffsetX >> 1);
                break;
            case 8:
                raster->cpPixels =
                    rasExt->lockedBuffer + pitch * raster->nOffsetY + raster->nOffsetX;
                break;
            case 16:
                raster->cpPixels =
                    rasExt->lockedBuffer + pitch * raster->nOffsetY + (raster->nOffsetX << 1);
                break;
            case 32:
                raster->cpPixels =
                    rasExt->lockedBuffer + pitch * raster->nOffsetY + (raster->nOffsetX << 2);
                break;
            case 24:
            default:
                RWERRORCORE((E_RW_INVRASTERDEPTH));
                return FALSE;
            }
        } else {
            RWERRORCORE((E_RW_INVRASTERLOCKREQ));
            return FALSE;
        }

        rasExt->lockedPixels = lockedPixels;
        raster->stride = pitch;
        rasExt->lockedMipLevel = mipLevel;

        if (accessMode & rwRASTERLOCKREAD) {
            if ((raster->cType & rwRASTERTYPEMASK) == rwRASTERTYPECAMERATEXTURE) {
                DCFlushRange(rasExt->lockedPixels, DlRasterGetMipLevelSize(raster, mipLevel));
            }
            raster->privateFlags |= rwRASTERPIXELLOCKEDREAD;
            parentRaster->privateFlags |= rwRASTERPIXELLOCKEDREAD;
            if (!(accessMode & rwRASTERLOCKRAW)) {
                DlRasterUntile(rasExt->lockedBuffer, rasExt->lockedPixels, parentRaster->width,
                               parentRaster->height, raster->depth, raster->stride);
            }
        }
        if (accessMode & rwRASTERLOCKWRITE) {
            raster->privateFlags |= rwRASTERPIXELLOCKEDWRITE;
            parentRaster->privateFlags |= rwRASTERPIXELLOCKEDWRITE;
            _rwDlTokenWaitDone(rasExt->token);
        }
        if (accessMode & rwRASTERLOCKRAW) {
            raster->privateFlags |= rwRASTERPIXELLOCKEDRAW;
            parentRaster->privateFlags |= rwRASTERPIXELLOCKEDRAW;
        }
        break;
    }
    case RASTERTYPEUNDEFINED:
    default:
        RWERRORCORE((E_RW_INVRASTERLOCKREQ));
        return FALSE;
    }
    *pixels = raster->cpPixels;
    return TRUE;
}

/* Unlocks a raster: converts written pixels back into tiles, and regenerates the mip levels of an
 * automatically mipmapped raster written at its first level */
RwBool _rwDlRasterUnlock(void *out, void *rasterIn, RwInt32 numIn) {
    RwRaster *raster = (RwRaster *)rasterIn;
    RwRaster *parentRaster = raster->parent;
    RwGameCubeRasterExtension *rasExt =
        RWPLUGINOFFSET(RwGameCubeRasterExtension, parentRaster, _RwGameCubeRasterExtOffset);

    switch (raster->cType & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE:
        if (raster->privateFlags & rwRASTERPIXELLOCKEDWRITE) {
            if (!(raster->privateFlags & rwRASTERPIXELLOCKEDRAW)) {
                DlRasterTile(rasExt->lockedPixels, rasExt->lockedBuffer, parentRaster->width,
                             parentRaster->height, raster->depth, raster->stride);
            }
            DCFlushRange(rasExt->lockedPixels,
                         DlRasterGetMipLevelSize(raster, rasExt->lockedMipLevel));
            GXInvalidateTexAll();
        }
        if (parentRaster == raster) {
            raster->width = raster->originalWidth;
            raster->height = raster->originalHeight;
        }
        if (!(raster->privateFlags & rwRASTERPIXELLOCKEDRAW)) {
            RwFree(rasExt->lockedBuffer);
            rasExt->lockedBuffer = NULL;
        }
        raster->stride = 0;
        raster->cpPixels = NULL;
        if ((raster->privateFlags & rwRASTERPIXELLOCKEDWRITE) &&
            (raster->cFormat & (rwRASTERFORMATAUTOMIPMAP >> 8)) && rasExt->lockedMipLevel == 0) {
            rasExt->lockedMipLevel = 0xFF;
            raster->privateFlags &= ~(rwRASTERPIXELLOCKED | rwRASTERPIXELLOCKEDRAW);
            parentRaster->privateFlags &= ~(rwRASTERPIXELLOCKED | rwRASTERPIXELLOCKEDRAW);
            RwTextureRasterGenerateMipmaps(raster, NULL);
        } else {
            rasExt->lockedMipLevel = 0xFF;
            raster->privateFlags &= ~(rwRASTERPIXELLOCKED | rwRASTERPIXELLOCKEDRAW);
            parentRaster->privateFlags &= ~(rwRASTERPIXELLOCKED | rwRASTERPIXELLOCKEDRAW);
        }
        break;
    case RASTERTYPEUNDEFINED:
    default:
        RWERRORCORE((E_RW_INVRASTERUNLOCKREQ));
        return FALSE;
    }
    return TRUE;
}

/* Locks a raster's palette: palette is the palette, rasterIn the raster and accessMode the lock
 * mode */
RwBool _rwDlRasterLockPalette(void *palette, void *rasterIn, RwInt32 accessMode) {
    RwUInt8 **cppPalette = (RwUInt8 **)palette;
    RwRaster *raster = (RwRaster *)rasterIn;

    switch (raster->cType & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
        if (raster == raster->parent && raster->palette == NULL) {
            RwGameCubeRasterExtension *rasExt =
                RWPLUGINOFFSET(RwGameCubeRasterExtension, raster, _RwGameCubeRasterExtOffset);

            if (accessMode & rwRASTERLOCKREAD) {
                raster->privateFlags |= rwRASTERPALETTELOCKEDREAD;
            }
            if (accessMode & rwRASTERLOCKWRITE) {
                raster->privateFlags |= rwRASTERPALETTELOCKEDWRITE;
            }
            raster->palette = rasExt->palette;
            *cppPalette = raster->palette;
        }
        return TRUE;
    case RASTERTYPEUNDEFINED:
    case rwRASTERTYPECAMERATEXTURE:
    default:
        break;
    }
    RWERRORCORE((E_RW_INVRASTERLOCKREQ));
    return FALSE;
}

/* Unlocks a raster's palette, flushing it when it was written */
RwBool _rwDlRasterUnlockPalette(void *out, void *rasterIn, RwInt32 numIn) {
    RwRaster *raster = (RwRaster *)rasterIn;

    switch (raster->cType & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
        if (raster == raster->parent) {
            RwGameCubeRasterExtension *rasExt =
                RWPLUGINOFFSET(RwGameCubeRasterExtension, raster, _RwGameCubeRasterExtOffset);

            if (raster->privateFlags & rwRASTERPALETTELOCKEDWRITE) {
                DCFlushRange(rasExt->palette, (1 << raster->depth) * 2);
            }
            raster->privateFlags &= ~(rwRASTERPALETTELOCKEDREAD | rwRASTERPALETTELOCKEDWRITE);
            raster->palette = NULL;
        }
        return TRUE;
    case RASTERTYPEUNDEFINED:
    case rwRASTERTYPECAMERATEXTURE:
    default:
        break;
    }
    RWERRORCORE((E_RW_INVRASTERUNLOCKREQ));
    return FALSE;
}

/* Sets up a raster's type, flags, depth and GX formats from the flags it is created with: the
 * raster format's pixel format chooses the GX texture format, or the depth does when it has
 * none */
static RwBool DlGetRasterFormat(RwRaster *raster, RwInt32 flags) {
    RwUInt32 format;
    RwGameCubeRasterExtension *rasExt = RASTEREXT(raster);

    format = flags & rwRASTERFORMATMASK;
    raster->cType = flags & rwRASTERTYPEMASK;
    raster->cFlags = flags & rwRASTERFLAGSMASK;
    switch (raster->cType) {
    case rwRASTERTYPECAMERATEXTURE:
        if (format & rwRASTERFORMATPALMASK) {
            RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERTYPECAMERATEXTURE can not be palletized"));
            return FALSE;
        }
        /* fall through: a camera texture is otherwise set up like a normal raster */
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
        if (!(format & rwRASTERFORMATPIXELFORMATMASK)) {
            /* The depth chooses the format */
            switch (raster->depth) {
            case 0:
                if (raster->cType == rwRASTERTYPECAMERATEXTURE) {
                    rasExt->format = GX_TF_RGB565;
                    format |= rwRASTERFORMAT565;
                    rasExt->flags = 0;
                    raster->depth = 16;
                } else {
                    rasExt->format = GX_TF_RGB5A3;
                    format |= rwRASTERFORMAT1555;
                    rasExt->flags = rwGAMECUBERASTERHASALPHA;
                    if (format & rwRASTERFORMATPAL4) {
                        raster->depth = 4;
                    } else if (format & rwRASTERFORMATPAL8) {
                        raster->depth = 8;
                    } else {
                        raster->depth = 16;
                    }
                }
                break;
            case 4:
                if (format & rwRASTERFORMATPAL4) {
                    rasExt->format = GX_TF_C4;
                    rasExt->tlutFmt = GX_TL_RGB5A3;
                    format |= rwRASTERFORMAT1555;
                    rasExt->flags = rwGAMECUBERASTERHASALPHA;
                } else {
                    rasExt->format = GX_TF_I4;
                    rasExt->flags = 0;
                }
                break;
            case 8:
                if (format & rwRASTERFORMATPAL8) {
                    rasExt->format = GX_TF_C8;
                    rasExt->tlutFmt = GX_TL_RGB5A3;
                    format |= rwRASTERFORMAT1555;
                    rasExt->flags = rwGAMECUBERASTERHASALPHA;
                } else {
                    rasExt->format = GX_TF_I8;
                    rasExt->flags = 0;
                }
                break;
            case 16:
                rasExt->format = GX_TF_RGB5A3;
                format |= rwRASTERFORMAT1555;
                rasExt->flags = rwGAMECUBERASTERHASALPHA;
                break;
            case 32:
                rasExt->format = GX_TF_RGBA8;
                format |= rwRASTERFORMAT8888;
                rasExt->flags = rwGAMECUBERASTERHASALPHA;
                break;
            default:
                RWERRORCORE((E_RW_INVRASTERDEPTH));
                return FALSE;
            }
        } else {
            switch (format & rwRASTERFORMATPIXELFORMATMASK) {
            case rwRASTERFORMAT555:
                if (format & rwRASTERFORMATPAL4) {
                    rasExt->format = GX_TF_C4;
                    rasExt->tlutFmt = GX_TL_RGB5A3;
                    raster->depth = 4;
                } else if (format & rwRASTERFORMATPAL8) {
                    rasExt->format = GX_TF_C8;
                    rasExt->tlutFmt = GX_TL_RGB5A3;
                    raster->depth = 8;
                } else {
                    rasExt->format = GX_TF_RGB5A3;
                    raster->depth = 16;
                }
                rasExt->flags = 0;
                break;
            case rwRASTERFORMAT565:
                if (format & rwRASTERFORMATPAL4) {
                    rasExt->format = GX_TF_C4;
                    rasExt->tlutFmt = GX_TL_RGB565;
                    raster->depth = 4;
                } else if (format & rwRASTERFORMATPAL8) {
                    rasExt->format = GX_TF_C8;
                    rasExt->tlutFmt = GX_TL_RGB565;
                    raster->depth = 8;
                } else {
                    rasExt->format = GX_TF_RGB565;
                    raster->depth = 16;
                }
                rasExt->flags = 0;
                break;
            case rwRASTERFORMAT1555:
            case rwRASTERFORMAT4444:
                if (format & rwRASTERFORMATPAL4) {
                    rasExt->format = GX_TF_C4;
                    rasExt->tlutFmt = GX_TL_RGB5A3;
                    raster->depth = 4;
                } else if (format & rwRASTERFORMATPAL8) {
                    rasExt->format = GX_TF_C8;
                    rasExt->tlutFmt = GX_TL_RGB5A3;
                    raster->depth = 8;
                } else {
                    rasExt->format = GX_TF_RGB5A3;
                    raster->depth = 16;
                }
                rasExt->flags = rwGAMECUBERASTERHASALPHA;
                break;
            case rwRASTERFORMAT888:
                if (format & rwRASTERFORMATPALMASK) {
                    RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMAT888 invalid format"));
                    return FALSE;
                }
                rasExt->format = GX_TF_RGBA8;
                rasExt->flags = 0;
                raster->depth = 32;
                break;
            case rwRASTERFORMAT8888:
                if (format & rwRASTERFORMATPALMASK) {
                    RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMAT8888 invalid format"));
                    return FALSE;
                }
                rasExt->format = GX_TF_RGBA8;
                rasExt->flags = rwGAMECUBERASTERHASALPHA;
                raster->depth = 32;
                break;
            case rwRASTERFORMATLUM8:
                RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMATLUM8 invalid format"));
                return FALSE;
            case rwRASTERFORMAT16:
                RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMAT16 invalid format"));
                return FALSE;
            case rwRASTERFORMAT24:
                RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMAT24 invalid format"));
                return FALSE;
            case rwRASTERFORMAT32:
                RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMAT32 invalid format"));
                return FALSE;
            default:
                RWERRORCORE((E_RW_INVRASTERFORMAT));
                return FALSE;
            }
        }
        break;
    case rwRASTERTYPEZBUFFER:
    case rwRASTERTYPECAMERA:
        if (!(format & rwRASTERFORMATPIXELFORMATMASK)) {
            /* The frame buffer's format: 16-bit when antialiased */
            if (_RwDlRenderMode->aa) {
                rasExt->format = GX_TF_RGB565;
                format |= rwRASTERFORMAT565;
                rasExt->flags = 0;
                raster->depth = 16;
            } else {
                rasExt->format = GX_TF_RGBA8;
                format |= rwRASTERFORMAT888;
                rasExt->flags = 0;
                raster->depth = 32;
            }
        } else if (format != rwRASTERFORMAT16 || !_RwDlRenderMode->aa ||
                   (format == rwRASTERFORMAT24 && !_RwDlRenderMode->aa)) {
            /* Only a 16-bit raster of an antialiased frame buffer is accepted; the original also
             * tests a 24-bit raster without antialiasing, which cannot be reached */
            RWERRORCORE((E_RW_INVRASTERFORMAT));
            return FALSE;
        }
        break;
    default:
        RWERRORCORE((E_RW_INVRASTERFORMAT));
        return FALSE;
    }
    raster->cFormat = format >> 8;
    return TRUE;
}

/* Allocates the texels (and the palette) of a raster with a number of mip levels */
RwBool _rwDlTextureRasterCreate(RwRaster *raster, RwUInt8 numLods) {
    RwUInt32 rasterSize;
    RwGameCubeRasterExtension *rasExt =
        RWPLUGINOFFSET(RwGameCubeRasterExtension, raster, _RwGameCubeRasterExtOffset);

    rasExt->maxLOD = numLods - 1;
    rasterSize = _rwDlRasterGetSize(raster);

    if (RwRasterGetFormat(raster) & rwRASTERFORMATPALMASK) {
        RwUInt32 tmpRasterSize;
        RwUInt32 paletteSize = (1 << raster->depth) * 2;

        tmpRasterSize = rasterSize + paletteSize + 31;
        rasExt->memory = RwMalloc(tmpRasterSize, rwMEMHINT_RASTER);
        if (rasExt->memory == NULL) {
            RWERRORCORE((E_RW_NOMEM, tmpRasterSize));
            return FALSE;
        }
        rasExt->pixels = (RwUInt8 *)(((uintptr_t)rasExt->memory + 31) & ~(uintptr_t)31);
        rasExt->palette = rasExt->pixels + rasterSize;
        GXInitTlutObj((GXTlutObj *)rasExt->tlutObj, rasExt->palette, rasExt->tlutFmt,
                      1 << raster->depth);
    } else {
        rasExt->memory = RwMalloc(rasterSize + 31, rwMEMHINT_RASTER);
        if (rasExt->memory == NULL) {
            RWERRORCORE((E_RW_NOMEM, rasterSize + 31));
            return FALSE;
        }
        rasExt->pixels = (RwUInt8 *)(((uintptr_t)rasExt->memory + 31) & ~(uintptr_t)31);
        if (raster->cType == rwRASTERTYPECAMERATEXTURE) {
            DCInvalidateRange(rasExt->pixels, rasterSize);
        }
    }
    return TRUE;
}

/* Creates a raster: out is unused, rasterIn the raster and flags its flags */
RwBool _rwDlRasterCreate(void *out, void *rasterIn, RwInt32 flags) {
    RwRaster *raster = (RwRaster *)rasterIn;
    RwGameCubeRasterExtension *rasExt =
        RWPLUGINOFFSET(RwGameCubeRasterExtension, raster, _RwGameCubeRasterExtOffset);

    raster->stride = 0;
    rasExt->format = 0xFF;
    rasExt->tlutFmt = 0xFF;
    rasExt->flags = 0;
    rasExt->memory = NULL;
    rasExt->pixels = NULL;
    rasExt->palette = NULL;
    rasExt->lockedPixels = NULL;
    rasExt->lockedBuffer = NULL;
    rasExt->region = NULL;
    rasExt->token = _RwDlTokenLastSeen;
    rasExt->maxLOD = 0xFF;
    rasExt->lockedMipLevel = 0xFF;

    if (!DlGetRasterFormat(raster, flags)) {
        return FALSE;
    }
    if (raster->width != 0 && raster->height != 0) {
        switch (raster->cType) {
        case rwRASTERTYPENORMAL:
        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERATEXTURE:
            if (!(raster->cFlags & rwRASTERDONTALLOCATE)) {
                if (!_rwDlTextureRasterCreate(raster, DlRasterFindNumMipLevels(raster))) {
                    RWERRORCORE((E_RW_DEBUGMESSAGE, "Failed to create surface for texture"));
                    return FALSE;
                }
            }
            break;
        case rwRASTERTYPEZBUFFER:
        case rwRASTERTYPECAMERA:
            /* The frame buffer is used directly */
            raster->cFlags = rwRASTERDONTALLOCATE;
            break;
        case RASTERTYPEUNDEFINED:
        default:
            RWERRORCORE((E_RW_INVRASTERFORMAT));
            return FALSE;
        }
    } else {
        raster->cFlags = rwRASTERDONTALLOCATE;
        return TRUE;
    }
    return TRUE;
}

/* Destroys a raster: waits for the GPU to finish with it, takes it off the 2D texture and frees
 * its memory */
RwBool _rwDlRasterDestroy(void *out, void *rasterIn, RwInt32 numIn) {
    RwRaster *raster = (RwRaster *)rasterIn;

    if (raster->parent == raster && !(raster->cFlags & rwRASTERDONTALLOCATE)) {
        switch (raster->cType) {
        case rwRASTERTYPENORMAL:
        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERATEXTURE: {
            RwGameCubeRasterExtension *rasExt =
                RWPLUGINOFFSET(RwGameCubeRasterExtension, raster, _RwGameCubeRasterExtOffset);

            _rwDlTokenWaitDone(rasExt->token);
            if (_RwDlTexture != NULL && raster == _RwDlTexture->raster) {
                _rwDlTextureSetRaster(_RwDlTexture, NULL, 0);
            }
            RwFree(rasExt->memory);
            break;
        }
        case rwRASTERTYPEZBUFFER:
        case rwRASTERTYPECAMERA:
            break;
        case RASTERTYPEUNDEFINED:
        default:
            RWERRORCORE((E_RW_INVRASTERFORMAT));
            return FALSE;
        }
    }
    return TRUE;
}

/* Sets a texture's raster: textureIn is the texture and rasterIn the raster */
RwBool _rwDlTextureSetRaster(void *textureIn, void *rasterIn, RwInt32 numIn) {
    _rwDlTextureExt *texExt;

    ((RwTexture *)textureIn)->raster = (RwRaster *)rasterIn;
    texExt = RWPLUGINOFFSET(_rwDlTextureExt, textureIn, _RwGameCubeTextureExtOffset);
    texExt->flags = rwGAMECUBETEXTURENOTBUILT;
    return TRUE;
}

/* Makes a sub raster of a raster: raster is the sub raster and pIn the raster */
RwBool _rwDlRasterSubRaster(void *raster, void *pIn, RwInt32 numIn) {
    RwRaster *ras = (RwRaster *)raster;
    RwRaster *rpIn = (RwRaster *)pIn;

    ras->stride = rpIn->stride;
    ras->depth = rpIn->depth;
    ras->cType = rpIn->cType;
    ras->cFormat = rpIn->cFormat;
    ras->cpPixels = NULL;
    return TRUE;
}
