/* RenderWare GameCube rasters: the raster plugin data, mip level sizes and strides, conversion
 * between linear pixels and GX texture tiles, locking and unlocking rasters and their palettes,
 * choosing a raster's GX texture format, creating and destroying rasters, setting a texture's
 * raster and sub rasters. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <string.h>

/* The memory hint of raster memory (inferred) */
#define rwMEMHINT_RASTER (rwMEMHINTDUR_EVENT | rwID_DRIVERMODULE)

/* The raster plugin's offset */
RwInt32 _RwGameCubeRasterExtOffset;

/* The raster plugin data of a raster's parent */
#define RASTEREXT(raster)                                                                          \
    RWPLUGINOFFSET(RwGameCubeRasterExtension, (raster)->parent, _RwGameCubeRasterExtOffset)

/* Registers the raster plugin data */
RwInt32 _rwDlRasterPluginAttach(void) {
    return _RwGameCubeRasterExtOffset = RwRasterRegisterPlugin(sizeof(RwGameCubeRasterExtension),
                                                               rwID_DEVICEMODULE, NULL, NULL, NULL);
}

/* The size of a raster's mip level in GX tiles, 32-byte aligned; the whole raster's size while it
 * is locked */
static RwInt32 DlRasterGetMipLevelSize(RwRaster *raster, RwUInt8 level) {
    RwInt32 width;
    RwUInt32 height;
    RwUInt32 size;
    RwRaster *parent = raster->parent;

    if (raster->privateFlags & rwRASTERPIXELLOCKED) {
        width = parent->width;
        height = parent->height;
    } else {
        RwInt32 levelWidth = parent->width >> level;
        RwUInt32 levelHeight = parent->height >> level;

        width = 1;
        if (levelWidth != 0) {
            width = levelWidth;
        }
        height = 1;
        if (levelHeight != 0) {
            height = levelHeight;
        }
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

/* The size of all of a raster's mip levels */
RwInt32 _rwDlRasterGetSize(RwRaster *raster) {
    RwInt32 size = 0;
    RwInt32 numLevels;

    _rwDlRasterGetNumMipLevels(&numLevels, raster, 0);
    while (numLevels--) {
        size += DlRasterGetMipLevelSize(raster, numLevels);
    }
    return size;
}

/* The stride of a raster's mip level in GX tiles */
RwInt32 _rwDlRasterGetStride(RwRaster *raster, RwUInt8 level) {
    RwInt32 levelWidth = raster->parent->width >> level;
    RwInt32 width = (levelWidth != 0) ? levelWidth : 1;

    switch (raster->depth) {
    case 4:
        return ((width + 7) & ~7) >> 1;
    case 8:
        return (width + 7) & ~7;
    case 16:
        return ((width + 3) & ~3) << 1;
    case 32:
        return ((width + 3) & ~3) << 2;
    case 24:
    default:
        RWERRORCORE((E_RW_INVRASTERDEPTH));
        return 0;
    }
}

/* Gives the number of a raster's mip levels: out is the number and inOut the raster */
RwBool _rwDlRasterGetNumMipLevels(void *out, void *inOut, RwInt32 numIn) {
    RwInt32 *numLevels = (RwInt32 *)out;
    RwRaster *raster = (RwRaster *)inOut;
    RwUInt8 maxLevel = RASTEREXT(raster)->maxLOD;

    if (maxLevel != 0xFF) {
        *numLevels = maxLevel + 1;
    } else {
        RwUInt8 count;

        if (RwRasterGetFormat(raster) & rwRASTERFORMATMIPMAP) {
            if (raster->width > raster->height) {
                count = (RwUInt8)_rwDlFindMSB(raster->width) + 1;
            } else {
                count = (RwUInt8)_rwDlFindMSB(raster->height) + 1;
            }
        } else {
            count = 1;
        }
        *numLevels = count;
    }
    return TRUE;
}

/* Copies linear pixels into GX texture tiles: 8x8 texel tiles of 4 bits, 8x4 of 8 bits, and 4x4 of
 * 16 bits or 32 bits (the alpha and red, then green and blue halves) */
static void DlRasterTile(RwUInt8 *tiles, RwUInt8 *pixels, RwInt32 width, RwInt32 height,
                         RwInt32 depth, RwInt32 stride) {
    switch (depth) {
    case 4: {
        RwInt32 tilesWide = ((width + 7) & ~7) >> 3;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt8 *row = pixels + y * stride;
            RwInt32 tileRow = tilesWide * (y >> 3);
            RwInt32 lineOffset = (y & 7) << 3;
            RwInt32 x;

            for (x = 0; x < width; x += 8) {
                memcpy(tiles + ((RwUInt32)(lineOffset + ((tileRow + (x >> 3)) << 6)) >> 1),
                       row + (x >> 1), 4);
            }
        }
        break;
    }
    case 8: {
        RwInt32 tilesWide = ((width + 7) & ~7) >> 3;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt8 *row = pixels + y * stride;
            RwInt32 tileRow = tilesWide * (y >> 2);
            RwInt32 lineOffset = (y & 3) << 3;
            RwInt32 x;

            for (x = 0; x < width; x += 8) {
                memcpy(tiles + (lineOffset + ((tileRow + (x >> 3)) << 5)), row + x, 8);
            }
        }
        break;
    }
    case 16: {
        RwInt32 tilesWide = ((width + 3) & ~3) >> 2;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt8 *row = pixels + y * stride;
            RwInt32 tileRow = tilesWide * (y >> 2);
            RwInt32 lineOffset = (y & 3) << 2;
            RwInt32 x;

            for (x = 0; x < width; x += 4) {
                memcpy(tiles + ((lineOffset + ((tileRow + (x >> 2)) << 4)) << 1), row + (x << 1),
                       8);
            }
        }
        break;
    }
    case 32: {
        RwInt32 tilesWide = ((width + 3) & ~3) >> 2;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt16 *row = (RwUInt16 *)(pixels + y * stride);
            RwInt32 tileRow = tilesWide * (y >> 2);
            RwInt32 lineOffset = (y & 3) << 2;
            RwInt32 x;
            RwInt32 tileOffset = 0;

            for (x = 0; x < width; x++) {
                RwInt32 offset;

                if ((x & 3) == 0) {
                    tileOffset = (tileRow + (x >> 2)) << 4;
                }
                offset = (tileOffset << 2) + ((lineOffset + (x & 3)) << 1);
                *(RwUInt16 *)&tiles[offset] = row[x << 1];
                *(RwUInt16 *)&tiles[offset + 32] = row[(x << 1) + 1];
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
static void DlRasterUntile(RwUInt8 *pixels, RwUInt8 *tiles, RwInt32 width, RwInt32 height,
                           RwInt32 depth, RwInt32 stride) {
    switch (depth) {
    case 4: {
        RwInt32 tilesWide = ((width + 7) & ~7) >> 3;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt8 *row = pixels + y * stride;
            RwInt32 tileRow = tilesWide * (y >> 3);
            RwInt32 lineOffset = (y & 7) << 3;
            RwInt32 x;

            for (x = 0; x < width; x += 8) {
                memcpy(row + (x >> 1),
                       tiles + ((RwUInt32)(lineOffset + ((tileRow + (x >> 3)) << 6)) >> 1), 4);
            }
        }
        break;
    }
    case 8: {
        RwInt32 tilesWide = ((width + 7) & ~7) >> 3;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt8 *row = pixels + y * stride;
            RwInt32 tileRow = tilesWide * (y >> 2);
            RwInt32 lineOffset = (y & 3) << 3;
            RwInt32 x;

            for (x = 0; x < width; x += 8) {
                memcpy(row + x, tiles + (lineOffset + ((tileRow + (x >> 3)) << 5)), 8);
            }
        }
        break;
    }
    case 16: {
        RwInt32 tilesWide = ((width + 3) & ~3) >> 2;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt8 *row = pixels + y * stride;
            RwInt32 tileRow = tilesWide * (y >> 2);
            RwInt32 lineOffset = (y & 3) << 2;
            RwInt32 x;

            for (x = 0; x < width; x += 4) {
                memcpy(row + (x << 1), tiles + ((lineOffset + ((tileRow + (x >> 2)) << 4)) << 1),
                       8);
            }
        }
        break;
    }
    case 32: {
        RwInt32 tilesWide = ((width + 3) & ~3) >> 2;
        RwInt32 y;

        for (y = 0; y < height; y++) {
            RwUInt16 *row = (RwUInt16 *)(pixels + y * stride);
            RwInt32 tileRow = tilesWide * (y >> 2);
            RwInt32 lineOffset = (y & 3) << 2;
            RwInt32 x;
            RwInt32 tileOffset = 0;

            for (x = 0; x < width; x++) {
                RwInt32 offset;

                if ((x & 3) == 0) {
                    tileOffset = (tileRow + (x >> 2)) << 4;
                }
                offset = (tileOffset << 2) + ((lineOffset + (x & 3)) << 1);
                row[x << 1] = *(RwUInt16 *)&tiles[offset];
                row[(x << 1) + 1] = *(RwUInt16 *)&tiles[offset + 32];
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

/* Locks a mip level of a raster: out is the pixels, inOut the raster and numIn the lock mode with
 * the level above it. Without rwRASTERLOCKRAW the level is converted through a linear buffer */
RwBool _rwDlRasterLock(void *out, void *inOut, RwInt32 numIn) {
    RwInt32 stride;
    RwInt32 lockMode;
    RwInt32 raw;
    RwUInt32 offset;
    RwRaster *raster;
    RwRaster *parent;
    RwGameCubeRasterExtension *rasterExt;
    RwUInt8 i;
    RwUInt8 *texels;
    RwUInt8 level;

    raster = (RwRaster *)inOut;
    lockMode = numIn;
    level = (numIn >> 8) & 0xFF;
    parent = raster->parent;
    rasterExt = RWPLUGINOFFSET(RwGameCubeRasterExtension, parent, _RwGameCubeRasterExtOffset);

    switch (raster->cType & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE: {
        /* The level's texels follow the larger levels' */
        i = level;
        offset = 0;
        while (i--) {
            offset += DlRasterGetMipLevelSize(raster, i);
        }
        texels = rasterExt->pixels + offset;
        stride = _rwDlRasterGetStride(raster, level);

        raw = lockMode & rwRASTERLOCKRAW;
        if (!raw) {
            RwInt32 levelHeight = parent->height >> level;
            RwInt32 height = levelHeight != 0 ? levelHeight : 1;

            rasterExt->lockedBuffer = RwMalloc(stride * height, rwMEMHINT_RASTER);
            if (rasterExt->lockedBuffer == NULL) {
                return FALSE;
            }
        }

        if (parent == raster) {
            RwInt32 levelWidth = raster->width >> level;
            RwInt32 levelHeight = raster->height >> level;
            RwInt32 width = levelWidth != 0 ? levelWidth : 1;
            RwInt32 height = levelHeight != 0 ? levelHeight : 1;
            raster->originalWidth = raster->width;
            raster->originalHeight = raster->height;
            raster->width = width;
            raster->height = height;
            if (!raw) {
                raster->cpPixels = rasterExt->lockedBuffer;
            } else {
                raster->cpPixels = texels;
            }
        } else if (!raw) {
            switch (raster->depth) {
            case 4:
                raster->cpPixels =
                    rasterExt->lockedBuffer + stride * raster->nOffsetY + (raster->nOffsetX >> 1);
                break;
            case 8:
                raster->cpPixels =
                    rasterExt->lockedBuffer + stride * raster->nOffsetY + raster->nOffsetX;
                break;
            case 16:
                raster->cpPixels =
                    rasterExt->lockedBuffer + stride * raster->nOffsetY + (raster->nOffsetX << 1);
                break;
            case 32:
                raster->cpPixels =
                    rasterExt->lockedBuffer + stride * raster->nOffsetY + (raster->nOffsetX << 2);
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

        rasterExt->lockedPixels = texels;
        raster->stride = stride;
        rasterExt->lockedMipLevel = level;

        if (lockMode & rwRASTERLOCKREAD) {
            if ((raster->cType & rwRASTERTYPEMASK) == rwRASTERTYPECAMERATEXTURE) {
                DCFlushRange(rasterExt->lockedPixels, DlRasterGetMipLevelSize(raster, level));
            }
            raster->privateFlags |= rwRASTERPIXELLOCKEDREAD;
            parent->privateFlags |= rwRASTERPIXELLOCKEDREAD;
            if (!raw) {
                DlRasterUntile(rasterExt->lockedBuffer, rasterExt->lockedPixels, parent->width,
                               parent->height, raster->depth, raster->stride);
            }
        }
        if (lockMode & rwRASTERLOCKWRITE) {
            raster->privateFlags |= rwRASTERPIXELLOCKEDWRITE;
            parent->privateFlags |= rwRASTERPIXELLOCKEDWRITE;
            RPGAMECUBEWAITDRAWSYNC(rasterExt->token);
        }
        if (raw) {
            raster->privateFlags |= rwRASTERPIXELLOCKEDRAW;
            parent->privateFlags |= rwRASTERPIXELLOCKEDRAW;
        }
        break;
    }
    case RASTERTYPEUNDEFINED:
    default:
        RWERRORCORE((E_RW_INVRASTERLOCKREQ));
        return FALSE;
    }
    *(RwUInt8 **)out = raster->cpPixels;
    return TRUE;
}
/* Unlocks a raster: converts written pixels back into tiles, and regenerates the mip levels of an
 * automatically mipmapped raster written at its first level */
RwBool _rwDlRasterUnlock(void *out, void *inOut, RwInt32 numIn) {
    RwRaster *raster = (RwRaster *)inOut;
    RwRaster *parent = raster->parent;
    RwGameCubeRasterExtension *rasterExt =
        RWPLUGINOFFSET(RwGameCubeRasterExtension, parent, _RwGameCubeRasterExtOffset);

    switch (raster->cType & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE:
        if (raster->privateFlags & rwRASTERPIXELLOCKEDWRITE) {
            if (!(raster->privateFlags & rwRASTERPIXELLOCKEDRAW)) {
                DlRasterTile(rasterExt->lockedPixels, rasterExt->lockedBuffer, parent->width,
                             parent->height, raster->depth, raster->stride);
            }
            DCFlushRange(rasterExt->lockedPixels,
                         DlRasterGetMipLevelSize(raster, rasterExt->lockedMipLevel));
            GXInvalidateTexAll();
        }
        if (parent == raster) {
            raster->width = raster->originalWidth;
            raster->height = raster->originalHeight;
        }
        if (!(raster->privateFlags & rwRASTERPIXELLOCKEDRAW)) {
            RwFree(rasterExt->lockedBuffer);
            rasterExt->lockedBuffer = NULL;
        }
        raster->stride = 0;
        raster->cpPixels = NULL;
        if ((raster->privateFlags & rwRASTERPIXELLOCKEDWRITE) &&
            (raster->cFormat & (rwRASTERFORMATAUTOMIPMAP >> 8)) && rasterExt->lockedMipLevel == 0) {
            rasterExt->lockedMipLevel = 0xFF;
            raster->privateFlags &= ~(rwRASTERPIXELLOCKED | rwRASTERPIXELLOCKEDRAW);
            parent->privateFlags &= ~(rwRASTERPIXELLOCKED | rwRASTERPIXELLOCKEDRAW);
            RwTextureRasterGenerateMipmaps(raster, NULL);
        } else {
            rasterExt->lockedMipLevel = 0xFF;
            raster->privateFlags &= ~(rwRASTERPIXELLOCKED | rwRASTERPIXELLOCKEDRAW);
            parent->privateFlags &= ~(rwRASTERPIXELLOCKED | rwRASTERPIXELLOCKEDRAW);
        }
        break;
    case RASTERTYPEUNDEFINED:
    default:
        RWERRORCORE((E_RW_INVRASTERUNLOCKREQ));
        return FALSE;
    }
    return TRUE;
}

/* Locks a raster's palette: out is the palette, inOut the raster and numIn the lock mode */
RwBool _rwDlRasterLockPalette(void *out, void *inOut, RwInt32 numIn) {
    RwRaster *raster = (RwRaster *)inOut;

    switch (raster->cType & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
        if (raster == raster->parent && raster->palette == NULL) {
            RwGameCubeRasterExtension *rasterExt =
                RWPLUGINOFFSET(RwGameCubeRasterExtension, raster, _RwGameCubeRasterExtOffset);

            if (numIn & rwRASTERLOCKREAD) {
                raster->privateFlags |= rwRASTERPALETTELOCKEDREAD;
            }
            if (numIn & rwRASTERLOCKWRITE) {
                raster->privateFlags |= rwRASTERPALETTELOCKEDWRITE;
            }
            raster->palette = rasterExt->palette;
            *(RwUInt8 **)out = raster->palette;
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
RwBool _rwDlRasterUnlockPalette(void *out, void *inOut, RwInt32 numIn) {
    RwRaster *raster = (RwRaster *)inOut;

    switch (raster->cType & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
        if (raster == raster->parent) {
            RwGameCubeRasterExtension *rasterExt =
                RWPLUGINOFFSET(RwGameCubeRasterExtension, raster, _RwGameCubeRasterExtOffset);

            if (raster->privateFlags & rwRASTERPALETTELOCKEDWRITE) {
                DCFlushRange(rasterExt->palette, (1 << raster->depth) * 2);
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
    RwGameCubeRasterExtension *rasterExt = RASTEREXT(raster);
    RwUInt32 format = flags & rwRASTERFORMATMASK;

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
                    rasterExt->format = GX_TF_RGB565;
                    format |= rwRASTERFORMAT565;
                    rasterExt->flags = 0;
                    raster->depth = 16;
                } else {
                    rasterExt->format = GX_TF_RGB5A3;
                    format |= rwRASTERFORMAT1555;
                    rasterExt->flags = rwGAMECUBERASTERHASALPHA;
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
                    rasterExt->format = GX_TF_C4;
                    rasterExt->tlutFmt = GX_TL_RGB5A3;
                    format |= rwRASTERFORMAT1555;
                    rasterExt->flags = rwGAMECUBERASTERHASALPHA;
                } else {
                    rasterExt->format = GX_TF_I4;
                    rasterExt->flags = 0;
                }
                break;
            case 8:
                if (format & rwRASTERFORMATPAL8) {
                    rasterExt->format = GX_TF_C8;
                    rasterExt->tlutFmt = GX_TL_RGB5A3;
                    format |= rwRASTERFORMAT1555;
                    rasterExt->flags = rwGAMECUBERASTERHASALPHA;
                } else {
                    rasterExt->format = GX_TF_I8;
                    rasterExt->flags = 0;
                }
                break;
            case 16:
                rasterExt->format = GX_TF_RGB5A3;
                format |= rwRASTERFORMAT1555;
                rasterExt->flags = rwGAMECUBERASTERHASALPHA;
                break;
            case 32:
                rasterExt->format = GX_TF_RGBA8;
                format |= rwRASTERFORMAT8888;
                rasterExt->flags = rwGAMECUBERASTERHASALPHA;
                break;
            default:
                RWERRORCORE((E_RW_INVRASTERDEPTH));
                return FALSE;
            }
        } else {
            switch (format & rwRASTERFORMATPIXELFORMATMASK) {
            case rwRASTERFORMAT555:
                if (format & rwRASTERFORMATPAL4) {
                    rasterExt->format = GX_TF_C4;
                    rasterExt->tlutFmt = GX_TL_RGB5A3;
                    raster->depth = 4;
                } else if (format & rwRASTERFORMATPAL8) {
                    rasterExt->format = GX_TF_C8;
                    rasterExt->tlutFmt = GX_TL_RGB5A3;
                    raster->depth = 8;
                } else {
                    rasterExt->format = GX_TF_RGB5A3;
                    raster->depth = 16;
                }
                rasterExt->flags = 0;
                break;
            case rwRASTERFORMAT565:
                if (format & rwRASTERFORMATPAL4) {
                    rasterExt->format = GX_TF_C4;
                    rasterExt->tlutFmt = GX_TL_RGB565;
                    raster->depth = 4;
                } else if (format & rwRASTERFORMATPAL8) {
                    rasterExt->format = GX_TF_C8;
                    rasterExt->tlutFmt = GX_TL_RGB565;
                    raster->depth = 8;
                } else {
                    rasterExt->format = GX_TF_RGB565;
                    raster->depth = 16;
                }
                rasterExt->flags = 0;
                break;
            case rwRASTERFORMAT1555:
            case rwRASTERFORMAT4444:
                if (format & rwRASTERFORMATPAL4) {
                    rasterExt->format = GX_TF_C4;
                    rasterExt->tlutFmt = GX_TL_RGB5A3;
                    raster->depth = 4;
                } else if (format & rwRASTERFORMATPAL8) {
                    rasterExt->format = GX_TF_C8;
                    rasterExt->tlutFmt = GX_TL_RGB5A3;
                    raster->depth = 8;
                } else {
                    rasterExt->format = GX_TF_RGB5A3;
                    raster->depth = 16;
                }
                rasterExt->flags = rwGAMECUBERASTERHASALPHA;
                break;
            case rwRASTERFORMAT888:
                if (format & rwRASTERFORMATPALMASK) {
                    RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMAT888 invalid format"));
                    return FALSE;
                }
                rasterExt->format = GX_TF_RGBA8;
                rasterExt->flags = 0;
                raster->depth = 32;
                break;
            case rwRASTERFORMAT8888:
                if (format & rwRASTERFORMATPALMASK) {
                    RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMAT8888 invalid format"));
                    return FALSE;
                }
                rasterExt->format = GX_TF_RGBA8;
                rasterExt->flags = rwGAMECUBERASTERHASALPHA;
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
                rasterExt->format = GX_TF_RGB565;
                format |= rwRASTERFORMAT565;
                rasterExt->flags = 0;
                raster->depth = 16;
            } else {
                rasterExt->format = GX_TF_RGBA8;
                format |= rwRASTERFORMAT888;
                rasterExt->flags = 0;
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
RwBool _rwDlTextureRasterCreate(RwRaster *raster, RwUInt8 numLevels) {
    RwInt32 size = 0;
    RwGameCubeRasterExtension *rasterExt =
        RWPLUGINOFFSET(RwGameCubeRasterExtension, raster, _RwGameCubeRasterExtOffset);
    RwInt32 levels;

    rasterExt->maxLOD = numLevels - 1;
    _rwDlRasterGetNumMipLevels(&levels, raster, 0);
    while (levels--) {
        size += DlRasterGetMipLevelSize(raster, levels);
    }

    if (RwRasterGetFormat(raster) & rwRASTERFORMATPALMASK) {
        RwInt32 allocSize = size + (1 << raster->depth) * 2 + 31;

        rasterExt->memory = RwMalloc(allocSize, rwMEMHINT_RASTER);
        if (rasterExt->memory == NULL) {
            RWERRORCORE((E_RW_NOMEM, allocSize));
            return FALSE;
        }
        rasterExt->pixels = (RwUInt8 *)(((RwUInt32)rasterExt->memory + 31) & ~31);
        rasterExt->palette = rasterExt->pixels + size;
        GXInitTlutObj((GXTlutObj *)rasterExt->tlutObj, rasterExt->palette, rasterExt->tlutFmt,
                      1 << raster->depth);
    } else {
        rasterExt->memory = RwMalloc(size + 31, rwMEMHINT_RASTER);
        if (rasterExt->memory == NULL) {
            RWERRORCORE((E_RW_NOMEM, size + 31));
            return FALSE;
        }
        rasterExt->pixels = (RwUInt8 *)(((RwUInt32)rasterExt->memory + 31) & ~31);
        if (raster->cType == rwRASTERTYPECAMERATEXTURE) {
            DCInvalidateRange(rasterExt->pixels, size);
        }
    }
    return TRUE;
}

/* Creates a raster: out is unused, inOut the raster and numIn its flags */
RwBool _rwDlRasterCreate(void *out, void *inOut, RwInt32 numIn) {
    RwRaster *raster = (RwRaster *)inOut;
    RwGameCubeRasterExtension *rasterExt =
        RWPLUGINOFFSET(RwGameCubeRasterExtension, raster, _RwGameCubeRasterExtOffset);

    raster->stride = 0;
    rasterExt->format = 0xFF;
    rasterExt->tlutFmt = 0xFF;
    rasterExt->flags = 0;
    rasterExt->memory = NULL;
    rasterExt->pixels = NULL;
    rasterExt->palette = NULL;
    rasterExt->lockedPixels = NULL;
    rasterExt->lockedBuffer = NULL;
    rasterExt->region = NULL;
    rasterExt->token = _RwDlTokenLastSeen;
    rasterExt->maxLOD = 0xFF;
    rasterExt->lockedMipLevel = 0xFF;

    if (!DlGetRasterFormat(raster, numIn)) {
        return FALSE;
    }
    if (raster->width != 0 && raster->height != 0) {
        switch (raster->cType) {
        case rwRASTERTYPENORMAL:
        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERATEXTURE:
            if (!(raster->cFlags & rwRASTERDONTALLOCATE)) {
                RwUInt8 numLevels;

                if (RwRasterGetFormat(raster) & rwRASTERFORMATMIPMAP) {
                    if (raster->width > raster->height) {
                        numLevels = (RwUInt8)_rwDlFindMSB(raster->width) + 1;
                    } else {
                        numLevels = (RwUInt8)_rwDlFindMSB(raster->height) + 1;
                    }
                } else {
                    numLevels = 1;
                }
                if (!_rwDlTextureRasterCreate(raster, numLevels)) {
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
RwBool _rwDlRasterDestroy(void *out, void *inOut, RwInt32 numIn) {
    RwRaster *raster = (RwRaster *)inOut;

    if (raster->parent == raster && !(raster->cFlags & rwRASTERDONTALLOCATE)) {
        switch (raster->cType) {
        case rwRASTERTYPENORMAL:
        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERATEXTURE: {
            RwGameCubeRasterExtension *rasterExt =
                RWPLUGINOFFSET(RwGameCubeRasterExtension, raster, _RwGameCubeRasterExtOffset);

            RPGAMECUBEWAITDRAWSYNC(rasterExt->token);
            if (_RwDlTexture != NULL && raster == _RwDlTexture->raster) {
                _rwDlTextureSetRaster(_RwDlTexture, NULL, 0);
            }
            RwFree(rasterExt->memory);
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

/* Sets a texture's raster: out is the texture and inOut the raster */
RwBool _rwDlTextureSetRaster(void *out, void *inOut, RwInt32 numIn) {
    RwTexture *texture = (RwTexture *)out;

    texture->raster = (RwRaster *)inOut;
    RWPLUGINOFFSET(_rwDlTextureExt, texture, _RwGameCubeTextureExtOffset)->flags =
        rwGAMECUBETEXTURENOTBUILT;
    return TRUE;
}

/* Makes a sub raster of a raster: out is the sub raster and inOut the raster */
RwBool _rwDlRasterSubRaster(void *out, void *inOut, RwInt32 numIn) {
    RwRaster *subRaster = (RwRaster *)out;
    RwRaster *raster = (RwRaster *)inOut;

    subRaster->stride = raster->stride;
    subRaster->depth = raster->depth;
    subRaster->cType = raster->cType;
    subRaster->cFormat = raster->cFormat;
    subRaster->cpPixels = NULL;
    return TRUE;
}
