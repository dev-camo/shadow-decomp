/* RenderWare textures and texture dictionaries: the texture module, reading textures and their
 * mip levels from image files, generating mip levels, palettizing images for rasters, creating,
 * naming and destroying textures, and the dictionaries that hold them. */
#include "rw/rwcore.h"
#include <stddef.h>
#include <string.h>
#include "layout_check.h"

/* The size of the buffers image file names are built in */
#define rwTEXTUREFILENAMELENGTH 256

/* The most mip levels of a raster */
#define rwMAXTEXTUREMIPLEVELS 16

/* Copies a string into a buffer of size bytes; a longer string is reported and cut */
#define TEXTURECOPYSTRING(buffer, string, size)                                                    \
    do {                                                                                           \
        rwstrncpy((buffer), (string), (size));                                                     \
        if (rwstrlen(string) >= (size)) {                                                          \
            RWERRORCORE(                                                                           \
                (E_RW_STRINGTRUNCATED, (string), (size), (size) - 1, (string)[(size) - 1]));       \
            (buffer)[(size) - 1] = '\0';                                                           \
        }                                                                                          \
    } while (0)

/* Copies an optional mask name into a buffer; no mask leaves it empty */
#define TEXTURECOPYMASKNAME(buffer, maskName)                                                      \
    do {                                                                                           \
        (buffer)[0] = '\0';                                                                        \
        if ((maskName) != NULL && (maskName)[0] != '\0') {                                         \
            TEXTURECOPYSTRING((buffer), (maskName), rwTEXTUREFILENAMELENGTH);                      \
        }                                                                                          \
    } while (0)

/* The texture whose dictionary link this is, and the dictionary whose list link this is */
#define TEXTUREFROMDICTLINK(link)                                                                  \
    ((RwTexture *)((RwUInt8 *)(link) - offsetof(RwTexture, lInDictionary)))
#define DICTFROMLINK(link)                                                                         \
    ((RwTexDictionary *)((RwUInt8 *)(link) - offsetof(RwTexDictionary, lInInstance)))

typedef RwTexture *(*RwTextureCallBackRead)(const RwChar *name, const RwChar *maskName);
typedef RwTexture *(*RwTextureCallBackFind)(const RwChar *name);
typedef RwTexture *(*RwTextureCallBack)(RwTexture *texture, void *data);
typedef RwRaster *(*RwTextureCallBackMipmapGeneration)(RwRaster *raster, RwImage *image);
typedef RwBool (*RwTextureCallBackMipmapName)(RwChar *name, RwChar *maskName, RwUInt8 mipLevel,
                                              RwInt32 format);

/* The engine globals of the texture module (0x34 bytes) */
typedef struct rwTextureGlobals {
    /* 0x00 */ RwLinkList texDictList;
    /* 0x08 */ RwFreeList *textureFreeList;
    /* 0x0C */ RwFreeList *texDictFreeList;
    /* 0x10 */ RwTexDictionary *currentTexDict;
    /* 0x14 */ RwTextureCallBackRead textureReadCallBack;
    /* 0x18 */ RwTextureCallBackFind textureFindCallBack;
    /* 0x1C */ RwBool haveTexMipmaps;     /* new textures are mipmapped */
    /* 0x20 */ RwBool generateTexMipmaps; /* and their mip levels are generated */
    /* 0x24 */ void *field_0x24;          /* freed with the memory functions on close */
    /* 0x28 */ RwUInt16 field_0x28;
    /* 0x2C */ RwTextureCallBackMipmapGeneration mipmapGenerationCallBack;
    /* 0x30 */ RwTextureCallBackMipmapName mipmapNameCallBack;
} rwTextureGlobals;
CHECK_SIZEOF(rwTextureGlobals, 0x34);

#define RWTEXTUREGLOBAL(var)                                                                       \
    (RWPLUGINOFFSET(rwTextureGlobals, RwEngineInstance, textureModule.globalsOffset)->var)

/* The texture and texture dictionary plugin registries */
RwPluginRegistry textureTKList = {sizeof(RwTexture), sizeof(RwTexture), 0, 0, NULL, NULL};
RwPluginRegistry texDictTKList = {
    sizeof(RwTexDictionary), sizeof(RwTexDictionary), 0, 0, NULL, NULL};

static RwFreeList _rwTextureFreeList;
static RwFreeList _rwTexDictionaryFreeList; /* the texture dictionary free list */

static RwModuleInfo textureModule;
static RwTexDictionary *dummyTexDict; /* the dictionary created when the module opens */

/* The default mip level names: the image file names with "m" and the level in hex added */
static RwBool TextureDefaultMipmapName(RwChar *name, RwChar *maskName, RwUInt8 mipLevel,
                                       RwInt32 format) {
    static const RwChar character[] = "0123456789abcdef";
    RwChar mipCharacterString[3];
    RwBool hasDigit = FALSE;

    mipCharacterString[0] = 'm';
    if (mipLevel != 0 && mipLevel < 16) {
        hasDigit = TRUE;
    }
    mipCharacterString[1] = hasDigit ? character[mipLevel] : '\0';
    mipCharacterString[2] = '\0';
    if (mipCharacterString[1] != '\0') {
        rwstrcat(name, mipCharacterString);
        if (maskName != NULL && maskName[0] != '\0') {
            rwstrcat(maskName, mipCharacterString);
        }
    }
    return TRUE;
}

