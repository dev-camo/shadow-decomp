/* RenderWare GameCube raster and image conversion: packing colors into the GameCube texel formats
 * and back, copying rasters into images and images into rasters (palettizing images with the
 * palette quantizer when a raster needs fewer bits), and finding the raster format and size for
 * an image. */
#include "rw/rpworld.h"

/* The largest raster side made from an image */
#define MAXRASTERSIZE 1024

/* Packs a color into a texel, and unpacks a texel into a color */
typedef RwUInt32 (*PixelPackFunc)(RwRGBA *color);
typedef void (*PixelUnpackFunc)(RwRGBA *color, RwUInt32 pixel);

/* The power of two at or below a value (as its exponent) */
RwInt32 _rwDlFindMSB(RwInt32 num) {
    RwInt32 pos = -1;

    while (num != 0) {
        num >>= 1;
        pos++;
    }
    return pos;
}

/* Packs a color into an opaque RGB5A3 texel (1555 with the alpha bit set) */
static RwUInt32 _rwDlConv8888To555(RwRGBA *pixIn) {
    RwUInt32 pixOut = 0x8000 | ((pixIn->red << 7) & 0x7C00) | ((pixIn->green << 2) & 0x03E0) |
                      ((pixIn->blue >> 3) & 0x001F);

    return pixOut;
}

/* Packs a color into an RGB565 texel */
static RwUInt32 _rwDlConv8888To565(RwRGBA *pixIn) {
    RwUInt32 pixOut = ((pixIn->red << 8) & 0xF800) | ((pixIn->green << 3) & 0x07E0) |
                      ((pixIn->blue >> 3) & 0x001F);

    return pixOut;
}

/* Packs a color into an RGB5A3 texel: opaque colors as 1555, the rest as 3444 */
static RwUInt32 _rwDlConv8888To555or3444(RwRGBA *pixIn) {
    RwUInt32 pixOut;

    if (pixIn->alpha != 0xFF) {
        pixOut = ((pixIn->alpha << 7) & 0x7000) | ((pixIn->red << 4) & 0x0F00) |
                 (pixIn->green & 0x00F0) | ((pixIn->blue >> 4) & 0x000F);
    } else {
        pixOut = _rwDlConv8888To555(pixIn);
    }
    return pixOut;
}

/* Packs a color into an opaque RGBA8 texel */
static RwUInt32 _rwDlConv8888ToDl888(RwRGBA *pixIn) {
    RwUInt32 pixOut = 0xFF000000 | (pixIn->red << 16) | (pixIn->green << 8) | pixIn->blue;

    return pixOut;
}

/* Packs a color into an RGBA8 texel */
static RwUInt32 _rwDlConv8888ToDl8888(RwRGBA *pixIn) {
    RwUInt32 pixOut = (pixIn->alpha << 24) | (pixIn->red << 16) | (pixIn->green << 8) | pixIn->blue;

    return pixOut;
}

/* Packs a color into a pixel of a raster format: pixelOut is the pixel, colIn the color and format
 * the format */
RwBool _rwDlRGBToPixel(void *pixelOut, void *colIn, RwInt32 format) {
    RwRGBA *rgba = (RwRGBA *)colIn;
    RwInt32 pixVal;

    //! @bug Nothing sets pixVal for rwRASTERFORMATLUM8 and for unknown formats, but the function
    //! stores it and returns TRUE.
#ifndef SHADOW_MATCHING
    pixVal = 0;
#endif
    switch (format & rwRASTERFORMATPIXELFORMATMASK) {
    case rwRASTERFORMATDEFAULT:
        /* The default format is the 565 one */
        if (!_rwDlRGBToPixel(&pixVal, colIn, rwRASTERFORMAT565)) {
            return FALSE;
        }
        break;
    case rwRASTERFORMATLUM8:
        RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMATLUM8 not yet supported"));
        break;
    case rwRASTERFORMAT1555:
    case rwRASTERFORMAT4444:
        pixVal = _rwDlConv8888To555or3444(rgba);
        break;
    case rwRASTERFORMAT555:
        pixVal = _rwDlConv8888To555(rgba);
        break;
    case rwRASTERFORMAT565:
        pixVal = _rwDlConv8888To565(rgba);
        break;
    case rwRASTERFORMAT8888:
        pixVal = _rwDlConv8888ToDl8888(rgba);
        break;
    case rwRASTERFORMAT888:
        pixVal = _rwDlConv8888ToDl888(rgba);
        break;
    default:
        RWERRORCORE((E_RW_INVRASTERFORMAT));
        break;
    }
    *(RwInt32 *)pixelOut = pixVal;
    return TRUE;
}

