/* RenderWare images: the image module, creating and destroying images and their pixels, masks,
 * copying and converting pixels, registering image file formats, reading images along the image
 * path, and gamma correction. */
#include "rw/rwcore.h"
#include <math.h>
#include <string.h>
#include "layout_check.h"

/* The longest image file extension, with its terminator */
#define rwIMAGEEXTENSIONLENGTH 20

/* An image file format: its extensions and how its files are read and written (0x34 bytes) */
typedef struct rwImageFormat {
    /* 0x00 */ RwChar lcExtension[rwIMAGEEXTENSIONLENGTH]; /* in lower case */
    /* 0x14 */ RwChar ucExtension[rwIMAGEEXTENSIONLENGTH]; /* in upper case */
    /* 0x28 */ RwImage *(*readImage)(const RwChar *imageName);
    /* 0x2C */ RwImage *(*writeImage)(RwImage *image, const RwChar *imageName);
    /* 0x30 */ struct rwImageFormat *nextFormat;
} rwImageFormat;
CHECK_SIZEOF(rwImageFormat, 0x34);

/* The engine globals of the image module (0x220 bytes) */
typedef struct rwImageGlobals {
    /* 0x000 */ RwFreeList *imageFreeList;
    /* 0x004 */ RwChar *imagePath; /* the directories images are looked for in, ';' separated */
    /* 0x008 */ RwInt32 imagePathSize;
    /* 0x00C */ RwUInt8 gammaTable[256];
    /* 0x10C */ RwUInt8 invGammaTable[256];
    /* 0x20C */ RwReal gammaVal;
    /* 0x210 */ RwUInt8 *scratchMem; /* where file paths are built */
    /* 0x214 */ RwInt32 scratchMemSize;
    /* 0x218 */ RwFreeList *imageFormatFreeList;
    /* 0x21C */ rwImageFormat *imageFormats;
} rwImageGlobals;
CHECK_SIZEOF(rwImageGlobals, 0x220);

#define RWIMAGEGLOBAL(var)                                                                         \
    (RWPLUGINOFFSET(rwImageGlobals, RwEngineInstance, imageModule.globalsOffset)->var)

/* A function called with each file path tried for a file name; it returns NULL to stop */
typedef RwChar *(*ImagePathCallBack)(RwChar *path, void *data);

/* What reading an image along the image path uses and finds */
typedef struct _imageReadData {
    RwImage *(*readImage)(const RwChar *imageName);
    RwImage *image;
} _imageReadData;
CHECK_SIZEOF(_imageReadData, 0x8);

/* The image plugin registry */
static RwPluginRegistry imageTKList = {sizeof(RwImage), sizeof(RwImage), 0, 0, NULL, NULL};

static RwFreeList _rwImageFreeList;
static RwFreeList _rwImageFormatFreeList;

static RwInt32 _rwImageFreeListBlockSize = 128; /* images, and image formats, per free list block */
static RwInt32 _rwImageFreeListPreallocBlocks = 1; /* image free list blocks to preallocate */
/* image format free list blocks to preallocate */
static RwInt32 _rwImageFormatFreeListPreallocBlocks = 1;

static RwModuleInfo imageModule;

/* Opens the image module: its free lists, the empty image path, a gamma of 1 and the scratch
 * memory paths are built in */