/* Replaces an image with one of depth 4 or 8 bits, palettized from its colors */
static RwBool PalettizeImage(RwImage **image, RwInt32 depth) {
    RwRGBA palette[256];
    RwPalQuant palQuant;
    RwInt32 numColors;
    RwImage *palImage;

    if (!RwPalQuantInit(&palQuant)) {
        return FALSE;
    }
    RwPalQuantAddImage(&palQuant, *image, 1.0f);
    numColors = 1 << depth;
    RwPalQuantResolvePalette(palette, numColors, &palQuant);

    palImage = RwImageCreate((*image)->width, (*image)->height, depth);
    if (palImage != NULL) {
        RwImageAllocatePixels(palImage);
        RwPalQuantMatchImage(palImage->cpPixels, palImage->stride, palImage->depth, FALSE,
                             &palQuant, *image);
        memcpy(palImage->palette, palette, numColors * sizeof(RwRGBA));
        RwImageDestroy(*image);
        *image = palImage;
    } else {
        return FALSE;
    }
    RwPalQuantTerm(&palQuant);
    return TRUE;
}

/* Gives a raster's mip level images one palette: the first image's when every level already has
 * the same one, else one quantized from all their colors, into which they are palettized. The
 * images replaced are destroyed, except sourceImage. */
static RwBool PalettizeMipmaps(RwRGBA *MipPalette, RwImage *sourceImage, RwImage **mipArray,
                               RwInt32 totalMipLevels, RwInt32 logpalsize) {
    RwPalQuant palQuant;
    RwInt32 numColors;
    RwInt32 mipLevel;

    if (mipArray[0]->palette != NULL) {
        numColors = 1 << logpalsize;

        for (mipLevel = 1; mipLevel < totalMipLevels; mipLevel++) {
            const RwUInt32 *pal1 = (const RwUInt32 *)mipArray[0]->palette;
            const RwUInt32 *pal2 = (const RwUInt32 *)mipArray[mipLevel]->palette;
            RwInt32 i;

            /* (inferred) the original marks a difference with an index past any image count */
            if (pal1 == NULL || pal2 == NULL) {
                mipLevel = 64;
                break;
            }
            for (i = 0; i < numColors; i++) {
                if (pal1[i] != pal2[i]) {
                    mipLevel = 64;
                    break;
                }
            }
        }
        if (mipLevel == totalMipLevels) {
            memcpy(MipPalette, mipArray[0]->palette, (1 << mipArray[0]->depth) * sizeof(RwRGBA));
            return TRUE;
        }
    }

    if (!RwPalQuantInit(&palQuant)) {
        return FALSE;
    }
    for (mipLevel = 0; mipLevel < totalMipLevels; mipLevel++) {
        RwPalQuantAddImage(&palQuant, mipArray[mipLevel], 1.0f);
    }
    RwPalQuantResolvePalette(MipPalette, 1 << logpalsize, &palQuant);
    for (mipLevel = 0; mipLevel < totalMipLevels; mipLevel++) {
        RwImage *dcimg = mipArray[mipLevel];
        RwImage *palImage = RwImageCreate(dcimg->width, dcimg->height, logpalsize);

        if (palImage != NULL) {
            RwImageAllocatePixels(palImage);
            RwPalQuantMatchImage(palImage->cpPixels, palImage->stride, palImage->depth, FALSE,
                                 &palQuant, dcimg);
            palImage->palette = MipPalette;
            mipArray[mipLevel] = palImage;
            if (dcimg != sourceImage) {
                RwImageDestroy(dcimg);
            }
        } else {
            return FALSE;
        }
    }
    RwPalQuantTerm(&palQuant);
    return TRUE;
}

/* Reads a texture's image file: the name and mask name, with the extension of the image file
 * found added. A size of 0 takes the size, depth and format of the raster that suits the image;
 * an image of another size is resampled, and palettized again if it was. */