/* Unpacks an RGB5A3 texel stored with the alpha bit set (555) */
static void _rwDlConv555To8888(RwRGBA *pixOut, RwUInt32 pixIn) {
    pixOut->red = (pixIn >> 7) & 0xF8;
    pixOut->green = (pixIn >> 2) & 0xF8;
    pixOut->blue = (pixIn << 3) & 0xF8;
    pixOut->alpha = 0xFF;
}

/* Unpacks an RGB565 texel */
static void _rwDlConv565To8888(RwRGBA *pixOut, RwUInt32 pixIn) {
    pixOut->red = (pixIn >> 8) & 0xF8;
    pixOut->green = (pixIn >> 3) & 0xFC;
    pixOut->blue = (pixIn << 3) & 0xF8;
    pixOut->alpha = 0xFF;
}

/* Unpacks an RGB5A3 texel of a 1555 raster: a translucent texel's alpha is dropped */
static void _rwDlConv1555To8888(RwRGBA *pixOut, RwUInt32 pixIn) {
    if (pixIn & 0x8000) {
        pixOut->red = (pixIn >> 7) & 0xF8;
        pixOut->green = (pixIn >> 2) & 0xF8;
        pixOut->blue = (pixIn << 3) & 0xF8;
        pixOut->alpha = 0xFF;
    } else {
        pixOut->red = (pixIn >> 4) & 0xF0;
        pixOut->green = pixIn & 0xF0;
        pixOut->blue = (pixIn << 4) & 0xF0;
        pixOut->alpha = 0;
    }
}

/* Unpacks an RGB5A3 texel of a 4444 raster */
static void _rwDlConv4444To8888(RwRGBA *pixOut, RwUInt32 pixIn) {
    if (pixIn & 0x8000) {
        pixOut->red = (pixIn >> 7) & 0xF8;
        pixOut->green = (pixIn >> 2) & 0xF8;
        pixOut->blue = (pixIn << 3) & 0xF8;
        pixOut->alpha = 0xFF;
    } else {
        pixOut->red = (pixIn >> 4) & 0xF0;
        pixOut->green = pixIn & 0xF0;
        pixOut->blue = (pixIn << 4) & 0xF0;
        pixOut->alpha = (pixIn >> 7) & 0xE0;
    }
}

/* Unpacks an opaque RGBA8 texel */
static void _rwDlConvDl888To8888(RwRGBA *pixOut, RwUInt32 pixIn) {
    pixOut->alpha = 0xFF;
    pixOut->red = (pixIn >> 16) & 0xFF;
    pixOut->green = (pixIn >> 8) & 0xFF;
    pixOut->blue = pixIn & 0xFF;
}

/* Unpacks an RGBA8 texel */
static void _rwDlConvDl8888To8888(RwRGBA *pixOut, RwUInt32 pixIn) {
    pixOut->alpha = pixIn >> 24;
    pixOut->red = (pixIn >> 16) & 0xFF;
    pixOut->green = (pixIn >> 8) & 0xFF;
    pixOut->blue = pixIn & 0xFF;
}

/* Unpacks a pixel of a raster format into a color: rgbOut is the color, pixel the pixel and format
 * the format */
