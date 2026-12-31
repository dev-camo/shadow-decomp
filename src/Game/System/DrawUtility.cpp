/* Immediate-mode drawing of a screen rectangle and of a world-space line, and a white colour that
 * nothing reads (USA (GUPE8P) 0x800396D0..0x80039B94). File name inferred from the contents.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/System/DrawUtility.h"
#include "Game/Debug/DebugDispBase.h"
#include "rw/rwcore.h"
#include <cstddef>
#include <cstdint>

using Sonicteam::System::Geometry::Line;

/* Opaque white (name inferred from its value): the static initializer constructs it, and no code
 * reads it. */
static const ColorARGB s_white(0xFF, 0xFF, 0xFF, 0xFF);

/* The vertices of the line. DrawLine uses the first two of the eight. */
static RwIm3DVertex s_lineVertices[8];

/* The vertices of the rectangle, a triangle strip. */
static RwIm2DVertex s_rectVertices[4];

void DrawLine(const Line &segment, const ColorARGB &color) {
    RwBool zWrite;
    RwBool fog;
    RwInt32 cullMode;
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fog);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,
                     reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(TRUE)));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

    RwRGBA rgba = ToRwRGBA(color);
    RwIm3DVertexSetPos(&s_lineVertices[0], segment.start.x, segment.start.y, segment.start.z);
    RwIm3DVertexSetPos(&s_lineVertices[1], segment.end.x, segment.end.y, segment.end.z);
    s_lineVertices[0].u = 0.0f;
    s_lineVertices[0].v = 0.0f;
    s_lineVertices[1].u = 0.0f;
    s_lineVertices[1].v = 0.0f;
    RwIm3DVertexSetRGBA(&s_lineVertices[0], rgba.red, rgba.green, rgba.blue, rgba.alpha);
    RwIm3DVertexSetRGBA(&s_lineVertices[1], rgba.red, rgba.green, rgba.blue, rgba.alpha);

    RwUInt32 flags = rgba.alpha == 0xFF ? rwIM3D_ALLOPAQUE : 0;
    if (RwIm3DTransform(s_lineVertices, 2, NULL, flags)) {
        RwIm3DRenderPrimitive(rwPRIMTYPELINELIST);
        RwIm3DEnd();
    }

    RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(std::uintptr_t(cullMode)));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, reinterpret_cast<void *>(std::uintptr_t(zWrite)));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(fog)));
}

void Display2DSquare(const RwRect *rect, const RwRGBA *color, RwRaster *raster) {
    RwBool vertexAlpha;
    //! @bug The device's render state getter has no case for rwRENDERSTATEVERTEXALPHAENABLE, so
    //! it returns FALSE without writing vertexAlpha, and the last call passes an unset stack word.
    //! The device's setter has no case for that state either and ignores it.
    /* Matching workaround: the original leaves vertexAlpha unset (USA (GUPE8P) 0x800398FC).
     * Builds without SHADOW_MATCHING set it to FALSE. Revisit if another device handles the
     * state. */
#ifndef SHADOW_MATCHING
    vertexAlpha = FALSE;
#endif
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlpha);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(TRUE)));

    RwReal nearZ = RwIm2DGetNearScreenZ();
    RwReal recipZ = 1.0f / nearZ;
    s_rectVertices[0].x = rect->x;
    s_rectVertices[0].y = rect->y;
    s_rectVertices[0].z = nearZ;
    RwIm2DVertexSetRecipCameraZ(&s_rectVertices[0], recipZ);
    s_rectVertices[1].x = rect->x;
    s_rectVertices[1].y = (RwReal)rect->y + rect->h;
    s_rectVertices[1].z = nearZ;
    RwIm2DVertexSetRecipCameraZ(&s_rectVertices[1], recipZ);
    s_rectVertices[2].x = (RwReal)rect->x + rect->w;
    s_rectVertices[2].y = rect->y;
    s_rectVertices[2].z = nearZ;
    RwIm2DVertexSetRecipCameraZ(&s_rectVertices[2], recipZ);
    s_rectVertices[3].x = (RwReal)rect->x + rect->w;
    s_rectVertices[3].y = (RwReal)rect->y + rect->h;
    s_rectVertices[3].z = nearZ;
    RwIm2DVertexSetRecipCameraZ(&s_rectVertices[3], recipZ);
    if (raster) {
        s_rectVertices[0].u = 0.0f;
        s_rectVertices[0].v = 0.0f;
        s_rectVertices[1].u = 0.0f;
        s_rectVertices[1].v = 1.0f;
        s_rectVertices[2].u = 1.0f;
        s_rectVertices[2].v = 0.0f;
        s_rectVertices[3].u = 1.0f;
        s_rectVertices[3].v = 1.0f;
    }
    for (RwInt32 i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&s_rectVertices[i], color->red, color->green, color->blue,
                               color->alpha);
    }

    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, s_rectVertices, 4);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(vertexAlpha)));
}