static RwImage *TextureImageReadAndSize(const RwChar *name, const RwChar *maskName, RwInt32 format,
                                        RwInt32 *rasterWidth, RwInt32 *rasterHeight,
                                        RwInt32 *rasterDepth, RwInt32 *rasterFlags) {
    RwChar mipName[rwTEXTUREFILENAMELENGTH];
    RwChar mipmaskName[rwTEXTUREFILENAMELENGTH];
    const RwChar *extension;
    RwImage *image;
    RwImage *other; /* the image being replaced, then its replacement */

    TEXTURECOPYSTRING(mipName, name, rwTEXTUREFILENAMELENGTH);
    extension = RwImageFindFileType(name);
    if (extension != NULL) {
        rwstrcat(mipName, extension);
    }
    mipmaskName[0] = '\0';
    if (maskName != NULL && maskName[0] != '\0') {
        TEXTURECOPYSTRING(mipmaskName, maskName, rwTEXTUREFILENAMELENGTH);
        extension = RwImageFindFileType(maskName);
        if (extension != NULL) {
            rwstrcat(mipmaskName, extension);
        }
    }

    image = RwImageReadMaskedImage(mipName, mipmaskName);
    if (image == NULL) {
        return NULL;
    }
    if (*rasterWidth == 0 || *rasterHeight == 0) {
        if (RwImageFindRasterFormat(image, format, rasterWidth, rasterHeight, rasterDepth,
                                    rasterFlags) == NULL) {
            RwImageDestroy(image);
            RWERRORCORE((E_RW_INVIMAGEFORMAT));
            return NULL;
        }
    }

    if (image->width != *rasterWidth || image->height != *rasterHeight) {
        RwInt32 originalDepth;

        other = image;
        originalDepth = other->depth;

        if (originalDepth != 32) {
            /* A 32-bit copy is resampled */
            image = RwImageCreate(image->width, image->height, 32);
            if (image == NULL) {
                RwImageDestroy(other);
                return NULL;
            }
            if (RwImageAllocatePixels(image) == NULL) {
                RwImageDestroy(image);
                RwImageDestroy(other);
                return NULL;
            }
            RwImageCopy(image, other);
            RwImageDestroy(other);
        }

        other = RwImageCreate(*rasterWidth, *rasterHeight, 32);
        if (other == NULL) {
            RwImageDestroy(image);
            return NULL;
        }
        if (RwImageAllocatePixels(other) == NULL) {
            RwImageDestroy(other);
            RwImageDestroy(image);
            return NULL;
        }
        RwImageResample(other, image);
        RwImageDestroy(image);
        image = other;

        /* The original has a call for each depth */
        if (originalDepth == 4) {
            PalettizeImage(&image, originalDepth);
        } else if (originalDepth == 8) {
            PalettizeImage(&image, originalDepth);
        }
    }
    return image;
}

/* Reads a texture without mip levels */
static RwTexture *TextureDefaultNormalRead(const RwChar *name, const RwChar *maskName) {
    RwChar mipName[rwTEXTUREFILENAMELENGTH];
    RwChar mipmaskName[rwTEXTUREFILENAMELENGTH];
    RwRGBA MipPalette[256];
    RwImage *image;
    RwInt32 rasterWidth;
    RwInt32 rasterHeight;
    RwInt32 rasterDepth;
    RwInt32 rasterFlags;
    RwTexture *texture;
    RwRaster *raster;

    TEXTURECOPYSTRING(mipName, name, rwTEXTUREFILENAMELENGTH);
    TEXTURECOPYMASKNAME(mipmaskName, maskName);
    RwTextureGenerateMipmapName(mipName, mipmaskName, 0, rwRASTERTYPETEXTURE);

    rasterWidth = 0;
    rasterHeight = 0;
    image = TextureImageReadAndSize(mipName, mipmaskName, rwRASTERTYPETEXTURE, &rasterWidth,
                                    &rasterHeight, &rasterDepth, &rasterFlags);
    if (image == NULL) {
        return NULL;
    }
    raster = RwRasterCreate(rasterWidth, rasterHeight, rasterDepth, rasterFlags);
    if (raster == NULL) {
        RwImageDestroy(image);
        return NULL;
    }

    if (RwRasterGetFormat(raster) & (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8)) {
        if (RwRasterGetFormat(raster) & rwRASTERFORMATPAL4) {
            PalettizeMipmaps(MipPalette, NULL, &image, 1, 4);
        } else {
            PalettizeMipmaps(MipPalette, NULL, &image, 1, 8);
        }
        image->palette = MipPalette;
    }
    RwImageGammaCorrect(image);
    if (RwRasterSetFromImage(raster, image) == NULL) {
        RwRasterDestroy(raster);
        RwImageDestroy(image);
        return NULL;
    }
    RwImageDestroy(image);

    texture = RwTextureCreate(raster);
    if (texture == NULL) {
        RwRasterDestroy(raster);
        return NULL;
    }
    RwTextureSetName(texture, name);
    if (maskName != NULL) {
        RwTextureSetMaskName(texture, maskName);
    } else {
        RwTextureSetMaskName(texture, "");
    }
    return texture;
}

/* Reads a texture with its mip levels: each level from its own image file, unless the raster
 * generates them */