RwBool _rwDlPixelToRGB(void *rgbOut, void *pixel, RwInt32 format) {
    RwRGBA *rgba = (RwRGBA *)rgbOut;
    RwInt32 pixVal = *(RwInt32 *)pixel;

    switch (format & rwRASTERFORMATPIXELFORMATMASK) {
    case rwRASTERFORMATDEFAULT:
        /* The default format is the 565 one */
        if (!_rwDlPixelToRGB(rgbOut, pixel, rwRASTERFORMAT565)) {
            return FALSE;
        }
        break;
    case rwRASTERFORMATLUM8:
        RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMATLUM8 not yet supported"));
        break;
    case rwRASTERFORMAT555:
        _rwDlConv555To8888(rgba, pixVal);
        break;
    case rwRASTERFORMAT1555:
        _rwDlConv1555To8888(rgba, pixVal);
        break;
    case rwRASTERFORMAT565:
        _rwDlConv565To8888(rgba, pixVal);
        break;
    case rwRASTERFORMAT4444:
        _rwDlConv4444To8888(rgba, pixVal);
        break;
    case rwRASTERFORMAT888:
        _rwDlConvDl888To8888(rgba, pixVal);
        break;
    case rwRASTERFORMAT8888:
        _rwDlConvDl8888To8888(rgba, pixVal);
        break;
    default:
        RWERRORCORE((E_RW_INVRASTERFORMAT));
        break;
    }
    return TRUE;
}

/* The unpacking function of a raster's pixel format */
static PixelUnpackFunc _rwDlSelectUnconvertFn(RwInt32 format) {
    PixelUnpackFunc result = NULL;

    switch (format & rwRASTERFORMATPIXELFORMATMASK) {
    case rwRASTERFORMATLUM8:
        RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMATLUM8 not yet supported"));
        break;
    case rwRASTERFORMAT555:
        result = _rwDlConv555To8888;
        break;
    case rwRASTERFORMAT565:
        result = _rwDlConv565To8888;
        break;
    case rwRASTERFORMAT1555:
        result = _rwDlConv1555To8888;
        break;
    case rwRASTERFORMAT4444:
        result = _rwDlConv4444To8888;
        break;
    case rwRASTERFORMAT8888:
        result = _rwDlConvDl8888To8888;
        break;
    case rwRASTERFORMAT888:
        result = _rwDlConvDl888To8888;
        break;
    default:
        RWERRORCORE((E_RW_INVRASTERFORMAT));
        break;
    }
    return result;
}

/* Copies a locked raster into a 4-bit image: only 4-bit rasters can be */
static void _rwDlImage4GetFromRaster(RwImage *image, RwRaster *raster) {
    PixelUnpackFunc unConvFn = _rwDlSelectUnconvertFn(RwRasterGetFormat(raster));

    switch (raster->depth) {
    case 4: {
        RwInt32 y;

        for (y = 0; y < 16; y++) {
            RwUInt16 paletteEntry = ((RwUInt16 *)raster->palette)[y];

            unConvFn(&image->palette[y], paletteEntry);
        }
        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwUInt8 *srcPixel;
            RwUInt8 *dstPixel;

            dstPixel = image->cpPixels + image->stride * y;
            srcPixel = raster->cpPixels + raster->stride * y;
            for (x = 0; x < raster->width; x += 2) {
                dstPixel[0] = (*srcPixel >> 4) & 0xF;
                dstPixel[1] = *srcPixel & 0xF;
                srcPixel++;
                dstPixel += 2;
            }
        }
        break;
    }
    case 8:
    case 16:
    case 32:
        RWERRORCORE((E_RW_DEBUGMESSAGE,
                     "Conversion from 8/16/32bit rasters to 4bit images is not supported"));
        break;
    case 24:
    default:
        RWERRORCORE((E_RW_INVRASTERDEPTH));
        break;
    }
}