void *_rwImageOpen(void *instance, RwInt32 offset, RwInt32 size) {
    imageModule.globalsOffset = offset;
    RWIMAGEGLOBAL(imageFreeList) = RwFreeListCreateAndPreallocateSpace(
        imageTKList.sizeOfStruct, _rwImageFreeListBlockSize, 4, _rwImageFreeListPreallocBlocks,
        &_rwImageFreeList, rwMEMHINTDUR_GLOBAL | rwID_IMAGE);
    if (RWIMAGEGLOBAL(imageFreeList) == NULL) {
        return NULL;
    }

    RWIMAGEGLOBAL(imageFormatFreeList) = RwFreeListCreateAndPreallocateSpace(
        sizeof(rwImageFormat), _rwImageFreeListBlockSize, 4, _rwImageFormatFreeListPreallocBlocks,
        &_rwImageFormatFreeList, rwMEMHINTDUR_GLOBAL | rwID_IMAGEMODULE);
    if (RWIMAGEGLOBAL(imageFormatFreeList) == NULL) {
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFreeList));
        RWIMAGEGLOBAL(imageFreeList) = NULL;
        return NULL;
    }

    RWIMAGEGLOBAL(imagePathSize) = 256;
    RWIMAGEGLOBAL(imagePath) =
        (RwChar *)RwMalloc(RWIMAGEGLOBAL(imagePathSize),
                           rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_GLOBAL | rwID_IMAGEMODULE);
    if (RWIMAGEGLOBAL(imagePath) == NULL) {
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFormatFreeList));
        RWIMAGEGLOBAL(imageFormatFreeList) = NULL;
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFreeList));
        RWIMAGEGLOBAL(imageFreeList) = NULL;
        return NULL;
    }
    RWIMAGEGLOBAL(imagePath)[0] = '\0';

    imageModule.numInstances++;
    RwImageSetGamma(1.0f);
    RWIMAGEGLOBAL(imageFormats) = NULL;

    RWIMAGEGLOBAL(scratchMemSize) = 256;
    RWIMAGEGLOBAL(scratchMem) = (RwUInt8 *)RwMalloc(
        RWIMAGEGLOBAL(scratchMemSize), rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_GLOBAL | rwID_IMAGE);
    if (RWIMAGEGLOBAL(scratchMem) == NULL) {
        RwFree(RWIMAGEGLOBAL(imagePath));
        RWIMAGEGLOBAL(imagePath) = NULL;
        RWIMAGEGLOBAL(imagePathSize) = 0;
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFormatFreeList));
        RWIMAGEGLOBAL(imageFormatFreeList) = NULL;
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFreeList));
        RWIMAGEGLOBAL(imageFreeList) = NULL;
        return NULL;
    }
    return instance;
}

/* Closes the image module: the scratch memory, the image path, the registered formats and the
 * free lists */
void *_rwImageClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (RWIMAGEGLOBAL(scratchMem) != NULL) {
        RwFree(RWIMAGEGLOBAL(scratchMem));
        RWIMAGEGLOBAL(scratchMem) = NULL;
        RWIMAGEGLOBAL(scratchMemSize) = 0;
    }
    if (RWIMAGEGLOBAL(imagePath) != NULL) {
        RwFree(RWIMAGEGLOBAL(imagePath));
        RWIMAGEGLOBAL(imagePath) = NULL;
        RWIMAGEGLOBAL(imagePathSize) = 0;
    }

    while (RWIMAGEGLOBAL(imageFormats) != NULL) {
        rwImageFormat *formatToDestroy = RWIMAGEGLOBAL(imageFormats);

        RWIMAGEGLOBAL(imageFormats) = formatToDestroy->nextFormat;
        RwFreeListFree(RWIMAGEGLOBAL(imageFormatFreeList), formatToDestroy);
    }

    if (RWIMAGEGLOBAL(imageFormatFreeList) != NULL) {
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFormatFreeList));
        RWIMAGEGLOBAL(imageFormatFreeList) = NULL;
    }
    if (RWIMAGEGLOBAL(imageFreeList) != NULL) {
        RwFreeListDestroy(RWIMAGEGLOBAL(imageFreeList));
        RWIMAGEGLOBAL(imageFreeList) = NULL;
    }
    imageModule.numInstances--;
    return instance;
}