static RwTexture *TextureDefaultMipmapRead(const RwChar *name, const RwChar *maskName) {
    RwChar mipName[rwTEXTUREFILENAMELENGTH];
    RwChar mipmaskName[rwTEXTUREFILENAMELENGTH];
    RwImage *mipArray[rwMAXTEXTUREMIPLEVELS];
    RwRGBA MipPalette[256];
    RwInt32 rasterWidth;
    RwInt32 rasterHeight;
    RwInt32 rasterDepth;
    RwInt32 rasterFlags;
    RwRaster *raster;
    RwInt32 format;
    RwTexture *texture;

    TEXTURECOPYSTRING(mipName, name, rwTEXTUREFILENAMELENGTH);
    TEXTURECOPYMASKNAME(mipmaskName, maskName);
    format = rwRASTERTYPETEXTURE;
    if (RWTEXTUREGLOBAL(haveTexMipmaps)) {
        format |= rwRASTERFORMATMIPMAP;
        if (RWTEXTUREGLOBAL(generateTexMipmaps)) {
            format |= rwRASTERFORMATAUTOMIPMAP;
        }
    }
    RwTextureGenerateMipmapName(mipName, mipmaskName, 0, format);

    rasterWidth = 0;
    rasterHeight = 0;
    mipArray[0] = TextureImageReadAndSize(mipName, mipmaskName, format, &rasterWidth, &rasterHeight,
                                          &rasterDepth, &rasterFlags);
    if (mipArray[0] == NULL) {
        return NULL;
    }
    raster = RwRasterCreate(rasterWidth, rasterHeight, rasterDepth, rasterFlags);
    if (raster == NULL) {
        RwImageDestroy(mipArray[0]);
        return NULL;
    }

    if (rasterFlags & rwRASTERFORMATMIPMAP) {
        if (rasterFlags & rwRASTERFORMATAUTOMIPMAP) {
            /* The raster generates its mip levels from the first */
            if (RwRasterSetFromImage(raster, mipArray[0]) == NULL) {
                RwRasterDestroy(raster);
                RwImageDestroy(mipArray[0]);
                return NULL;
            }
            RwImageDestroy(mipArray[0]);
        } else {
            RwInt32 mipLevel;
            RwInt32 totalMipLevels = RwRasterGetNumLevels(raster);

            for (mipLevel = 1; mipLevel < totalMipLevels; mipLevel++) {
                TEXTURECOPYSTRING(mipName, name, rwTEXTUREFILENAMELENGTH);
                TEXTURECOPYMASKNAME(mipmaskName, maskName);
                RwTextureGenerateMipmapName(mipName, mipmaskName, mipLevel, format);

                /* Each level's image is read at the level's size */
                RwRasterLock(raster, mipLevel, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH);
                rasterWidth = raster->width;
                rasterHeight = raster->height;
                rasterDepth = raster->depth;
                rasterFlags = (raster->cFormat << 8) | raster->cType;
                RwRasterUnlock(raster);

                mipArray[mipLevel] =
                    TextureImageReadAndSize(mipName, mipmaskName, format, &rasterWidth,
                                            &rasterHeight, &rasterDepth, &rasterFlags);
                if (mipArray[mipLevel] == NULL) {
                    while (--mipLevel >= 0) {
                        RwImageDestroy(mipArray[mipLevel]);
                    }
                    RwRasterDestroy(raster);
                    return NULL;
                }
            }

            if (RwRasterGetFormat(raster) & (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8)) {
                if (RwRasterGetFormat(raster) & rwRASTERFORMATPAL4) {
                    PalettizeMipmaps(MipPalette, NULL, mipArray, totalMipLevels, 4);
                } else {
                    PalettizeMipmaps(MipPalette, NULL, mipArray, totalMipLevels, 8);
                }
                /* The levels share the first image's palette */
                RwImageGammaCorrect(mipArray[0]);
            } else {
                for (mipLevel = 0; mipLevel < totalMipLevels; mipLevel++) {
                    RwImageGammaCorrect(mipArray[mipLevel]);
                }
            }

            for (mipLevel = 0; mipLevel < totalMipLevels; mipLevel++) {
                if (RwRasterLock(raster, mipLevel, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH) !=
                    NULL) {
                    if (RwRasterSetFromImage(raster, mipArray[mipLevel]) == NULL) {
                        for (; mipLevel < totalMipLevels; mipLevel++) {
                            RwImageDestroy(mipArray[mipLevel]);
                        }
                        RwRasterDestroy(raster);
                        return NULL;
                    }
                    RwRasterUnlock(raster);
                }
                RwImageDestroy(mipArray[mipLevel]);
            }
        }
    } else {
        RwImageGammaCorrect(mipArray[0]);
        if (RwRasterSetFromImage(raster, mipArray[0]) == NULL) {
            RwRasterDestroy(raster);
            RwImageDestroy(mipArray[0]);
            return NULL;
        }
        RwImageDestroy(mipArray[0]);
    }

    texture = RwTextureCreate(raster);
    if (texture == NULL) {
        RwRasterDestroy(raster);
        return NULL;
    }
    RwTextureSetName(texture, name);
    if (maskName != NULL) {
        RwTextureSetMaskName(texture, maskName);
    } else {
        RwTextureSetMaskName(texture, "");
    }
    return texture;
}