/* Copies a locked raster into an 8-bit image: only 4- and 8-bit rasters can be */
static void _rwDlImage8GetFromRaster(RwImage *image, RwRaster *raster) {
    PixelUnpackFunc unConvFn = _rwDlSelectUnconvertFn(RwRasterGetFormat(raster));

    switch (raster->depth) {
    case 4: {
        RwInt32 y;

        for (y = 0; y < 16; y++) {
            RwUInt16 paletteEntry = ((RwUInt16 *)raster->palette)[y];

            unConvFn(&image->palette[y], paletteEntry);
        }
        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwUInt8 *srcPixel;
            RwUInt8 *dstPixel;

            dstPixel = image->cpPixels + image->stride * y;
            srcPixel = raster->cpPixels + raster->stride * y;
            for (x = 0; x < raster->width; x += 2) {
                dstPixel[0] = (*srcPixel >> 4) & 0xF;
                dstPixel[1] = *srcPixel & 0xF;
                srcPixel++;
                dstPixel += 2;
            }
        }
        break;
    }
    case 8: {
        RwInt32 y;

        for (y = 0; y < 256; y++) {
            RwUInt16 paletteEntry = ((RwUInt16 *)raster->palette)[y];

            unConvFn(&image->palette[y], paletteEntry);
        }
        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwUInt8 *srcPixel;
            RwUInt8 *dstPixel;

            srcPixel = raster->cpPixels + raster->stride * y;
            dstPixel = image->cpPixels + image->stride * y;
            for (x = 0; x < raster->width; x++) {
                *dstPixel = *srcPixel;
                dstPixel++;
                srcPixel++;
            }
        }
        break;
    }
    case 16:
    case 32:
        RWERRORCORE((E_RW_DEBUGMESSAGE,
                     "Conversion from 16/32bit rasters to 8bit images is not supported"));
        break;
    case 24:
    default:
        RWERRORCORE((E_RW_INVRASTERDEPTH));
        break;
    }
}

/* Copies a locked raster into a 32-bit image */
static void _rwDlImage32GetFromRaster(RwImage *image, RwRaster *raster) {
    PixelUnpackFunc unConvFn = _rwDlSelectUnconvertFn(RwRasterGetFormat(raster));

    switch (raster->depth) {
    case 4: {
        RwInt32 y;
        RwRGBA palette[16];

        for (y = 0; y < 16; y++) {
            RwUInt16 paletteEntry = ((RwUInt16 *)raster->palette)[y];

            unConvFn(&palette[y], paletteEntry);
        }
        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwUInt8 *srcPixel;
            RwRGBA *dstPixel;

            dstPixel = (RwRGBA *)(image->cpPixels + image->stride * y);
            srcPixel = raster->cpPixels + raster->stride * y;
            for (x = 0; x < raster->width; x += 2) {
                dstPixel[0] = palette[(*srcPixel >> 4) & 0xF];
                dstPixel[1] = palette[*srcPixel & 0xF];
                srcPixel++;
                dstPixel += 2;
            }
        }
        break;
    }
    case 8: {
        RwInt32 y;
        RwRGBA palette[256];

        for (y = 0; y < 256; y++) {
            RwUInt16 paletteEntry = ((RwUInt16 *)raster->palette)[y];

            unConvFn(&palette[y], paletteEntry);
        }
        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwUInt8 *srcPixel = raster->cpPixels + raster->stride * y;
            RwRGBA *dstPixel = (RwRGBA *)(image->cpPixels + image->stride * y);

            for (x = 0; x < raster->width; x++) {
                *dstPixel = palette[*srcPixel];
                dstPixel++;
                srcPixel++;
            }
        }
        break;
    }
    case 16: {
        RwInt32 j;

        for (j = 0; j < raster->height; j++) {
            RwInt32 i;
            RwUInt16 *srcPixel = (RwUInt16 *)(raster->cpPixels + raster->stride * j);
            RwRGBA *dstPixel = (RwRGBA *)(image->cpPixels + image->stride * j);

            for (i = 0; i < raster->width; i++) {
                unConvFn(dstPixel, *srcPixel);
                dstPixel++;
                srcPixel++;
            }
        }
        break;
    }
    case 24:
        RWERRORCORE((E_RW_INVRASTERDEPTH));
        break;
    case 32: {
        RwInt32 y;

        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwUInt32 *srcPixel = (RwUInt32 *)(raster->cpPixels + raster->stride * y);
            RwRGBA *dstPixel = (RwRGBA *)(image->cpPixels + image->stride * y);

            for (x = 0; x < raster->width; x++) {
                unConvFn(dstPixel, *srcPixel);
                dstPixel++;
                srcPixel++;
            }
        }
        break;
    }
    default:
        RWERRORCORE((E_RW_INVRASTERDEPTH));
        break;
    }
}