/* The scratch memory, grown to at least size bytes; NULL when it cannot grow */
static RwUInt8 *ImageGetScratchMem(RwInt32 size) {
    if (size > RWIMAGEGLOBAL(scratchMemSize)) {
        RwUInt8 *newBuf;

        if (RWIMAGEGLOBAL(scratchMem) != NULL) {
            newBuf =
                (RwUInt8 *)RwRealloc(RWIMAGEGLOBAL(scratchMem), size,
                                     rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_GLOBAL | rwID_IMAGE);
        } else {
            newBuf = (RwUInt8 *)RwMalloc(size, rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_GLOBAL |
                                                   rwID_IMAGE);
        }
        if (newBuf == NULL) {
            RWERRORCORE((E_RW_NOMEM, size));
            return NULL;
        }
        RWIMAGEGLOBAL(scratchMem) = newBuf;
        RWIMAGEGLOBAL(scratchMemSize) = size;
    }
    return RWIMAGEGLOBAL(scratchMem);
}

/* Gamma corrects colors through the gamma table; alpha is kept */
void _rwImageGammaCorrectArrayOfRGBA(RwRGBA *rgbaOut, RwRGBA *rgbaIn, RwInt32 numEls) {
    RwUInt8 *gammaTab = RWIMAGEGLOBAL(gammaTable);

    while (numEls--) {
        rgbaOut->red = gammaTab[rgbaIn->red];
        rgbaOut->green = gammaTab[rgbaIn->green];
        rgbaOut->blue = gammaTab[rgbaIn->blue];
        rgbaOut->alpha = rgbaIn->alpha;
        rgbaOut++;
        rgbaIn++;
    }
}

/* Creates an image without pixels */
RwImage *RwImageCreate(RwInt32 width, RwInt32 height, RwInt32 depth) {
    RwImage *image;

    image =
        (RwImage *)RwFreeListAlloc(RWIMAGEGLOBAL(imageFreeList), rwMEMHINTDUR_EVENT | rwID_IMAGE);
    if (image == NULL) {
        return NULL;
    }
    image->width = width;
    image->height = height;
    image->depth = depth;
    image->cpPixels = NULL;
    image->palette = NULL;
    image->flags = 0;
    _rwPluginRegistryInitObject(&imageTKList, image);
    return image;
}

RwBool RwImageDestroy(RwImage *image) {
    if (image->flags & rwIMAGEALLOCATED) {
        RwImageFreePixels(image);
    }
    _rwPluginRegistryDeInitObject(&imageTKList, image);
    RwFreeListFree(RWIMAGEGLOBAL(imageFreeList), image);
    return TRUE;
}

/* Allocates an image's pixels, with rows padded to 4 bytes, and a palette after them for a 4 or
 * 8-bit image */
RwImage *RwImageAllocatePixels(RwImage *image) {
    RwUInt32 imageDepth = image->depth;
    RwBool imagePalette;
    RwUInt32 paletteSize;
    RwUInt32 pixelsSize;
    RwUInt32 totalSize;

    imagePalette = imageDepth == 4 || imageDepth == 8;
    paletteSize = imagePalette ? (1 << imageDepth) * sizeof(RwRGBA) : 0;

    image->stride = (image->depth + 7) >> 3;
    image->stride *= image->width;
    image->stride = (image->stride + 3) & ~3;
    pixelsSize = image->stride * image->height;
    totalSize = pixelsSize + paletteSize;

    image->cpPixels = (RwUInt8 *)RwMalloc(totalSize, rwMEMHINTDUR_EVENT | rwID_IMAGE);
    if (image->cpPixels == NULL) {
        RWERRORCORE((E_RW_NOMEM, totalSize));
        return NULL;
    }
    image->palette = imagePalette ? (RwRGBA *)(image->cpPixels + pixelsSize) : NULL;
    image->flags |= rwIMAGEALLOCATED;
    return image;
}

RwImage *RwImageFreePixels(RwImage *image) {
    RwFree(image->cpPixels);
    image->cpPixels = NULL;
    image->palette = NULL;
    image->flags &= ~rwIMAGEALLOCATED;
    return image;
}