/* The default texture read: with mip levels when new textures are mipmapped */
static RwTexture *TextureDefaultRead(const RwChar *name, const RwChar *maskName) {
    if (RWTEXTUREGLOBAL(haveTexMipmaps)) {
        return TextureDefaultMipmapRead(name, maskName);
    }
    return TextureDefaultNormalRead(name, maskName);
}

/* The default mip level generation: each level is resampled from the one before, starting from
 * the image (or the raster's first level), then palettized and gamma corrected as the raster
 * needs */
static RwRaster *TextureRasterDefaultBuildMipmaps(RwRaster *raster, RwImage *sourceImage) {
    RwImage *mipArray[rwMAXTEXTUREMIPLEVELS];
    RwRGBA MipPalette[256];
    RwInt32 autoMipmap;
    RwInt32 mipLevel;
    RwInt32 totalMipLevels;

    RwInt32 rasterWidth = raster->width;
    RwInt32 rasterHeight = raster->height;

    if (sourceImage == NULL) {
        mipArray[0] = RwImageCreate(rasterWidth, rasterHeight, 32);
        if (mipArray[0] != NULL) {
            if (RwImageAllocatePixels(mipArray[0]) == NULL) {
                return NULL;
            }
            RwImageSetFromRaster(mipArray[0], raster);
        }
    } else if (sourceImage->depth != 32) {
        mipArray[0] = RwImageCreate(rasterWidth, rasterHeight, 32);
        if (mipArray[0] != NULL) {
            if (RwImageAllocatePixels(mipArray[0]) == NULL) {
                return NULL;
            }
            RwImageCopy(mipArray[0], sourceImage);
        }
    } else {
        mipArray[0] = sourceImage;
    }
    if (mipArray[0] == NULL) {
        return NULL;
    }

    /* The raster is written level by level, so it must not generate them meanwhile */
    autoMipmap = raster->cFormat & (rwRASTERFORMATAUTOMIPMAP >> 8);
    raster->cFormat &= ~autoMipmap;

    totalMipLevels = RwRasterGetNumLevels(raster);
    for (mipLevel = 1; mipLevel < totalMipLevels; mipLevel++) {
        mipArray[mipLevel] = NULL;
        if (RwRasterLock(raster, mipLevel, rwRASTERLOCKREAD) != NULL) {
            mipArray[mipLevel] =
                RwImageCreateResample(mipArray[mipLevel - 1], raster->width, raster->height);
            RwRasterUnlock(raster);
        }
        if (mipArray[mipLevel] == NULL) {
            while (--mipLevel >= 0) {
                if (mipArray[mipLevel] != sourceImage) {
                    RwImageDestroy(mipArray[mipLevel]);
                }
            }
            raster->cFormat |= autoMipmap;
            return NULL;
        }
    }

    if (RwRasterGetFormat(raster) & (rwRASTERFORMATPAL4 | rwRASTERFORMATPAL8)) {
        if (RwRasterGetFormat(raster) & rwRASTERFORMATPAL4) {
            if (!PalettizeMipmaps(MipPalette, sourceImage, mipArray, totalMipLevels, 4)) {
                for (mipLevel = 0; mipLevel < totalMipLevels; mipLevel++) {
                    if (mipArray[0] != sourceImage) {
                        RwImageDestroy(mipArray[0]);
                    }
                    raster->cFormat |= autoMipmap;
                    return NULL;
                }
            }
        } else {
            if (!PalettizeMipmaps(MipPalette, sourceImage, mipArray, totalMipLevels, 8)) {
                for (mipLevel = 0; mipLevel < totalMipLevels; mipLevel++) {
                    if (mipArray[0] != sourceImage) {
                        RwImageDestroy(mipArray[0]);
                    }
                    raster->cFormat |= autoMipmap;
                    return NULL;
                }
            }
        }
        RwImageGammaCorrect(mipArray[0]);
    } else {
        for (mipLevel = 0; mipLevel < totalMipLevels; mipLevel++) {
            RwImageGammaCorrect(mipArray[mipLevel]);
        }
    }

    for (mipLevel = 0; mipLevel < totalMipLevels; mipLevel++) {
        if (RwRasterLock(raster, mipLevel, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH) != NULL) {
            RwRasterSetFromImage(raster, mipArray[mipLevel]);
            RwRasterUnlock(raster);
        }
        if (mipArray[mipLevel] != sourceImage) {
            RwImageDestroy(mipArray[mipLevel]);
        }
    }
    raster->cFormat |= autoMipmap;
    return raster;
}

/* The default texture find: in the current dictionary, else in every dictionary */
static RwTexture *TextureDefaultFind(const RwChar *name) {
    rwTextureGlobals *globals =
        RWPLUGINOFFSET(rwTextureGlobals, RwEngineInstance, textureModule.globalsOffset);
    RwLLLink *cur;

    if (globals->currentTexDict != NULL) {
        return RwTexDictionaryFindNamedTexture(globals->currentTexDict, name);
    }
    for (cur = globals->texDictList.link.next; cur != &globals->texDictList.link; cur = cur->next) {
        RwTexture *result = RwTexDictionaryFindNamedTexture(DICTFROMLINK(cur), name);

        if (result != NULL) {
            return result;
        }
    }
    return NULL;
}