/* Copies a raster into an image, locking the raster and its palette for reading when they are not
 * locked: imageIn is the image and rasterIn the raster */
RwBool _rwDlImageGetFromRaster(void *imageIn, void *rasterIn, RwInt32 numIn) {
    RwImage *image = (RwImage *)imageIn;
    RwRaster *raster = (RwRaster *)rasterIn;
    RwInt32 format;
    RwBool rasterLocked = FALSE;
    RwBool paletteLocked = FALSE;

    if (!(raster->privateFlags & rwRASTERPIXELLOCKEDREAD)) {
        RwRasterLock(raster, 0, rwRASTERLOCKREAD);
        rasterLocked = TRUE;
    }
    format = RwRasterGetFormat(raster);
    if ((format & rwRASTERFORMATPALMASK) && !(raster->privateFlags & rwRASTERPALETTELOCKEDREAD)) {
        RwRasterLockPalette(raster, rwRASTERLOCKREAD);
        paletteLocked = TRUE;
    }

    switch (image->depth) {
    case 4:
        _rwDlImage4GetFromRaster(image, raster);
        break;
    case 8:
        _rwDlImage8GetFromRaster(image, raster);
        break;
    case 32:
        _rwDlImage32GetFromRaster(image, raster);
        break;
    default:
        RWERRORCORE((E_RW_INVIMAGEDEPTH));
        break;
    }

    if (paletteLocked == TRUE) {
        RwRasterUnlockPalette(raster);
    }
    if (rasterLocked == TRUE) {
        RwRasterUnlock(raster);
    }
    return TRUE;
}

/* The packing function of a raster's pixel format */
static PixelPackFunc _rwDlSelectConvertFn(RwRaster *raster) {
    PixelPackFunc convFn = NULL;

    switch (RwRasterGetFormat(raster) & rwRASTERFORMATPIXELFORMATMASK) {
    case rwRASTERFORMATLUM8:
        RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMATLUM8 not yet supported"));
        break;
    case rwRASTERFORMAT555:
        convFn = _rwDlConv8888To555;
        break;
    case rwRASTERFORMAT565:
        convFn = _rwDlConv8888To565;
        break;
    case rwRASTERFORMAT1555:
    case rwRASTERFORMAT4444:
        convFn = _rwDlConv8888To555or3444;
        break;
    case rwRASTERFORMAT888:
        convFn = _rwDlConv8888ToDl888;
        break;
    case rwRASTERFORMAT8888:
        convFn = _rwDlConv8888ToDl8888;
        break;
    default:
        RWERRORCORE((E_RW_INVRASTERFORMAT));
        break;
    }
    return convFn;
}

/* A palettized copy of an image, with pixels of the given depth */
static RwImage *_rwDolphinPalettizeImage(RwImage *srcImage, RwInt32 depth) {
    RwPalQuant palQuant;
    RwImage *palImage = RwImageCreate(srcImage->width, srcImage->height, depth);

    if (palImage == NULL) {
        return NULL;
    }
    RwImageAllocatePixels(palImage);
    if (!RwPalQuantInit(&palQuant)) {
        return NULL;
    }
    RwPalQuantAddImage(&palQuant, srcImage, 1.0f);
    RwPalQuantResolvePalette(palImage->palette, 1 << depth, &palQuant);
    RwPalQuantMatchImage(palImage->cpPixels, palImage->stride, palImage->depth, FALSE, &palQuant,
                         srcImage);
    RwPalQuantTerm(&palQuant);
    return palImage;
}