RwImage *RwImageMakeMask(RwImage *image) {
    RwInt32 i;

    switch (image->depth) {
    case 4:
    case 8: {
        RwInt32 palSize = 1 << image->depth;
        RwRGBA *rpPal = image->palette;

        for (i = 0; i < palSize; i++) {
            RwInt32 nOpacity = rpPal[i].red;

            if (rpPal[i].green > nOpacity) {
                nOpacity = rpPal[i].green;
            }
            if (rpPal[i].blue > nOpacity) {
                nOpacity = rpPal[i].blue;
            }
            rpPal[i].alpha = (RwUInt8)nOpacity;
        }
        break;
    }
    case 32: {
        RwUInt8 *cpSpan = image->cpPixels;

        for (i = 0; i < image->height; i++) {
            RwInt32 j;

            for (j = 0; j < image->width; j++) {
                RwRGBA *rpCur = &((RwRGBA *)cpSpan)[j];
                RwInt32 nOpacity = rpCur->red;

                if (rpCur->green > nOpacity) {
                    nOpacity = rpCur->green;
                }
                if (rpCur->blue > nOpacity) {
                    nOpacity = rpCur->blue;
                }
                rpCur->alpha = (RwUInt8)nOpacity;
            }
            cpSpan += image->stride;
        }
        break;
    }
    }
    return image;
}

/* Sets an image's alpha from a mask of the same size. A 4 or 8-bit image becomes 32-bit first. */
RwImage *RwImageApplyMask(RwImage *image, const RwImage *mask) {
    if (image->width != mask->width || image->height != mask->height) {
        RWERRORCORE((E_RW_INVIMAGESIZE));
        return NULL;
    }

    switch (image->depth) {
    case 4:
    case 8: {
        RwImage *tempImage;

        /* keep a copy of the image, turn it into a 32-bit one and copy the pixels back */
        tempImage = RwImageCreate(image->width, image->height, image->depth);
        if (tempImage == NULL) {
            return NULL;
        }
        if (RwImageAllocatePixels(tempImage) == NULL) {
            RwImageDestroy(tempImage);
            return NULL;
        }
        RwImageCopy(tempImage, image);
        if (image->flags & rwIMAGEALLOCATED) {
            RwImageFreePixels(image);
        }
        image->depth = 32;
        RwImageAllocatePixels(image);
        RwImageCopy(image, tempImage);
        RwImageFreePixels(tempImage);
        RwImageDestroy(tempImage);
    }
        /* fall through: the image is now 32-bit */
    case 32: {
        RwInt32 i;
        RwInt32 j;
        const RwUInt8 *cpSrc = mask->cpPixels;
        const RwRGBA *rpPal = mask->palette;
        RwUInt8 *cpDst = image->cpPixels;

        for (i = 0; i < image->height; i++) {
            RwRGBA *dstRGB = (RwRGBA *)cpDst;

            switch (mask->depth) {
            case 4:
            case 8: {
                const RwUInt8 *srcInd = cpSrc;

                for (j = 0; j < image->width; j++) {
                    dstRGB->alpha = rpPal[*srcInd].alpha;
                    srcInd++;
                    dstRGB++;
                }
                break;
            }
            case 32: {
                const RwRGBA *srcRGB = (const RwRGBA *)cpSrc;

                for (j = 0; j < image->width; j++) {
                    dstRGB->alpha = srcRGB->alpha;
                    srcRGB++;
                    dstRGB++;
                }
                break;
            }
            }
            cpSrc += mask->stride;
            cpDst += image->stride;
        }
        break;
    }
    default:
        RWERRORCORE((E_RW_INVIMAGEFORMAT));
        return NULL;
    }
    return image;
}

