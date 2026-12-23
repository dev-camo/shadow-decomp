/* RenderWare character set toolkit: printing strings with character sets as 2D immediate mode
 * quads. */
#include "rw/rtcharset.h"
#include <string.h>

RtCharsetBuffer _rtgBuffer = {0};

/* Fills a quad of four vertices and six indices for each drawn character of a string, its
 * characters side by side from a screen position and clipped to the camera's raster; returns
 * the number of quads */
static RwInt32 CharsetProcessString(const RwChar *string, RwUInt32 count, RtCharset *charSet,
                                    RwInt32 x, RwInt32 y, RwIm2DVertex *vertices,
                                    RwImVertexIndex *indices, RwImVertexIndex baseIndex,
                                    RwBool hideSpaces) {
    /* the character that is not drawn: a space, until a string is printed without hiding spaces */
    static RwChar space = ' ';
    RtCharsetDesc desc;
    /* One variable with two uses, as in the original, which stores the camera raster height back
     * into the stack slot that _rtCharsetAtariFontGet wrote the font raster size to: first that
     * size (discarded), then the camera raster height */
    RwInt32 screenHeight;
    RwCamera *camera;
    RwRaster *cameraRaster;
    RwInt32 screenWidth;
    RwReal recipHeight;
    RwReal recipWidth;
    RwReal recipZ;
    RwReal nearZ;
    RwReal halfTexelU;
    RwReal halfTexelV;
    RwInt32 numQuads;
    RwUInt32 i;

    _rtCharsetAtariFontGet(&desc, &screenHeight);
    recipHeight = 1.0f / (RwReal)charSet->height;
    recipWidth = 1.0f / (RwReal)charSet->width;
    halfTexelV = recipHeight / 2.0f;
    /* Matching workaround: the reciprocal width is written out again instead of using its variable.
     * The original keeps it in f8 (0x804783D8), a register given out after those of the loop's
     * intermediate values; with recipWidth / 2.0f it is f1. Revisit if another form gives f8. */
    halfTexelU = 1.0f / (RwReal)charSet->width / 2.0f;
    camera = RwEngineInstance->curCamera;
    cameraRaster = camera->frameBuffer;
    screenHeight = cameraRaster->height;
    screenWidth = cameraRaster->width;
    recipZ = 1.0f / camera->nearPlane;
    nearZ = RwIm2DGetNearScreenZ();
    if (!hideSpaces) {
        space = '\0';
    }

    numQuads = 0;
    for (i = 0; i < count; i++) {
        /* The character on the screen and in the character set. w and h hold the right and the
         * bottom edge, not a size. */
        RwRect screen;

        if (string[i] == space) {
            continue;
        }
        screen.x = x + desc.width * i;
        screen.y = y;
        screen.w = screen.x + desc.width;
        screen.h = y + desc.height;
        if (screen.y < screenHeight && screen.h > 0 && screen.x < screenWidth && screen.w > 0) {
            RwUInt32 code = string[i] - ' ';
            RwRect source;
            RwIm2DVertex *vertex;
            RwImVertexIndex *index;
            RwInt32 firstIndex;
            RwInt32 k;

            source.y = code / desc.tilewidth;
            source.x = code % desc.tilewidth;
            source.x *= desc.width_internal;
            source.y *= desc.height_internal;
            source.w = source.x + desc.width;
            source.h = source.y + desc.height;

            if (screen.y < 0) {
                source.y -= screen.y;
                screen.y = 0;
            }
            if (screen.h > screenHeight - 1) {
                screen.h = screenHeight - 1;
                source.h = source.y + (screen.h - screen.y);
            }
            if (screen.x < 0) {
                source.x -= screen.x;
                screen.x = 0;
            }
            if (screen.w > screenWidth - 1) {
                screen.w = screenWidth - 1;
                source.w = source.x + (screen.w - screen.x);
            }

            vertex = &vertices[numQuads * 4];
            vertex[0].u = recipWidth * (RwReal)source.x + halfTexelU;
            vertex[0].v = recipHeight * (RwReal)source.y + halfTexelV;
            vertex[1].u = recipWidth * (RwReal)source.x + halfTexelU;
            vertex[1].v = recipHeight * (RwReal)source.h + halfTexelV;
            vertex[2].u = recipWidth * (RwReal)source.w + halfTexelU;
            vertex[2].v = recipHeight * (RwReal)source.h + halfTexelV;
            vertex[3].u = recipWidth * (RwReal)source.w + halfTexelU;
            vertex[3].v = recipHeight * (RwReal)source.y + halfTexelV;
            vertex[0].x = (RwReal)screen.x;
            vertex[0].y = (RwReal)screen.y;
            vertex[1].x = (RwReal)screen.x;
            vertex[1].y = (RwReal)screen.h;
            vertex[2].x = (RwReal)screen.w;
            vertex[2].y = (RwReal)screen.h;
            vertex[3].x = (RwReal)screen.w;
            vertex[3].y = (RwReal)screen.y;
            for (k = 0; k < 4; k++) {
                RwIm2DVertexSetRecipCameraZ(&vertices[numQuads * 4 + k], recipZ);
                vertices[numQuads * 4 + k].z = nearZ;
                vertices[numQuads * 4 + k].emissiveColor.red = 255;
                vertices[numQuads * 4 + k].emissiveColor.green = 255;
                vertices[numQuads * 4 + k].emissiveColor.blue = 255;
                vertices[numQuads * 4 + k].emissiveColor.alpha = 255;
            }

            firstIndex = baseIndex + numQuads * 4;
            index = &indices[numQuads * 6];
            index[0] = firstIndex;
            index[1] = firstIndex + 1;
            index[2] = firstIndex + 2;
            index[3] = firstIndex;
            index[4] = firstIndex + 2;
            index[5] = firstIndex + 3;
            numQuads++;
        }
    }
    return numQuads;
}