RwBool RwTextureSetMipmapping(RwBool enable) {
    RWTEXTUREGLOBAL(haveTexMipmaps) = enable;
    return TRUE;
}

RwBool RwTextureGetMipmapping(void) {
    return RWTEXTUREGLOBAL(haveTexMipmaps);
}

RwBool RwTextureSetAutoMipmapping(RwBool enable) {
    RWTEXTUREGLOBAL(generateTexMipmaps) = enable;
    return TRUE;
}

RwBool RwTextureGetAutoMipmapping(void) {
    return RWTEXTUREGLOBAL(generateTexMipmaps);
}

RwTexture *RwTextureSetRaster(RwTexture *texture, RwRaster *raster) {
    if (raster != NULL) {
        if (RwEngineInstance->stdFunc[rwSTANDARDTEXTURESETRASTER](texture, raster, 0)) {
            return texture;
        }
        return NULL;
    }
    texture->raster = NULL;
    return texture;
}

RwTexDictionary *RwTexDictionaryCreate(void) {
    RwTexDictionary *dict;

    dict = (RwTexDictionary *)RwFreeListAlloc(RWTEXTUREGLOBAL(texDictFreeList),
                                              rwMEMHINTDUR_EVENT | rwID_TEXDICTIONARY);
    if (dict == NULL) {
        return NULL;
    }
    RWOBJECTINITIALIZE(&dict->object, rwTEXDICTIONARY, 0);
    rwLinkListAddLLLink(&RWTEXTUREGLOBAL(texDictList), &dict->lInInstance);
    rwLinkListInitialize(&dict->texturesInDict);
    _rwPluginRegistryInitObject(&texDictTKList, dict);
    return dict;
}

RwBool RwTexDictionaryDestroy(RwTexDictionary *dict) {
    if (RWTEXTUREGLOBAL(currentTexDict) == dict) {
        RWTEXTUREGLOBAL(currentTexDict) = NULL;
    }
    /* RwTextureDestroy returns a RwBool, which the walk reads as its texture result: the walk
     * continues while it is not FALSE */
    RwTexDictionaryForAllTextures(dict, (RwTextureCallBack)RwTextureDestroy, NULL);
    _rwPluginRegistryDeInitObject(&texDictTKList, dict);
    rwLinkListRemoveLLLink(&dict->lInInstance);
    RwFreeListFree(RWTEXTUREGLOBAL(texDictFreeList), dict);
    return TRUE;
}

const RwTexDictionary *RwTexDictionaryForAllTextures(const RwTexDictionary *dict,
                                                     RwTextureCallBack fpCallBack, void *pData) {
    RwLLLink *next;
    RwLLLink *cur;
    const RwLLLink *end = &dict->texturesInDict.link;

    for (cur = dict->texturesInDict.link.next; cur != end; cur = next) {
        next = cur->next;
        if (fpCallBack(TEXTUREFROMDICTLINK(cur), pData) == NULL) {
            break;
        }
    }
    return dict;
}

RwBool RwTexDictionaryForAllTexDictionaries(RwTexDictionary *(*callBack)(RwTexDictionary *dict,
                                                                         void *data),
                                            void *data) {
    RwLinkList *list = &RWTEXTUREGLOBAL(texDictList);
    RwLLLink *link = list->link.next;

    while (link != &list->link) {
        RwLLLink *next = link->next;

        if (callBack(DICTFROMLINK(link), data) == NULL) {
            break;
        }
        link = next;
    }
    return TRUE;
}

/* Creates a texture of a raster: unnamed, in no dictionary, wrapping and filtered to the nearest
 * texel */
RwTexture *RwTextureCreate(RwRaster *raster) {
    RwTexture *texture;

    texture = (RwTexture *)RwFreeListAlloc(RWTEXTUREGLOBAL(textureFreeList),
                                           rwMEMHINTDUR_EVENT | rwID_TEXTURE);
    if (texture != NULL) {
        texture->dict = NULL;
        texture->name[0] = '\0';
        texture->mask[0] = '\0';
        texture->raster = raster;
        texture->refCount = 1;
        texture->filterAddressing = 0;
        texture->filterAddressing = (texture->filterAddressing & ~rwTEXTUREADDRESSINGMASK) |
                                    (rwTEXTUREADDRESSWRAP << 8) | (rwTEXTUREADDRESSWRAP << 12);
        texture->filterAddressing =
            (texture->filterAddressing & ~rwTEXTUREFILTERMODEMASK) | rwFILTERNEAREST;
        _rwPluginRegistryInitObject(&textureTKList, texture);
    }
    return texture;
}