/* Sets the image path: directories separated by ';' */
const RwChar *RwImageSetPath(const RwChar *path) {
    RwInt32 size = rwstrlen(path) + 1;

    if (size > RWIMAGEGLOBAL(imagePathSize)) {
        RwChar *newPath =
            (RwChar *)RwRealloc(RWIMAGEGLOBAL(imagePath), size,
                                rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_GLOBAL | rwID_IMAGEMODULE);

        if (newPath == NULL) {
            RWERRORCORE((E_RW_NOMEM, size));
            return NULL;
        }
        RWIMAGEGLOBAL(imagePath) = newPath;
        RWIMAGEGLOBAL(imagePathSize) = size;
    }
    memcpy(RWIMAGEGLOBAL(imagePath), path, size);
    return path;
}

/* Calls a function with the paths of a file name: the name itself when it is absolute or there is
 * no image path, else the name in each directory of the image path until the function returns
 * NULL. extraBytes is room left after the name. Returns NULL when out of memory, else the name. */
static const RwChar *ImagePathForAllFullNames(const RwChar *filename, RwInt32 extraBytes,
                                              ImagePathCallBack callBack, void *data) {
    RwInt32 pathsize;
    RwChar *fullname;
    const RwChar *pathElement = RWIMAGEGLOBAL(imagePath);

    if (_rwpathisabsolute(filename) || pathElement == NULL || pathElement[0] == '\0') {
        pathsize = rwstrlen(filename) + extraBytes;
        fullname = (RwChar *)ImageGetScratchMem(pathsize);
        if (fullname == NULL) {
            return NULL;
        }
        rwstrcpy(fullname, filename);
        callBack(fullname, data);
    } else {
        while (pathElement != NULL && pathElement[0] != '\0') {
            const RwChar *nextPathElement;
            RwInt32 pathElementLength;

            /* The original looks for the separator twice */
            rwstrchr(pathElement, ';');
            nextPathElement = rwstrchr(pathElement, ';');
            if (nextPathElement != NULL) {
                pathElementLength = nextPathElement - pathElement;
                nextPathElement++;
            } else {
                pathElementLength = rwstrlen(pathElement);
            }

            pathsize = pathElementLength + rwstrlen(filename) + extraBytes;
            fullname = (RwChar *)ImageGetScratchMem(pathsize);
            if (fullname == NULL) {
                return NULL;
            }
            memcpy(fullname, pathElement, pathElementLength);
            rwstrcpy(fullname + pathElementLength, filename);
            if (callBack(fullname, data) == NULL) {
                return filename;
            }
            pathElement = nextPathElement;
        }
    }
    return filename;
}

/* Reads the image at a path that exists; stops when it is read */
static RwChar *ImageAttempRead(RwChar *pathname, void *data) {
    _imageReadData *imageData = (_imageReadData *)data;

    if (RwFexist(pathname)) {
        imageData->image = imageData->readImage(pathname);
        if (imageData->image != NULL) {
            return NULL;
        }
    }
    return pathname;
}

/* Reads an image with the format registered for its extension, along the image path. */
RwImage *RwImageRead(const RwChar *imageName) {
    const RwChar *lastSeparator;
    const RwChar *testSeparator;
    const RwChar *extender;

    /* The extension is looked for after the last drive or directory separator */
    lastSeparator = imageName;

    testSeparator = rwstrrchr(lastSeparator, ':');
    lastSeparator = (testSeparator != NULL) ? testSeparator : lastSeparator;

    testSeparator = rwstrrchr(lastSeparator, '/');
    lastSeparator = (testSeparator != NULL) ? testSeparator : lastSeparator;

    testSeparator = rwstrrchr(lastSeparator, '\\');
    lastSeparator = (testSeparator != NULL) ? testSeparator : lastSeparator;

    extender = rwstrrchr(lastSeparator, '.');
    if (extender != NULL) {
        rwImageFormat *imageFormat = RWIMAGEGLOBAL(imageFormats);

        while (imageFormat != NULL) {
            if (rwstrcmp(imageFormat->lcExtension, extender) == 0 ||
                rwstrcmp(imageFormat->ucExtension, extender) == 0) {
                if (imageFormat->readImage != NULL) {
                    _imageReadData imageData;

                    imageData.readImage = imageFormat->readImage;
                    imageData.image = NULL;
                    ImagePathForAllFullNames(imageName, 5, ImageAttempRead, &imageData);
                    return imageData.image;
                }
                return NULL;
            }
            imageFormat = imageFormat->nextFormat;
        }
        /* No format is registered for the extension */
        return NULL;
    }
    return NULL;
}

