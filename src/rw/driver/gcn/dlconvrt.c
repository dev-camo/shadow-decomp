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
RwInt32 _rwDlFindMSB(RwInt32 value) {
    RwInt32 exponent = -1;

    while (value != 0) {
        value >>= 1;
        exponent++;
    }
    return exponent;
}

/* Packs a color into an opaque RGB5A3 texel (1555 with the alpha bit set) */
static RwUInt32 _rwDlConv8888To555(RwRGBA *color) {
    return 0x8000 | ((color->red << 7) & 0x7C00) | ((color->green << 2) & 0x03E0) |
           ((color->blue >> 3) & 0x001F);
}

/* Packs a color into an RGB565 texel */
static RwUInt32 _rwDlConv8888To565(RwRGBA *color) {
    return ((color->red << 8) & 0xF800) | ((color->green << 3) & 0x07E0) |
           ((color->blue >> 3) & 0x001F);
}

/* Packs a color into an RGB5A3 texel: opaque colors as 1555, the rest as 3444 */
static RwUInt32 _rwDlConv8888To555or3444(RwRGBA *color) {
    if (color->alpha != 0xFF) {
        return ((color->alpha << 7) & 0x7000) | ((color->red << 4) & 0x0F00) |
               (color->green & 0x00F0) | ((color->blue >> 4) & 0x000F);
    }
    return _rwDlConv8888To555(color);
}

/* Packs a color into an opaque RGBA8 texel */
static RwUInt32 _rwDlConv8888ToDl888(RwRGBA *color) {
    return 0xFF000000 | (color->red << 16) | (color->green << 8) | color->blue;
}

/* Packs a color into an RGBA8 texel */
static RwUInt32 _rwDlConv8888ToDl8888(RwRGBA *color) {
    return (color->alpha << 24) | (color->red << 16) | (color->green << 8) | color->blue;
}

/* Packs a color into a pixel of a raster format: out is the pixel, inOut the color and numIn the
 * format */
RwBool _rwDlRGBToPixel(void *out, void *inOut, RwInt32 numIn) {
    RwRGBA *color = (RwRGBA *)inOut;
    RwUInt32 pixel;

    switch (numIn & rwRASTERFORMATPIXELFORMATMASK) {
    case rwRASTERFORMATDEFAULT:
        /* The default format is the 565 one */
        if (!_rwDlRGBToPixel(&pixel, inOut, rwRASTERFORMAT565)) {
            return FALSE;
        }
        break;
    case rwRASTERFORMATLUM8:
        RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMATLUM8 not yet supported"));
        break;
    case rwRASTERFORMAT1555:
    case rwRASTERFORMAT4444:
        pixel = _rwDlConv8888To555or3444(color);
        break;
    case rwRASTERFORMAT555:
        pixel = _rwDlConv8888To555(color);
        break;
    case rwRASTERFORMAT565:
        pixel = _rwDlConv8888To565(color);
        break;
    case rwRASTERFORMAT8888:
        pixel = _rwDlConv8888ToDl8888(color);
        break;
    case rwRASTERFORMAT888:
        pixel = _rwDlConv8888ToDl888(color);
        break;
    default:
        RWERRORCORE((E_RW_INVRASTERFORMAT));
        break;
    }
    *(RwUInt32 *)out = pixel;
    return TRUE;
}

/* Unpacks an RGB5A3 texel stored with the alpha bit set (555) */
static void _rwDlConv555To8888(RwRGBA *color, RwUInt32 pixel) {
    color->red = (pixel >> 7) & 0xF8;
    color->green = (pixel >> 2) & 0xF8;
    color->blue = (pixel << 3) & 0xF8;
    color->alpha = 0xFF;
}

/* Unpacks an RGB565 texel */
static void _rwDlConv565To8888(RwRGBA *color, RwUInt32 pixel) {
    color->red = (pixel >> 8) & 0xF8;
    color->green = (pixel >> 3) & 0xFC;
    color->blue = (pixel << 3) & 0xF8;
    color->alpha = 0xFF;
}