/* Frees a texture whose last reference was released, with its raster */
static inline RwBool TextureAnnihilate(RwTexture *texture) {
    /* The plugins see the texture referenced while they are deinitialized */
    texture->refCount++;
    _rwPluginRegistryDeInitObject(&textureTKList, texture);
    if (texture->dict != NULL) {
        rwLinkListRemoveLLLink(&texture->lInDictionary);
    }
    if (texture->raster != NULL) {
        RwRasterDestroy(texture->raster);
        texture->raster = NULL;
    }
    texture->refCount--;
    RwFreeListFree(RWTEXTUREGLOBAL(textureFreeList), texture);
    return TRUE;
}

/* Releases a reference to a texture; the last one destroys it and its raster */
RwBool RwTextureDestroy(RwTexture *texture) {
    RwBool result = TRUE;

    texture->refCount--;
    if (texture->refCount <= 0) {
        result = TextureAnnihilate(texture);
    }
    return result;
}

RwTexture *RwTextureSetName(RwTexture *texture, const RwChar *name) {
    TEXTURECOPYSTRING(texture->name, name, rwTEXTUREBASENAMELENGTH);
    return texture;
}

RwTexture *RwTextureSetMaskName(RwTexture *texture, const RwChar *maskName) {
    TEXTURECOPYSTRING(texture->mask, maskName, rwTEXTUREBASENAMELENGTH);
    return texture;
}

/* Moves a texture into a dictionary */
RwTexture *RwTexDictionaryAddTexture(RwTexDictionary *dict, RwTexture *texture) {
    if (texture->dict != NULL) {
        rwLinkListRemoveLLLink(&texture->lInDictionary);
    }
    texture->dict = dict;
    rwLinkListAddLLLink(&dict->texturesInDict, &texture->lInDictionary);
    return texture;
}

/* Whether two texture names are the same, ignoring case */
static inline RwBool StringCompare(const RwChar *cpA, const RwChar *cpB) {
    while (*cpA != '\0' && *cpB != '\0') {
        RwChar cA = *cpA;
        RwChar cB = *cpB;

        if (cA >= 'a' && cA <= 'z') {
            cA -= 'a' - 'A';
        }
        if (cB >= 'a' && cB <= 'z') {
            cB -= 'a' - 'A';
        }
        if (cA != cB) {
            return FALSE;
        }
        cpA++;
        cpB++;
    }
    if (*cpA == *cpB) {
        return TRUE;
    }
    return FALSE;
}

RwTexture *RwTexDictionaryFindNamedTexture(RwTexDictionary *dict, const RwChar *name) {
    RwLLLink *cur = dict->texturesInDict.link.next;
    RwLLLink *end = &dict->texturesInDict.link;

    for (; cur != end; cur = cur->next) {
        RwTexture *result = TEXTUREFROMDICTLINK(cur);

        /* name is an array inside the texture, so this test is always true; the original makes it */
        if (result->name != NULL && StringCompare(result->name, name)) {
            return result;
        }
    }
    return NULL;
}

RwTexDictionary *RwTexDictionarySetCurrent(RwTexDictionary *dict) {
    RWTEXTUREGLOBAL(currentTexDict) = dict;
    return dict;
}

RwTexDictionary *RwTexDictionaryGetCurrent(void) {
    return RWTEXTUREGLOBAL(currentTexDict);
}

RwBool RwTextureGenerateMipmapName(RwChar *name, RwChar *maskName, RwUInt8 mipLevel,
                                   RwInt32 format) {
    RwTextureCallBackMipmapName callBack = RWTEXTUREGLOBAL(mipmapNameCallBack);

    if (callBack != NULL) {
        return callBack(name, maskName, mipLevel, format);
    }
    return FALSE;
}

/* Reads a texture: one already found gains a reference, else it is read and joins the current
 * dictionary */
RwTexture *RwTextureRead(const RwChar *name, const RwChar *maskName) {
    RwTexture *result = RWTEXTUREGLOBAL(textureFindCallBack)(name);

    if (result != NULL) {
        result->refCount++;
        return result;
    }
    result = RWTEXTUREGLOBAL(textureReadCallBack)(name, maskName);
    if (result == NULL) {
        if (maskName != NULL) {
            RWERRORCORE((E_RW_READTEXMASK, name, maskName));
        } else {
            RWERRORCORE((E_RW_READTEXMASK, name, "(null)"));
        }
        return NULL;
    }
    if (RWTEXTUREGLOBAL(currentTexDict) != NULL) {
        RwTexDictionaryAddTexture(RWTEXTUREGLOBAL(currentTexDict), result);
    }
    return result;
}

RwInt32 RwTextureRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                                RwPluginObjectConstructor constructCB,
                                RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB) {
    return _rwPluginRegistryAddPlugin(&textureTKList, size, pluginID, constructCB, destructCB,
                                      copyCB);
}

RwBool RwTextureRasterGenerateMipmaps(RwRaster *raster, RwImage *image) {
    return RWTEXTUREGLOBAL(mipmapGenerationCallBack)(raster, image) != NULL;
}