/* Looks for a file at a path with each registered extension; stops at the first that exists and
 * returns that extension through data */
static RwChar *ImageDetermineExtender(RwChar *pathname, void *data) {
    const RwChar **extender = (const RwChar **)data;
    rwImageFormat *imageFormat;
    RwChar *extPos = pathname + rwstrlen(pathname);

    for (imageFormat = RWIMAGEGLOBAL(imageFormats); imageFormat != NULL;
         imageFormat = imageFormat->nextFormat) {
        rwstrcpy(extPos, imageFormat->lcExtension);
        if (RwFexist(pathname)) {
            *extender = imageFormat->lcExtension;
            return NULL;
        }
        rwstrcpy(extPos, imageFormat->ucExtension);
        if (RwFexist(pathname)) {
            *extender = imageFormat->ucExtension;
            return NULL;
        }
    }
    return pathname;
}

const RwChar *RwImageFindFileType(const RwChar *imageName) {
    const RwChar *extender = NULL;

    ImagePathForAllFullNames(imageName, rwIMAGEEXTENSIONLENGTH, ImageDetermineExtender, &extender);
    return extender;
}

/* Registers the functions that read and write image files with an extension, adding the format
 * if the extension is new; a NULL function keeps the one already registered. Retail strips it, and
 * nothing else adds to imageFormats, so retail registers no format and reading an image by
 * extension finds none. The E3 2005 prototype (G9SJ8P) has it at 0x803EC7E4, where its
 * initialisation code registers readers for "bmp" and "png". */
RwBool RwImageRegisterImageFormat(const RwChar *extension,
                                  RwImage *(*imageRead)(const RwChar *imageName),
                                  RwImage *(*imageWrite)(RwImage *image, const RwChar *imageName)) {
    rwImageFormat *format;
    rwImageFormat *current;
    RwChar lowerCaseExtension[rwIMAGEEXTENSIONLENGTH];

    lowerCaseExtension[0] = '.';
    rwstrncpy(&lowerCaseExtension[1], extension, rwIMAGEEXTENSIONLENGTH - 2);
    lowerCaseExtension[rwIMAGEEXTENSIONLENGTH - 1] = '\0';
    rwstrlwr(lowerCaseExtension);

    format = NULL;
    current = RWIMAGEGLOBAL(imageFormats);
    while (current != NULL && format == NULL) {
        if (rwstrcmp(current->lcExtension, lowerCaseExtension) == 0) {
            format = current;
        } else {
            current = current->nextFormat;
        }
    }

    if (format == NULL) {
        format = (rwImageFormat *)RwFreeListAlloc(RWIMAGEGLOBAL(imageFormatFreeList),
                                                  rwMEMHINTDUR_EVENT | rwID_IMAGEMODULE);
        if (format == NULL) {
            return FALSE;
        }
        memcpy(format->lcExtension, lowerCaseExtension, rwIMAGEEXTENSIONLENGTH);
        format->ucExtension[0] = '.';
        rwstrncpy(&format->ucExtension[1], extension, rwIMAGEEXTENSIONLENGTH - 2);
        format->ucExtension[rwIMAGEEXTENSIONLENGTH - 1] = '\0';
        rwstrupr(format->ucExtension);
        format->readImage = NULL;
        format->writeImage = NULL;
        format->nextFormat = RWIMAGEGLOBAL(imageFormats);
        RWIMAGEGLOBAL(imageFormats) = format;
    }

    if (imageRead != NULL) {
        format->readImage = imageRead;
    }
    if (imageWrite != NULL) {
        format->writeImage = imageWrite;
    }
    return TRUE;
}

