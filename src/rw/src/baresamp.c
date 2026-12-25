/* RenderWare image resampling: each pixel of the resampled image is the average of the source
 * rectangle it covers, weighing the partly covered pixels at its edges. Positions are 16.16 fixed
 * point. */
#include "rw/rwcore.h"

/* The average color of row _nY (16.16) from _nStartX to _nEndX (16.16), weighing the edge pixels by
 * how much of them the span covers */
static void ImageResampleGetSpan(const RwImage *_image, RwFixed _nStartX, RwFixed _nEndX,
                                 RwFixed _nY, RwRGBAReal *_rrpCol) {
    RwReal nArea = (RwReal)(_nEndX - _nStartX) * (1.0f / 65536.0f);
    const RwRGBA *rpSpan = (const RwRGBA *)(_image->cpPixels + (_nY >> 16) * _image->stride);
    const RwRGBA *pixel = rpSpan + (_nStartX >> 16);
    RwInt32 x = _nStartX >> 16; /* the first pixel, then each pixel covered completely */
    RwInt32 endX = _nEndX >> 16;

    if (x == endX) {
        RwRGBARealFromRwRGBA(_rrpCol, pixel);
        RwRGBARealScale(_rrpCol, _rrpCol, nArea);
    } else {
        RwFixed nextX = (x + 1) << 16;
        RwRGBAReal rrAdd;
        RwReal weight;

        /* The first pixel, covered from _nStartX */
        RwRGBARealFromRwRGBA(_rrpCol, pixel);
        weight = (RwReal)(nextX - _nStartX) * (1.0f / 65536.0f);
        RwRGBARealScale(_rrpCol, _rrpCol, weight);
        pixel++;

        /* The pixels covered completely */
        for (x = nextX >> 16; x != endX; x++) {
            RwRGBARealFromRwRGBA(&rrAdd, pixel);
            RwRGBARealAdd(_rrpCol, _rrpCol, &rrAdd);
            nextX += 1 << 16;
            pixel++;
        }

        /* The last pixel, covered up to _nEndX */
        RwRGBARealFromRwRGBA(&rrAdd, pixel);
        weight = (RwReal)(_nEndX - nextX) * (1.0f / 65536.0f);
        RwRGBARealScale(&rrAdd, &rrAdd, weight);
        RwRGBARealAdd(_rrpCol, _rrpCol, &rrAdd);
    }
    {
        /* The sum covers the span's width of pixels */
        RwReal nScale = 1.0f / nArea;

        RwRGBARealScale(_rrpCol, _rrpCol, nScale);
    }
}

/* The average color of the rectangle from _nXStart to _nXEnd and _nYStart to __nYEnd (16.16),
 * weighing the edge rows by how much of them it covers */
static void ImageResampleGetAvgPixel(const RwImage *_image, RwFixed _nXStart, RwFixed _nXEnd,
                                     RwFixed _nYStart, RwFixed __nYEnd, RwRGBAReal *_rrpCol) {
    RwReal nArea = (RwReal)(__nYEnd - _nYStart) * (1.0f / 65536.0f);
    RwInt32 row = _nYStart >> 16; /* the first row, then each row covered completely */
    RwInt32 endY = __nYEnd >> 16;

    if (row == endY) {
        ImageResampleGetSpan(_image, _nXStart, _nXEnd, _nYStart, _rrpCol);
        RwRGBARealScale(_rrpCol, _rrpCol, nArea);
    } else {
        RwRGBAReal rrAdd;
        RwReal weight;
        RwFixed nextY = (row + 1) << 16;

        /* The first row, covered from _nYStart */
        ImageResampleGetSpan(_image, _nXStart, _nXEnd, _nYStart, _rrpCol);
        weight = (RwReal)(nextY - _nYStart) * (1.0f / 65536.0f);
        RwRGBARealScale(_rrpCol, _rrpCol, weight);

        /* The rows covered completely */
        for (row = nextY >> 16; row != endY; row++) {
            ImageResampleGetSpan(_image, _nXStart, _nXEnd, nextY, &rrAdd);
            nextY += 1 << 16;
            RwRGBARealAdd(_rrpCol, &rrAdd, _rrpCol);
        }

        /* The last row, covered up to __nYEnd */
        ImageResampleGetSpan(_image, _nXStart, _nXEnd, nextY, &rrAdd);
        weight = (RwReal)(__nYEnd - nextY) * (1.0f / 65536.0f);
        RwRGBARealScale(&rrAdd, &rrAdd, weight);
        RwRGBARealAdd(_rrpCol, _rrpCol, &rrAdd);
    }
    {
        /* The sum covers the rectangle's height of rows */
        RwReal nScale = 1.0f / nArea;

        RwRGBARealScale(_rrpCol, _rrpCol, nScale);
    }
}