/* Copies an image into a locked 4-bit raster, palettizing 8- and 32-bit images; the palette is
 * written when the locked mip level is the first */
static void _rwDlRasterPalletized4SetFromImage(RwRaster *raster, RwImage *image) {
    RwGameCubeRasterExtension *rasExt =
        RWPLUGINOFFSET(RwGameCubeRasterExtension, raster->parent, _RwGameCubeRasterExtOffset);
    PixelPackFunc convFn = _rwDlSelectConvertFn(raster);

    switch (image->depth) {
    case 4: {
        RwInt32 y;

        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwUInt8 *srcPixel = image->cpPixels + image->stride * y;
            RwUInt8 *dstPixel = raster->cpPixels + raster->stride * y;

            for (x = 0; x < raster->width; x += 2) {
                *dstPixel = ((srcPixel[0] & 0xF) << 4) | (srcPixel[1] & 0xF);
                srcPixel += 2;
                dstPixel++;
            }
        }
        if (rasExt->lockedMipLevel == 0) {
            RwInt32 x;
            RwUInt16 *palette = (RwUInt16 *)raster->palette;

            for (x = 0; x < 16; x++) {
                palette[x] = convFn(&image->palette[x]);
            }
        }
        break;
    }
    case 8:
    case 32: {
        RwImage *palImage = _rwDolphinPalettizeImage(image, raster->depth);

        if (palImage != NULL) {
            _rwDlRasterPalletized4SetFromImage(raster, palImage);
            RwImageDestroy(palImage);
        }
        break;
    }
    default:
        RWERRORCORE((E_RW_INVIMAGEDEPTH));
        break;
    }
}

/* Copies an image into a locked 8-bit raster, palettizing 32-bit images */
static void _rwDlRasterPalletized8SetFromImage(RwRaster *raster, RwImage *image) {
    PixelPackFunc convFn = _rwDlSelectConvertFn(raster);

    switch (image->depth) {
    case 4:
    case 8: {
        RwInt32 y;
        RwGameCubeRasterExtension *rasExt =
            RWPLUGINOFFSET(RwGameCubeRasterExtension, raster->parent, _RwGameCubeRasterExtOffset);

        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwUInt8 *srcPixel = image->cpPixels + image->stride * y;
            RwUInt8 *dstPixel = raster->cpPixels + raster->stride * y;

            for (x = 0; x < raster->width; x++) {
                *dstPixel = *srcPixel;
                dstPixel++;
                srcPixel++;
            }
        }
        if (rasExt->lockedMipLevel == 0) {
            RwInt32 x;
            RwUInt16 *palette = (RwUInt16 *)raster->palette;

            for (x = 0; x < (1 << image->depth); x++) {
                palette[x] = convFn(&image->palette[x]);
            }
        }
        break;
    }
    case 32: {
        RwImage *palImage = _rwDolphinPalettizeImage(image, raster->depth);

        if (palImage != NULL) {
            _rwDlRasterPalletized8SetFromImage(raster, palImage);
            RwImageDestroy(palImage);
        }
        break;
    }
    default:
        RWERRORCORE((E_RW_INVIMAGEDEPTH));
        break;
    }
}