/* Reads an image and, when a mask is named, sets its alpha from the mask's brightest components */
RwImage *RwImageReadMaskedImage(const RwChar *imageName, const RwChar *maskName) {
    RwImage *image = RwImageRead(imageName);

    if (image != NULL) {
        if (maskName != NULL && maskName[0] != '\0') {
            RwImage *mask = RwImageRead(maskName);

            if (mask == NULL) {
                RwImageDestroy(image);
                return NULL;
            }
            if (RwImageMakeMask(mask) == NULL) {
                RwImageDestroy(image);
                RwImageDestroy(mask);
                return NULL;
            }
            if (RwImageApplyMask(image, mask) == NULL) {
                RwImageDestroy(image);
                RwImageDestroy(mask);
                return NULL;
            }
            RwImageDestroy(mask);
        }
        return image;
    }
    return NULL;
}

RwRGBA *RwRGBASetFromPixel(RwRGBA *rgbOut, RwUInt32 pixelValue, RwInt32 rasterFormat) {
    RwUInt32 nInPixel = pixelValue;

    RwEngineInstance->stdFunc[rwSTANDARDPIXELTORGB](rgbOut, &nInPixel, rasterFormat);
    return rgbOut;
}

/* Copies the palette and pixels between images of the same depth; it cannot fail */
static RwBool ImageStraightCopy(RwImage *ipDestin, const RwImage *ipSource) {
    RwInt32 i;
    RwInt32 nSpanLength;
    const RwUInt8 *cpSrc;
    RwUInt8 *cpDst;

    if (ipDestin->palette != NULL && ipSource->palette != NULL && ipSource->depth <= 8) {
        memcpy(ipDestin->palette, ipSource->palette, (1 << ipSource->depth) * sizeof(RwRGBA));
    }

    nSpanLength = ((ipDestin->depth + 7) >> 3) * ipDestin->width;
    cpSrc = ipSource->cpPixels;
    cpDst = ipDestin->cpPixels;
    for (i = 0; i < ipDestin->height; i++) {
        memcpy(cpDst, cpSrc, nSpanLength);
        cpSrc += ipSource->stride;
        cpDst += ipDestin->stride;
    }
    return TRUE;
}

/* Copies an image's pixels to an image of another depth: 4-bit indices to 8-bit, or a 4 or 8-bit
 * image's colors to 32-bit */
static RwBool ImageConvertDepth(RwImage *ipDestin, const RwImage *ipSource) {
    RwBool result;
    RwInt32 i;
    RwInt32 j;
    RwInt32 width;
    RwInt32 height;
    RwUInt32 switchKey;
    RwUInt8 *cpDst;
    const RwRGBA *rpSrcPalette;
    const RwUInt8 *cpSrc;

    result = FALSE;
    width = ipDestin->width;
    height = ipDestin->height;
    rpSrcPalette = ipSource->palette;
    cpSrc = ipSource->cpPixels;
    cpDst = ipDestin->cpPixels;

    switchKey = (ipSource->depth << 8) | ipDestin->depth;
    switch (switchKey) {
    case (4 << 8) | 4:
    case (8 << 8) | 8:
    case (32 << 8) | 32:
        result = TRUE;
        break;
    case (4 << 8) | 8: {
        for (i = 0; i < height; i++) {
            memcpy(cpDst, cpSrc, width);
            cpSrc += ipSource->stride;
            cpDst += ipDestin->stride;
        }
        result = TRUE;
        break;
    }
    case (4 << 8) | 32:
    case (8 << 8) | 32: {
        for (i = 0; i < height; i++) {
            RwRGBA *rpDst = (RwRGBA *)cpDst;

            for (j = 0; j < width; j++) {
                rpDst[j] = rpSrcPalette[cpSrc[j]];
            }
            cpSrc += ipSource->stride;
            cpDst += ipDestin->stride;
        }
        result = TRUE;
        break;
    }
    case (8 << 8) | 4:
    case (32 << 8) | 4:
    case (32 << 8) | 8:
    default:
        RWERRORCORE((E_RW_INVIMAGEFORMAT));
        break;
    }
    return result;
}