/* Resamples a 32-bit image into dstImage, each pixel the average of the source rectangle it
 * covers */
RwImage *RwImageResample(RwImage *dstImage, const RwImage *srcImage) {
    RwInt32 nX;
    RwInt32 nY;
    RwFixed nXPos;
    RwFixed nXDelta;
    RwFixed nYPos;
    RwFixed nYDelta;
    RwInt32 dstWidth;
    RwInt32 dstHeight;
    RwInt32 srcWidth;
    RwInt32 srcHeight;

    dstWidth = dstImage->width;
    dstHeight = dstImage->height;
    srcWidth = srcImage->width;
    srcHeight = srcImage->height;
    dstImage->flags |= srcImage->flags & rwIMAGEGAMMACORRECTED;

    nXDelta = (RwFixed)(65536.0f * ((RwReal)srcWidth / (RwReal)dstWidth));
    nYDelta = (RwFixed)(65536.0f * ((RwReal)srcHeight / (RwReal)dstHeight));

    nYPos = 0;
    for (nY = 0; nY < dstHeight; nY++) {
        RwRGBA *const rpDstSpan = (RwRGBA *)(dstImage->cpPixels + dstImage->stride * nY);

        nXPos = 0;
        for (nX = 0; nX < dstWidth; nX++) {
            RwRGBAReal rrCol;

            ImageResampleGetAvgPixel(srcImage, nXPos, nXPos + nXDelta - 1, nYPos,
                                     nYPos + nYDelta - 1, &rrCol);
            RwRGBAFromRwRGBAReal(&rpDstSpan[nX], &rrCol);
            nXPos += nXDelta;
        }
        nYPos += nYDelta;
    }
    return dstImage;
}

/* Creates a 32-bit resampled copy of an image (a 4 or 8-bit image goes through a 32-bit copy) */
RwImage *RwImageCreateResample(const RwImage *srcImage, RwInt32 width, RwInt32 height) {
    RwImage *dstImage = RwImageCreate(width, height, 32);

    if (dstImage == NULL) {
        return NULL;
    }
    if (RwImageAllocatePixels(dstImage) == NULL) {
        RwImageDestroy(dstImage);
        return NULL;
    }

    if (srcImage->depth != 32) {
        /* A 4 or 8-bit image is resampled from a 32-bit copy */
        RwImage *ipUse = RwImageCreate(srcImage->width, srcImage->height, 32);

        if (ipUse == NULL) {
            RwImageFreePixels(dstImage);
            RwImageDestroy(dstImage);
            return NULL;
        }
        if (RwImageAllocatePixels(ipUse) == NULL) {
            RwImageDestroy(ipUse);
            RwImageFreePixels(dstImage);
            RwImageDestroy(dstImage);
            return NULL;
        }
        RwImageCopy(ipUse, srcImage);
        if (RwImageResample(dstImage, ipUse) == NULL) {
            RwImageFreePixels(ipUse);
            RwImageDestroy(ipUse);
            RwImageFreePixels(dstImage);
            RwImageDestroy(dstImage);
            return NULL;
        }
        RwImageFreePixels(ipUse);
        RwImageDestroy(ipUse);
    } else if (RwImageResample(dstImage, srcImage) == NULL) {
        RwImageFreePixels(dstImage);
        RwImageDestroy(dstImage);
        return NULL;
    }
    return dstImage;
}