/* (The free list block counts follow the unit's string literals in .sdata) */
static RwInt32 _rwTextureFreeListBlockSize = 128;     /* textures per free list block */
static RwInt32 _rwTextureFreeListPreallocBlocks = 1;  /* texture free list blocks to preallocate */
static RwInt32 _rwTexDictionaryFreeListBlockSize = 5; /* texture dictionaries per free list block */
/* texture dictionary free list blocks to preallocate */
static RwInt32 _rwTexDictionaryFreeListPreallocBlocks = 1;

/* Closes the texture module: the buffer at 0x24, the dictionary created on opening, and the free
 * lists */
void *_rwTextureClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (RWTEXTUREGLOBAL(field_0x24) != NULL) {
        RwFree(RWTEXTUREGLOBAL(field_0x24));
        RWTEXTUREGLOBAL(field_0x24) = NULL;
        RWTEXTUREGLOBAL(field_0x28) = 0;
    }
    if (RWTEXTUREGLOBAL(textureFreeList) != NULL && RWTEXTUREGLOBAL(texDictFreeList) != NULL) {
        RwLLLink *cur = RWTEXTUREGLOBAL(texDictList).link.next;
        RwLLLink *end = &RWTEXTUREGLOBAL(texDictList).link;

        /* only the dictionary created when the module was opened is removed here */
        while (cur != end) {
            RwTexDictionary *dict = DICTFROMLINK(cur);
            RwLLLink *next = cur->next;

            if (dict == dummyTexDict) {
                RwTexDictionaryDestroy(dummyTexDict);
                dummyTexDict = NULL;
                break;
            }
            cur = next;
        }
    }
    if (RWTEXTUREGLOBAL(textureFreeList) != NULL) {
        RwFreeListDestroy(RWTEXTUREGLOBAL(textureFreeList));
        RWTEXTUREGLOBAL(textureFreeList) = NULL;
    }
    if (RWTEXTUREGLOBAL(texDictFreeList) != NULL) {
        RwFreeListDestroy(RWTEXTUREGLOBAL(texDictFreeList));
        RWTEXTUREGLOBAL(texDictFreeList) = NULL;
    }
    textureModule.numInstances--;
    return instance;
}

/* Opens the texture module: its free lists, a dictionary that becomes the current one, and the
 * default read, find, mip level generation and mip level name callbacks */
void *_rwTextureOpen(void *instance, RwInt32 offset, RwInt32 size) {
    textureModule.globalsOffset = offset;
    RWTEXTUREGLOBAL(textureFreeList) = RwFreeListCreateAndPreallocateSpace(
        textureTKList.sizeOfStruct, _rwTextureFreeListBlockSize, 4,
        _rwTextureFreeListPreallocBlocks, &_rwTextureFreeList, rwMEMHINTDUR_GLOBAL | rwID_TEXTURE);
    if (RWTEXTUREGLOBAL(textureFreeList) == NULL) {
        return NULL;
    }
    RWTEXTUREGLOBAL(texDictFreeList) = RwFreeListCreateAndPreallocateSpace(
        texDictTKList.sizeOfStruct, _rwTexDictionaryFreeListBlockSize, 4,
        _rwTexDictionaryFreeListPreallocBlocks, &_rwTexDictionaryFreeList,
        rwMEMHINTDUR_GLOBAL | rwID_TEXTUREMODULE);
    if (RWTEXTUREGLOBAL(texDictFreeList) == NULL) {
        RwFreeListDestroy(RWTEXTUREGLOBAL(textureFreeList));
        RWTEXTUREGLOBAL(textureFreeList) = NULL;
        return NULL;
    }

    rwLinkListInitialize(&RWTEXTUREGLOBAL(texDictList));
    textureModule.numInstances++;

    dummyTexDict = RwTexDictionaryCreate();
    RWTEXTUREGLOBAL(currentTexDict) = dummyTexDict;
    if (RWTEXTUREGLOBAL(currentTexDict) == NULL) {
        RwFreeListDestroy(RWTEXTUREGLOBAL(texDictFreeList));
        RWTEXTUREGLOBAL(texDictFreeList) = NULL;
        RwFreeListDestroy(RWTEXTUREGLOBAL(textureFreeList));
        RWTEXTUREGLOBAL(textureFreeList) = NULL;
        return NULL;
    }

    RWTEXTUREGLOBAL(haveTexMipmaps) = FALSE;
    RWTEXTUREGLOBAL(generateTexMipmaps) = FALSE;
    RWTEXTUREGLOBAL(textureFindCallBack) = TextureDefaultFind;
    RWTEXTUREGLOBAL(textureReadCallBack) = TextureDefaultRead;
    RWTEXTUREGLOBAL(mipmapGenerationCallBack) = TextureRasterDefaultBuildMipmaps;
    RWTEXTUREGLOBAL(mipmapNameCallBack) = TextureDefaultMipmapName;
    RWTEXTUREGLOBAL(field_0x24) = NULL;
    RWTEXTUREGLOBAL(field_0x28) = 0;
    return instance;
}