/* Copies an image's pixels, palette and gamma correction to an image of the same size */
RwImage *RwImageCopy(RwImage *destImage, const RwImage *sourceImage) {
    if (destImage->depth == sourceImage->depth) {
        if (!ImageStraightCopy(destImage, sourceImage)) {
            destImage = NULL;
        }
    } else if (!ImageConvertDepth(destImage, sourceImage)) {
        destImage = NULL;
    }

    /* (sic) when ImageConvertDepth cannot convert between the two depths (32 to 8 bits, for
     * example), destImage is NULL here and the flags are written through it. Matching workaround:
     * the original has no test here, so only portable builds return NULL first. See
     * cflags_game_guarded. */
#ifndef SHADOW_MATCHING
    if (destImage == NULL) {
        return NULL;
    }
#endif
    /* cppcheck-suppress nullPointer ; destImage is NULL after a failed copy, see above */
    destImage->flags &= ~rwIMAGEGAMMACORRECTED;
    /* cppcheck-suppress nullPointer ; as above */
    destImage->flags |= sourceImage->flags & rwIMAGEGAMMACORRECTED;
    return destImage;
}

RwImage *RwImageGammaCorrect(RwImage *image) {
    switch (image->depth) {
    case 4:
    case 8: {
        RwRGBA *pal = image->palette;
        RwUInt32 palSize = 1 << image->depth;

        if (pal == NULL) {
            RWERRORCORE((E_RW_NULLP));
            return NULL;
        }
        _rwImageGammaCorrectArrayOfRGBA(pal, pal, palSize);
        break;
    }
    case 32: {
        RwUInt8 *curLine = image->cpPixels;
        RwInt32 width = image->width;
        RwInt32 height = image->height;
        RwInt32 y;

        if (curLine == NULL) {
            RWERRORCORE((E_RW_NULLP));
            return NULL;
        }
        for (y = 0; y < height; y++) {
            _rwImageGammaCorrectArrayOfRGBA((RwRGBA *)curLine, (RwRGBA *)curLine, width);
            curLine += image->stride;
        }
        break;
    }
    default:
        RWERRORCORE((E_RW_INVIMAGEDEPTH));
        return NULL;
    }
    image->flags |= rwIMAGEGAMMACORRECTED;
    return image;
}

/* Sets the gamma, and the tables that apply it and its inverse to 8-bit components */
RwBool RwImageSetGamma(RwReal gammaValue) {
    RwReal nGammaExp = gammaValue;
    RwReal nGammaInv = 1.0f / gammaValue;
    RwInt32 i;

    RWIMAGEGLOBAL(gammaVal) = gammaValue;
    RWIMAGEGLOBAL(gammaTable)[0] = 0;
    RWIMAGEGLOBAL(invGammaTable)[0] = 0;
    for (i = 1; i < 256; i++) {
        RwReal nT = (RwReal)i / 255.0f;
        RwReal scaled;
        RwInt32 quantize;

        /* Each component is scaled back to 0..255 and rounded */
        scaled = 255.0f * (RwReal)pow(nT, nGammaInv);
        quantize = (RwInt32)(0.5f + scaled);
        RWIMAGEGLOBAL(gammaTable)[i] = (RwUInt8)quantize;
        scaled = 255.0f * (RwReal)pow(nT, nGammaExp);
        quantize = (RwInt32)(0.5f + scaled);
        RWIMAGEGLOBAL(invGammaTable)[i] = (RwUInt8)quantize;
    }
    return TRUE;
}