/* Copies an image into a locked 16-bit raster */
static void _rwDlRaster16SetFromImage(RwRaster *raster, RwImage *image) {
    PixelPackFunc convFn = _rwDlSelectConvertFn(raster);

    switch (image->depth) {
    case 4:
    case 8: {
        RwInt32 y;
        RwUInt16 palette[256];

        for (y = 0; y < (1 << image->depth); y++) {
            palette[y] = convFn(&image->palette[y]);
        }
        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwUInt8 *srcPixel = image->cpPixels + image->stride * y;
            RwUInt16 *dstPixel = (RwUInt16 *)(raster->cpPixels + raster->stride * y);

            for (x = 0; x < raster->width; x++) {
                *dstPixel = palette[*srcPixel];
                dstPixel++;
                srcPixel++;
            }
        }
        break;
    }
    case 32: {
        RwInt32 y;

        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwRGBA *srcPixel = (RwRGBA *)(image->cpPixels + image->stride * y);
            RwUInt16 *dstPixel = (RwUInt16 *)(raster->cpPixels + raster->stride * y);

            for (x = 0; x < raster->width; x++) {
                *dstPixel = convFn(srcPixel);
                dstPixel++;
                srcPixel++;
            }
        }
        break;
    }
    default:
        RWERRORCORE((E_RW_INVIMAGEDEPTH));
        break;
    }
}

/* Copies an image into a locked 32-bit raster */
static void _rwDlRaster32SetFromImage(RwRaster *raster, RwImage *image) {
    PixelPackFunc convFn = _rwDlSelectConvertFn(raster);

    switch (image->depth) {
    case 4:
    case 8: {
        RwInt32 y;
        RwUInt32 palette[256];

        for (y = 0; y < (1 << image->depth); y++) {
            palette[y] = convFn(&image->palette[y]);
        }
        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwUInt8 *srcPixel = image->cpPixels + image->stride * y;
            RwUInt32 *dstPixel = (RwUInt32 *)(raster->cpPixels + raster->stride * y);

            for (x = 0; x < raster->width; x++) {
                *dstPixel = palette[*srcPixel];
                dstPixel++;
                srcPixel++;
            }
        }
        break;
    }
    case 32: {
        RwInt32 y;

        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwRGBA *srcPixel = (RwRGBA *)(image->cpPixels + image->stride * y);
            RwUInt32 *dstPixel = (RwUInt32 *)(raster->cpPixels + raster->stride * y);

            for (x = 0; x < raster->width; x++) {
                *dstPixel = convFn(srcPixel);
                dstPixel++;
                srcPixel++;
            }
        }
        break;
    }
    default:
        RWERRORCORE((E_RW_INVIMAGEDEPTH));
        break;
    }
}

/* Copies an image into a raster, locking the raster and its palette for writing when they are not
 * locked: imageIn is the image; returns FALSE when a lock fails */
RwBool _rwDlRasterSetFromImage(void *rasterIn, void *imageIn, RwInt32 numIn) {
    RwImage *image = (RwImage *)imageIn;
    RwRaster *raster = (RwRaster *)rasterIn;
    RwInt32 format = RwRasterGetFormat(raster);
    RwBool rasterLocked = FALSE;
    RwBool paletteLocked = FALSE;

    if (raster->privateFlags & rwRASTERPIXELLOCKEDWRITE) {
        rasterLocked = TRUE;
    }
    if (!rasterLocked && RwRasterLock(raster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH) == NULL) {
        return FALSE;
    }

    format &= rwRASTERFORMATPALMASK;
    if (format != 0) {
        if (raster->privateFlags & rwRASTERPALETTELOCKEDWRITE) {
            paletteLocked = TRUE;
        }
        if (!paletteLocked &&
            RwRasterLockPalette(raster, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH) == NULL) {
            return FALSE;
        }
    }

    switch (raster->depth) {
    case 4:
        _rwDlRasterPalletized4SetFromImage(raster, image);
        break;
    case 8:
        _rwDlRasterPalletized8SetFromImage(raster, image);
        break;
    case 16:
        _rwDlRaster16SetFromImage(raster, image);
        break;
    case 24:
        RWERRORCORE((E_RW_INVRASTERDEPTH));
        break;
    case 32:
        _rwDlRaster32SetFromImage(raster, image);
        break;
    default:
        RWERRORCORE((E_RW_INVRASTERDEPTH));
        break;
    }

    if (format != 0 && !paletteLocked) {
        RwRasterUnlockPalette(raster);
    }
    if (!rasterLocked) {
        RwRasterUnlock(raster);
    }
    return TRUE;
}