/* Prints a string at a screen position, drawing it with alpha blending and no depth test */
RtCharset *fn_80478700(RtCharset *charSet, const RwChar *string, RwInt32 x, RwInt32 y) {
    RwUInt32 verticesSize;
    RwUInt32 indicesSize;
    RwIm2DVertex *vertices;
    RwImVertexIndex *indices;
    RwInt32 numQuads;
    RwUInt32 length;
    void *zTest;
    void *zWrite;
    void *srcBlend;
    void *destBlend;
    void *raster;
    void *filter;
    void *cullMode;

    length = strlen(string);
    if (length == 0) {
        return charSet;
    }
    verticesSize = length * 4 * sizeof(RwIm2DVertex);
    vertices = RwMalloc(verticesSize, rwMEMHINTDUR_FUNCTION | rwID_CHARSET);
    indicesSize = length * 6 * sizeof(RwImVertexIndex);
    indices = RwMalloc(indicesSize, rwMEMHINTDUR_FUNCTION | rwID_CHARSET);
    if (vertices == NULL || indices == NULL) {
        if (vertices != NULL) {
            RwFree(vertices);
        }
        if (indices != NULL) {
            RwFree(indices);
        }
        RWERRORPLUGIN(rwID_CHARSET, (E_RW_NOMEM, verticesSize + indicesSize));
        return NULL;
    }

    numQuads = CharsetProcessString(string, length, charSet, x, y, vertices, indices, 0, FALSE);
    if (numQuads <= 0) {
        RwFree(indices);
        RwFree(vertices);
        return NULL;
    }

    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTest);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &destBlend);
    RwRenderStateGet(rwRENDERSTATETEXTURERASTER, &raster);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &filter);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERNEAREST);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, charSet);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);

    RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, vertices, numQuads * 4, indices, numQuads * 6);

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, zTest);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, zWrite);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, srcBlend);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, destBlend);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, filter);
    RwRenderStateSet(rwRENDERSTATECULLMODE, cullMode);

    RwFree(indices);
    RwFree(vertices);
    return charSet;
}

RtCharset *fn_80478AC8(RtCharset *charSet, const RwChar *string, RwInt32 x, RwInt32 y) {
    return fn_80478700(charSet, string, x, y);
}