/* Unpacks an RGB5A3 texel of a 1555 raster: a translucent texel's alpha is dropped */
static void _rwDlConv1555To8888(RwRGBA *color, RwUInt32 pixel) {
    if (pixel & 0x8000) {
        color->red = (pixel >> 7) & 0xF8;
        color->green = (pixel >> 2) & 0xF8;
        color->blue = (pixel << 3) & 0xF8;
        color->alpha = 0xFF;
    } else {
        color->red = (pixel >> 4) & 0xF0;
        color->green = pixel & 0xF0;
        color->blue = (pixel << 4) & 0xF0;
        color->alpha = 0;
    }
}

/* Unpacks an RGB5A3 texel of a 4444 raster */
static void _rwDlConv4444To8888(RwRGBA *color, RwUInt32 pixel) {
    if (pixel & 0x8000) {
        color->red = (pixel >> 7) & 0xF8;
        color->green = (pixel >> 2) & 0xF8;
        color->blue = (pixel << 3) & 0xF8;
        color->alpha = 0xFF;
    } else {
        color->red = (pixel >> 4) & 0xF0;
        color->green = pixel & 0xF0;
        color->blue = (pixel << 4) & 0xF0;
        color->alpha = (pixel >> 7) & 0xE0;
    }
}

/* Unpacks an opaque RGBA8 texel */
static void _rwDlConvDl888To8888(RwRGBA *color, RwUInt32 pixel) {
    color->alpha = 0xFF;
    color->red = (pixel >> 16) & 0xFF;
    color->green = (pixel >> 8) & 0xFF;
    color->blue = pixel & 0xFF;
}

/* Unpacks an RGBA8 texel */
static void _rwDlConvDl8888To8888(RwRGBA *color, RwUInt32 pixel) {
    color->alpha = pixel >> 24;
    color->red = (pixel >> 16) & 0xFF;
    color->green = (pixel >> 8) & 0xFF;
    color->blue = pixel & 0xFF;
}

/* Unpacks a pixel of a raster format into a color: out is the color, inOut the pixel and numIn the
 * format */
RwBool _rwDlPixelToRGB(void *out, void *inOut, RwInt32 numIn) {
    RwRGBA *color = (RwRGBA *)out;
    RwUInt32 pixel = *(RwUInt32 *)inOut;

    switch (numIn & rwRASTERFORMATPIXELFORMATMASK) {
    case rwRASTERFORMATDEFAULT:
        /* The default format is the 565 one */
        if (!_rwDlPixelToRGB(out, inOut, rwRASTERFORMAT565)) {
            return FALSE;
        }
        break;
    case rwRASTERFORMATLUM8:
        RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMATLUM8 not yet supported"));
        break;
    case rwRASTERFORMAT555:
        _rwDlConv555To8888(color, pixel);
        break;
    case rwRASTERFORMAT1555:
        _rwDlConv1555To8888(color, pixel);
        break;
    case rwRASTERFORMAT565:
        _rwDlConv565To8888(color, pixel);
        break;
    case rwRASTERFORMAT4444:
        _rwDlConv4444To8888(color, pixel);
        break;
    case rwRASTERFORMAT888:
        _rwDlConvDl888To8888(color, pixel);
        break;
    case rwRASTERFORMAT8888:
        _rwDlConvDl8888To8888(color, pixel);
        break;
    default:
        RWERRORCORE((E_RW_INVRASTERFORMAT));
        break;
    }
    return TRUE;
}

/* The unpacking function of a raster's pixel format */
static inline PixelUnpackFunc _rwDlSelectUnconvertFn(RwRaster *raster) {
    PixelUnpackFunc unpack = NULL;

    switch (RwRasterGetFormat(raster) & rwRASTERFORMATPIXELFORMATMASK) {
    case rwRASTERFORMATLUM8:
        RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMATLUM8 not yet supported"));
        break;
    case rwRASTERFORMAT555:
        unpack = _rwDlConv555To8888;
        break;
    case rwRASTERFORMAT565:
        unpack = _rwDlConv565To8888;
        break;
    case rwRASTERFORMAT1555:
        unpack = _rwDlConv1555To8888;
        break;
    case rwRASTERFORMAT4444:
        unpack = _rwDlConv4444To8888;
        break;
    case rwRASTERFORMAT8888:
        unpack = _rwDlConvDl8888To8888;
        break;
    case rwRASTERFORMAT888:
        unpack = _rwDlConvDl888To8888;
        break;
    default:
        RWERRORCORE((E_RW_INVRASTERFORMAT));
        break;
    }
    return unpack;
}