/* The raster format that suits an image's colors: 4444 when any alpha is between 0x10 and 0xFE,
 * otherwise 1555 when any color is translucent and 565 when all are opaque, palettized for 4- and
 * 8-bit images */
static RwUInt32 _rwDlImageFindFormat(RwImage *image) {
    RwInt32 depth = image->depth;
    RwUInt32 format;
    RwBool mask = FALSE;

    if (depth == 4 || depth == 8) {
        RwInt32 width = image->width;
        RwInt32 height = image->height;
        RwInt32 y;
        RwUInt8 *cpIn = image->cpPixels;
        RwRGBA *rpPal = image->palette;

        for (y = 0; y < height; y++) {
            RwInt32 x;
            RwUInt8 *cpInCur = cpIn;

            for (x = 0; x < width; x++) {
                if (rpPal[*cpInCur].alpha != 0xFF) {
                    mask = TRUE;
                    if (rpPal[*cpInCur].alpha > 0xF) {
                        format = rwRASTERFORMAT4444;
                        if (depth == 4) {
                            format |= rwRASTERFORMATPAL4;
                        } else {
                            format |= rwRASTERFORMATPAL8;
                        }
                        return format;
                    }
                }
                cpInCur++;
            }
            cpIn += image->stride;
        }
    } else {
        RwInt32 width = image->width;
        RwInt32 height = image->height;
        RwInt32 y;
        RwUInt8 *cpIn = image->cpPixels;

        for (y = 0; y < height; y++) {
            RwInt32 x;
            RwRGBA *rpInCur = (RwRGBA *)cpIn;

            for (x = 0; x < width; x++) {
                if (rpInCur->alpha != 0xFF) {
                    mask = TRUE;
                    if (rpInCur->alpha > 0xF) {
                        return rwRASTERFORMAT4444;
                    }
                }
                rpInCur++;
            }
            cpIn += image->stride;
        }
    }

    format = mask ? rwRASTERFORMAT1555 : rwRASTERFORMAT565;
    if (depth == 4) {
        format |= rwRASTERFORMATPAL4;
    } else if (depth == 8) {
        format |= rwRASTERFORMATPAL8;
    }
    return format;
}

/* Sets a raster's type, size and format for an image: rasterIn is the raster, imageIn the image and
 * flags the raster type and format flags; returns FALSE for an unsupported type */
RwBool _rwDlImageFindRasterFormat(void *rasterIn, void *imageIn, RwInt32 flags) {
    RwRaster *raster = (RwRaster *)rasterIn;
    RwImage *image = (RwImage *)imageIn;
    RwInt32 format;

    raster->cType = flags & rwRASTERTYPEMASK;
    raster->depth = 0;
    switch (flags & rwRASTERTYPEMASK) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE:
        raster->width = (image->width > MAXRASTERSIZE) ? MAXRASTERSIZE : image->width;
        raster->height = (image->height > MAXRASTERSIZE) ? MAXRASTERSIZE : image->height;
        if (flags & rwRASTERFORMATMIPMAP) {
            raster->width = 1 << _rwDlFindMSB(raster->width);
            raster->height = 1 << _rwDlFindMSB(raster->height);
        }
        format = _rwDlImageFindFormat(image);
        raster->cFormat =
            (format | (flags & (rwRASTERFORMATMIPMAP | rwRASTERFORMATAUTOMIPMAP))) >> 8;
        return TRUE;
    case rwRASTERTYPEZBUFFER:
    case rwRASTERTYPECAMERA:
        raster->cFormat = 0;
        raster->width = image->width;
        raster->height = image->height;
        return TRUE;
    default:
        RWERRORCORE((E_RW_INVRASTERFORMAT));
        return FALSE;
    }
}