/* The packing function of a raster's pixel format */
static inline PixelPackFunc _rwDlSelectConvertFn(RwRaster *raster) {
    PixelPackFunc pack = NULL;

    switch (RwRasterGetFormat(raster) & rwRASTERFORMATPIXELFORMATMASK) {
    case rwRASTERFORMATLUM8:
        RWERRORCORE((E_RW_DEBUGMESSAGE, "rwRASTERFORMATLUM8 not yet supported"));
        break;
    case rwRASTERFORMAT555:
        pack = _rwDlConv8888To555;
        break;
    case rwRASTERFORMAT565:
        pack = _rwDlConv8888To565;
        break;
    case rwRASTERFORMAT1555:
    case rwRASTERFORMAT4444:
        pack = _rwDlConv8888To555or3444;
        break;
    case rwRASTERFORMAT888:
        pack = _rwDlConv8888ToDl888;
        break;
    case rwRASTERFORMAT8888:
        pack = _rwDlConv8888ToDl8888;
        break;
    default:
        RWERRORCORE((E_RW_INVRASTERFORMAT));
        break;
    }
    return pack;
}

/* Copies a locked raster into a 4-bit image: only 4-bit rasters can be */
static void _rwDlImage4GetFromRaster(RwImage *image, RwRaster *raster) {
    PixelUnpackFunc unpack = _rwDlSelectUnconvertFn(raster);

    switch (raster->depth) {
    case 4: {
        RwInt32 i;
        RwInt32 y;

        for (i = 0; i < 16; i++) {
            unpack(&image->palette[i], ((RwUInt16 *)raster->palette)[i]);
        }
        for (y = 0; y < raster->height; y++) {
            RwUInt8 *destination = image->cpPixels + image->stride * y;
            RwUInt8 *source = raster->cpPixels + raster->stride * y;
            RwInt32 x;

            for (x = 0; x < raster->width; x += 2) {
                destination[0] = (*source >> 4) & 0xF;
                destination[1] = *source & 0xF;
                source++;
                destination += 2;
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
    PixelUnpackFunc unpack = _rwDlSelectUnconvertFn(raster);

    switch (raster->depth) {
    case 4: {
        RwInt32 i;
        RwInt32 y;

        for (i = 0; i < 16; i++) {
            unpack(&image->palette[i], ((RwUInt16 *)raster->palette)[i]);
        }
        for (y = 0; y < raster->height; y++) {
            RwUInt8 *destination = image->cpPixels + image->stride * y;
            RwUInt8 *source = raster->cpPixels + raster->stride * y;
            RwInt32 x;

            for (x = 0; x < raster->width; x += 2) {
                destination[0] = (*source >> 4) & 0xF;
                destination[1] = *source & 0xF;
                source++;
                destination += 2;
            }
        }
        break;
    }
    case 8: {
        RwInt32 i;
        RwInt32 y;

        for (i = 0; i < 256; i++) {
            unpack(&image->palette[i], ((RwUInt16 *)raster->palette)[i]);
        }
        for (y = 0; y < raster->height; y++) {
            RwUInt8 *source = raster->cpPixels + raster->stride * y;
            RwUInt8 *destination = image->cpPixels + image->stride * y;
            RwInt32 x;

            for (x = 0; x < raster->width; x++) {
                *destination = *source;
                destination++;
                source++;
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
    PixelUnpackFunc unpack = _rwDlSelectUnconvertFn(raster);
    RwRGBA palette256[256];
    RwRGBA palette16[16];

    switch (raster->depth) {
    case 4: {
        RwInt32 i;
        RwInt32 y;

        for (i = 0; i < 16; i++) {
            unpack(&palette16[i], ((RwUInt16 *)raster->palette)[i]);
        }
        for (y = 0; y < raster->height; y++) {
            RwRGBA *destination = (RwRGBA *)(image->cpPixels + image->stride * y);
            RwUInt8 *source = raster->cpPixels + raster->stride * y;
            RwInt32 x;

            for (x = 0; x < raster->width; x += 2) {
                destination[0] = palette16[(*source >> 4) & 0xF];
                destination[1] = palette16[*source & 0xF];
                source++;
                destination += 2;
            }
        }
        break;
    }
    case 8: {
        RwInt32 i;
        RwInt32 y;

        for (i = 0; i < 256; i++) {
            unpack(&palette256[i], ((RwUInt16 *)raster->palette)[i]);
        }
        for (y = 0; y < raster->height; y++) {
            RwUInt8 *source = raster->cpPixels + raster->stride * y;
            RwRGBA *destination = (RwRGBA *)(image->cpPixels + image->stride * y);
            RwInt32 x;

            for (x = 0; x < raster->width; x++) {
                *destination = palette256[*source];
                destination++;
                source++;
            }
        }
        break;
    }
    case 16: {
        RwInt32 y;

        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwUInt16 *source = (RwUInt16 *)(raster->cpPixels + raster->stride * y);
            RwRGBA *destination = (RwRGBA *)(image->cpPixels + image->stride * y);

            for (x = 0; x < raster->width; x++) {
                unpack(destination, *source);
                destination++;
                source++;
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
            RwUInt32 *source = (RwUInt32 *)(raster->cpPixels + raster->stride * y);
            RwRGBA *destination = (RwRGBA *)(image->cpPixels + image->stride * y);

            for (x = 0; x < raster->width; x++) {
                unpack(destination, *source);
                destination++;
                source++;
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
 * locked: out is the image and inOut the raster */
RwBool _rwDlImageGetFromRaster(void *out, void *inOut, RwInt32 numIn) {
    RwImage *image = (RwImage *)out;
    RwRaster *raster = (RwRaster *)inOut;
    RwBool unlockPixels = FALSE;
    RwBool unlockPalette = FALSE;

    if (!(raster->privateFlags & rwRASTERPIXELLOCKEDREAD)) {
        RwRasterLock(raster, 0, rwRASTERLOCKREAD);
        unlockPixels = TRUE;
    }
    if ((RwRasterGetFormat(raster) & rwRASTERFORMATPALMASK) &&
        !(raster->privateFlags & rwRASTERPALETTELOCKEDREAD)) {
        RwRasterLockPalette(raster, rwRASTERLOCKREAD);
        unlockPalette = TRUE;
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

    if (unlockPalette == TRUE) {
        RwRasterUnlockPalette(raster);
    }
    if (unlockPixels == TRUE) {
        RwRasterUnlock(raster);
    }
    return TRUE;
}

/* A palettized copy of an image, with pixels of the given depth */
static RwImage *_rwDolphinPalettizeImage(RwImage *image, RwInt32 depth) {
    RwPalQuant palQuant;
    RwImage *palettized = RwImageCreate(image->width, image->height, depth);

    if (palettized == NULL) {
        return NULL;
    }
    RwImageAllocatePixels(palettized);
    if (!RwPalQuantInit(&palQuant)) {
        return NULL;
    }
    RwPalQuantAddImage(&palQuant, image, 1.0f);
    RwPalQuantResolvePalette(palettized->palette, 1 << depth, &palQuant);
    RwPalQuantMatchImage(palettized->cpPixels, palettized->stride, palettized->depth, FALSE,
                         &palQuant, image);
    RwPalQuantTerm(&palQuant);
    return palettized;
}

/* Copies an image into a locked 4-bit raster, palettizing 8- and 32-bit images; the palette is
 * written when the locked mip level is the first */
static void _rwDlRasterPalletized4SetFromImage(RwRaster *raster, RwImage *image) {
    RwGameCubeRasterExtension *rasterExt =
        RWPLUGINOFFSET(RwGameCubeRasterExtension, raster->parent, _RwGameCubeRasterExtOffset);
    PixelPackFunc pack = _rwDlSelectConvertFn(raster);

    switch (image->depth) {
    case 4: {
        RwInt32 y;

        for (y = 0; y < raster->height; y++) {
            RwUInt8 *source = image->cpPixels + image->stride * y;
            RwUInt8 *destination = raster->cpPixels + raster->stride * y;
            RwInt32 x;

            for (x = 0; x < raster->width; x += 2) {
                *destination = ((source[0] & 0xF) << 4) | (source[1] & 0xF);
                source += 2;
                destination++;
            }
        }
        if (rasterExt->lockedMipLevel == 0) {
            RwUInt16 *palette = (RwUInt16 *)raster->palette;
            RwInt32 i;

            for (i = 0; i < 16; i++) {
                palette[i] = pack(&image->palette[i]);
            }
        }
        break;
    }
    case 8:
    case 32: {
        RwImage *palettized = _rwDolphinPalettizeImage(image, raster->depth);

        if (palettized != NULL) {
            _rwDlRasterPalletized4SetFromImage(raster, palettized);
            RwImageDestroy(palettized);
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
    PixelPackFunc pack = _rwDlSelectConvertFn(raster);

    switch (image->depth) {
    case 4:
    case 8: {
        RwInt32 y;
        RwGameCubeRasterExtension *rasterExt =
            RWPLUGINOFFSET(RwGameCubeRasterExtension, raster->parent, _RwGameCubeRasterExtOffset);

        for (y = 0; y < raster->height; y++) {
            RwUInt8 *source = image->cpPixels + image->stride * y;
            RwUInt8 *destination = raster->cpPixels + raster->stride * y;
            RwInt32 x;

            for (x = 0; x < raster->width; x++) {
                *destination = *source;
                destination++;
                source++;
            }
        }
        if (rasterExt->lockedMipLevel == 0) {
            RwUInt16 *palette = (RwUInt16 *)raster->palette;
            RwInt32 i;

            for (i = 0; i < (1 << image->depth); i++) {
                palette[i] = pack(&image->palette[i]);
            }
        }
        break;
    }
    case 32: {
        RwImage *palettized = _rwDolphinPalettizeImage(image, raster->depth);

        if (palettized != NULL) {
            _rwDlRasterPalletized8SetFromImage(raster, palettized);
            RwImageDestroy(palettized);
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
    PixelPackFunc pack = _rwDlSelectConvertFn(raster);
    RwUInt16 palette[256];

    switch (image->depth) {
    case 4:
    case 8: {
        RwInt32 i;
        RwInt32 y;

        for (i = 0; i < (1 << image->depth); i++) {
            palette[i] = pack(&image->palette[i]);
        }
        for (y = 0; y < raster->height; y++) {
            RwUInt8 *source = image->cpPixels + image->stride * y;
            RwUInt16 *destination = (RwUInt16 *)(raster->cpPixels + raster->stride * y);
            RwInt32 x;

            for (x = 0; x < raster->width; x++) {
                *destination = palette[*source];
                destination++;
                source++;
            }
        }
        break;
    }
    case 32: {
        RwInt32 y;

        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwRGBA *source = (RwRGBA *)(image->cpPixels + image->stride * y);
            RwUInt16 *destination = (RwUInt16 *)(raster->cpPixels + raster->stride * y);

            for (x = 0; x < raster->width; x++) {
                *destination = pack(source);
                destination++;
                source++;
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
    PixelPackFunc pack = _rwDlSelectConvertFn(raster);
    RwUInt32 palette[256];

    switch (image->depth) {
    case 4:
    case 8: {
        RwInt32 i;
        RwInt32 y;

        for (i = 0; i < (1 << image->depth); i++) {
            palette[i] = pack(&image->palette[i]);
        }
        for (y = 0; y < raster->height; y++) {
            RwUInt8 *source = image->cpPixels + image->stride * y;
            RwUInt32 *destination = (RwUInt32 *)(raster->cpPixels + raster->stride * y);
            RwInt32 x;

            for (x = 0; x < raster->width; x++) {
                *destination = palette[*source];
                destination++;
                source++;
            }
        }
        break;
    }
    case 32: {
        RwInt32 y;

        for (y = 0; y < raster->height; y++) {
            RwInt32 x;
            RwRGBA *source = (RwRGBA *)(image->cpPixels + image->stride * y);
            RwUInt32 *destination = (RwUInt32 *)(raster->cpPixels + raster->stride * y);

            for (x = 0; x < raster->width; x++) {
                *destination = pack(source);
                destination++;
                source++;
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
 * locked: inOut is the image; returns FALSE when a lock fails */
RwBool _rwDlRasterSetFromImage(void *out, void *inOut, RwInt32 numIn) {
    RwRaster *raster = (RwRaster *)out;
    RwInt32 format = RwRasterGetFormat(raster);
    RwImage *image = (RwImage *)inOut;
    RwBool pixelsLocked = FALSE;
    RwBool paletteLocked = FALSE;

    if (raster->privateFlags & rwRASTERPIXELLOCKEDWRITE) {
        pixelsLocked = TRUE;
    }
    if (!pixelsLocked && RwRasterLock(raster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH) == NULL) {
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
    if (!pixelsLocked) {
        RwRasterUnlock(raster);
    }
    return TRUE;
}

/* The raster format that suits an image's colors: 4444 when any alpha is between 0x10 and 0xFE,
 * otherwise 1555 when any color is translucent and 565 when all are opaque, palettized for 4- and
 * 8-bit images */
static RwInt32 _rwDlImageFindFormat(RwImage *image) {
    RwInt32 depth = image->depth;
    RwBool translucent = FALSE;
    RwInt32 format;

    if (depth == 4 || depth == 8) {
        RwInt32 width = image->width;
        RwInt32 height = image->height;
        RwInt32 y;
        RwUInt8 *row = image->cpPixels;
        RwRGBA *palette = image->palette;

        for (y = 0; y < height; y++) {
            RwUInt8 *pixel = row;
            RwInt32 x;

            for (x = 0; x < width; x++) {
                RwUInt8 alpha = palette[*pixel].alpha;

                if (alpha != 0xFF) {
                    translucent = TRUE;
                    if (alpha > 0xF) {
                        format = rwRASTERFORMAT4444;
                        if (depth == 4) {
                            format |= rwRASTERFORMATPAL4;
                        } else {
                            format |= rwRASTERFORMATPAL8;
                        }
                        return format;
                    }
                }
                pixel++;
            }
            row += image->stride;
        }
    } else {
        RwInt32 width = image->width;
        RwInt32 height = image->height;
        RwInt32 y;
        RwUInt8 *row = image->cpPixels;

        for (y = 0; y < height; y++) {
            RwRGBA *pixel = (RwRGBA *)row;
            RwInt32 x;

            for (x = 0; x < width; x++) {
                RwUInt8 alpha = pixel->alpha;

                if (alpha != 0xFF) {
                    translucent = TRUE;
                    if (alpha > 0xF) {
                        return rwRASTERFORMAT4444;
                    }
                }
                pixel++;
            }
            row += image->stride;
        }
    }

    format = translucent ? rwRASTERFORMAT1555 : rwRASTERFORMAT565;
    if (depth == 4) {
        format |= rwRASTERFORMATPAL4;
    } else if (depth == 8) {
        format |= rwRASTERFORMATPAL8;
    }
    return format;
}

/* Sets a raster's type, size and format for an image: out is the raster, inOut the image and numIn
 * the raster type and format flags; returns FALSE for an unsupported type */
RwBool _rwDlImageFindRasterFormat(void *out, void *inOut, RwInt32 numIn) {
    RwRaster *raster = (RwRaster *)out;
    RwImage *image = (RwImage *)inOut;
    RwInt32 type = numIn & rwRASTERTYPEMASK;

    raster->cType = type;
    raster->depth = 0;
    switch (type) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE: {
        RwInt32 format;

        raster->width = (image->width > MAXRASTERSIZE) ? MAXRASTERSIZE : image->width;
        raster->height = (image->height > MAXRASTERSIZE) ? MAXRASTERSIZE : image->height;
        if (numIn & rwRASTERFORMATMIPMAP) {
            raster->width = 1 << _rwDlFindMSB(raster->width);
            raster->height = 1 << _rwDlFindMSB(raster->height);
        }
        format = _rwDlImageFindFormat(image);
        raster->cFormat =
            (format | (numIn & (rwRASTERFORMATMIPMAP | rwRASTERFORMATAUTOMIPMAP))) >> 8;
        return TRUE;
    }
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
