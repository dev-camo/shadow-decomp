/* RenderWare GameCube raster rendering and clearing: drawing a raster into the raster context (the
 * camera's frame buffer) as a textured quad, and clearing a rectangle of a raster, either by
 * drawing a quad into the frame buffer and Z buffer or by writing the pixels of a locked raster. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <dolphin/vi.h>
#include <string.h>

/* The raster rendering and clearing draw into */
static RwRaster *_RwDlRasterTarget;

/* Sets up GX to draw a raster into the raster context through rect: position and texture
 * coordinate formats, texturing, the frame buffer viewport and a scissor of rect within the
 * context, and an orthographic projection of the frame buffer */
static void _rwDlRasterRenderQuadInit(RwRect *rect) {
    /* The orthographic projection of the frame buffer; the x and y scales are set for its size */
    static f32 projVector[7] = {GX_ORTHOGRAPHIC, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, -1.0f};
    /* The position matrix: pixel centers, toward the camera */
    static f32 posMatrix[3][4] = {
        {1.0f, 0.0f, 0.0f, 0.5f},
        {0.0f, 1.0f, 0.0f, 0.5f},
        {0.0f, 0.0f, -1.0f, 0.0f},
    };

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_S16, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetNumChans(0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);

    if (_RwDlRenderMode->field_rendering) {
        GXSetViewportJitter(0.0f, 0.0f, _RwDlRenderMode->fbWidth, _RwDlRenderMode->xfbHeight, 0.0f,
                            1.0f, VIGetNextField() ^ 1);
    } else {
        GXSetViewport(0.0f, 0.0f, _RwDlRenderMode->fbWidth, _RwDlRenderMode->xfbHeight, 0.0f, 1.0f);
    }

    if (_RwDlFSAA == 0) {
        GXSetScissor(_RwDlRasterTarget->nOffsetX + rect->x, _RwDlRasterTarget->nOffsetY + rect->y,
                     rect->w, rect->h);
    } else if (_RwDlFSAATop != 0) {
        /* Viewports are at double height: scissor the part of rect above the split line */
        if ((_RwDlRasterTarget->nOffsetY << 1) + rect->y + rect->h <= _RwDlHalfHeight + 2) {
            GXSetScissor(_RwDlRasterTarget->nOffsetX + rect->x,
                         (_RwDlRasterTarget->nOffsetY << 1) + rect->y, rect->w, rect->h);
        } else if ((_RwDlRasterTarget->nOffsetY << 1) + rect->y > _RwDlHalfHeight + 2) {
            GXSetScissor(0, 0, _RwDlRenderMode->fbWidth, _RwDlHalfHeight + 2);
        } else {
            GXSetScissor(_RwDlRasterTarget->nOffsetX + rect->x,
                         (_RwDlRasterTarget->nOffsetY << 1) + rect->y, rect->w,
                         _RwDlHalfHeight + 2 - ((_RwDlRasterTarget->nOffsetY << 1) + rect->y));
        }
        GXSetScissorBoxOffset(0, 0);
    } else {
        /* ... or the part below it */
        if ((_RwDlRasterTarget->nOffsetY << 1) + rect->y >= _RwDlHalfHeight - 2) {
            GXSetScissor(_RwDlRasterTarget->nOffsetX + rect->x,
                         (_RwDlRasterTarget->nOffsetY << 1) + rect->y, rect->w, rect->h);
        } else if ((_RwDlRasterTarget->nOffsetY << 1) + rect->y + rect->h < _RwDlHalfHeight - 2) {
            GXSetScissor(0, _RwDlHalfHeight - 2, _RwDlRenderMode->fbWidth, _RwDlHalfHeight + 2);
        } else {
            GXSetScissor(_RwDlRasterTarget->nOffsetX + rect->x, _RwDlHalfHeight - 2, rect->w,
                         (_RwDlRasterTarget->nOffsetY << 1) + rect->y + rect->h -
                             (_RwDlHalfHeight - 2));
        }
        GXSetScissorBoxOffset(0, _RwDlHalfHeight - 2);
    }

    projVector[1] = 2.0f / _RwDlRenderMode->fbWidth;
    projVector[3] = -2.0f / _RwDlRenderMode->xfbHeight;
    GXSetProjectionv(projVector);
    GXLoadPosMtxImm(posMatrix, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
}

/* Draws raster into the raster context at rect, through the raster's parent as a texture; scaled
 * filters linearly (rect has the drawn size), and alpha blends with the raster's alpha. It saves
 * and restores the fog, texture filter, U/V addressing and texture raster render states, and
 * restores the cached cull and blend modes. Setting up the texture also selects the alpha test for
 * the parent's format; that is not restored, as restoring the texture raster only sets the raster
 * back. */
static void _rwDlRasterRenderQuad(RwRaster *raster, RwRect *rect, RwBool scaled, RwBool alpha) {
    RwInt32 fogEnable;
    RwTextureFilterMode filterMode;
    RwTextureAddressMode addressModeU;
    RwTextureAddressMode addressModeV;
    RwRaster *curRaster;
    RwRaster *parentRaster = raster->parent;

    _rwDlGetRenderState(rwRENDERSTATEFOGENABLE, &fogEnable);
    _rwDlGetRenderState(rwRENDERSTATETEXTUREFILTER, &filterMode);
    _rwDlGetRenderState(rwRENDERSTATETEXTUREADDRESSU, &addressModeU);
    _rwDlGetRenderState(rwRENDERSTATETEXTUREADDRESSV, &addressModeV);
    _rwDlGetRenderState(rwRENDERSTATETEXTURERASTER, &curRaster);

    GXSetCullMode(GX_CULL_NONE);
    if (alpha) {
        _rwDlSetRenderStateSrcDestBlend(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA);
    } else {
        _rwDlSetRenderStateSrcDestBlend(rwBLENDONE, rwBLENDZERO);
    }
    _rwDlSetRenderState(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    _rwDlSetRenderState(rwRENDERSTATETEXTUREFILTER,
                        scaled ? (void *)rwFILTERLINEAR : (void *)rwFILTERNEAREST);
    _rwDlSetRenderState(rwRENDERSTATETEXTUREADDRESS, (void *)rwTEXTUREADDRESSCLAMP);
    _rwDlSetRenderState(rwRENDERSTATETEXTURERASTER, parentRaster);
    _rwDlTextureRasterFlush();
    _rwDlRasterRenderQuadInit(rect);

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    if (scaled) {
        RwReal recipWidth = 1.0f / parentRaster->width;
        RwReal recipHeight = 1.0f / parentRaster->height;

        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x,
                       _RwDlRasterTarget->nOffsetY + rect->y);
        GXTexCoord2f32(raster->nOffsetX * recipWidth, raster->nOffsetY * recipHeight);
        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x,
                       _RwDlRasterTarget->nOffsetY + rect->y + rect->h);
        GXTexCoord2f32(raster->nOffsetX * recipWidth,
                       recipHeight * (raster->nOffsetY + raster->height));
        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x + rect->w,
                       _RwDlRasterTarget->nOffsetY + rect->y + rect->h);
        GXTexCoord2f32(recipWidth * (raster->nOffsetX + raster->width),
                       recipHeight * (raster->nOffsetY + raster->height));
        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x + rect->w,
                       _RwDlRasterTarget->nOffsetY + rect->y);
        GXTexCoord2f32(recipWidth * (raster->nOffsetX + raster->width),
                       raster->nOffsetY * recipHeight);
    } else {
        RwReal recipWidth = 1.0f / parentRaster->width;
        RwReal recipHeight = 1.0f / parentRaster->height;

        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x,
                       _RwDlRasterTarget->nOffsetY + rect->y);
        GXTexCoord2f32(raster->nOffsetX * recipWidth, raster->nOffsetY * recipHeight);
        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x,
                       _RwDlRasterTarget->nOffsetY + rect->y + raster->height);
        GXTexCoord2f32(raster->nOffsetX * recipWidth,
                       recipHeight * (raster->nOffsetY + raster->height));
        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x + raster->width,
                       _RwDlRasterTarget->nOffsetY + rect->y + raster->height);
        GXTexCoord2f32(recipWidth * (raster->nOffsetX + raster->width),
                       recipHeight * (raster->nOffsetY + raster->height));
        GXPosition2s16(_RwDlRasterTarget->nOffsetX + rect->x + raster->width,
                       _RwDlRasterTarget->nOffsetY + rect->y);
        GXTexCoord2f32(recipWidth * (raster->nOffsetX + raster->width),
                       raster->nOffsetY * recipHeight);
    }

    GXSetCullMode(_RwDlStateCache.cullMode - 1);
    _rwDlSetRenderStateSrcDestBlend(_RwDlStateCache.srcBlend, _RwDlStateCache.dstBlend);
    _rwDlSetRenderState(rwRENDERSTATEFOGENABLE, (void *)fogEnable);
    _rwDlSetRenderState(rwRENDERSTATETEXTUREFILTER, (void *)filterMode);
    _rwDlSetRenderState(rwRENDERSTATETEXTUREADDRESSU, (void *)addressModeU);
    _rwDlSetRenderState(rwRENDERSTATETEXTUREADDRESSV, (void *)addressModeV);
    _rwDlSetRenderState(rwRENDERSTATETEXTURERASTER, curRaster);
}

/* Renders raster into the raster context at the position in rect (and its size when scaled); only
 * normal, texture and camera texture rasters can be drawn, and only into a camera raster */
static RwBool _rwDlRasterRenderGeneric(RwRaster *raster, RwRect *rect, RwBool scaled,
                                       RwBool alpha) {
    RwRect scissorRect;

    scissorRect.x = rect->x;
    scissorRect.y = rect->y;
    if (scaled) {
        scissorRect.w = rect->w;
        scissorRect.h = rect->h;
    } else {
        scissorRect.w = raster->width;
        scissorRect.h = raster->height;
    }

    switch (_RwDlRasterTarget->cType) {
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE:
        switch (raster->cType) {
        case rwRASTERTYPENORMAL:
        case rwRASTERTYPEZBUFFER:
        case rwRASTERTYPECAMERA:
        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERATEXTURE:
            RWERRORCORE((E_RW_DEBUGMESSAGE, "SRC, DST Raster render combination not supported"));
            return FALSE;
        case RASTERTYPEUNDEFINED:
            break;
        default:
            break;
        }
        break;
    case rwRASTERTYPECAMERA:
        switch (raster->cType) {
        case rwRASTERTYPENORMAL:
        case rwRASTERTYPETEXTURE:
        case rwRASTERTYPECAMERATEXTURE:
            _rwDlRasterRenderQuad(raster, &scissorRect, scaled, alpha);
            break;
        case rwRASTERTYPEZBUFFER:
        case rwRASTERTYPECAMERA:
            RWERRORCORE((E_RW_DEBUGMESSAGE, "SRC, DST Raster render combination not supported"));
            return FALSE;
        case RASTERTYPEUNDEFINED:
            break;
        }
        break;
    default:
        RWERRORCORE((E_RW_DEBUGMESSAGE, "SRC, DST Raster render combination not supported"));
        return FALSE;
    }
    return TRUE;
}

/* Renders a raster (the standard raster render function) */
RwBool _rwDlRasterRender(void *rasterIn, void *rectIn, RwInt32 numIn) {
    return _rwDlRasterRenderGeneric(rasterIn, rectIn, FALSE, TRUE);
}

/* Renders a raster without blending (the standard fast raster render function) */
RwBool _rwDlRasterRenderFast(void *rasterIn, void *rectIn, RwInt32 numIn) {
    return _rwDlRasterRenderGeneric(rasterIn, rectIn, FALSE, FALSE);
}

/* Renders a raster scaled to a rectangle (the standard scaled raster render function) */
RwBool _rwDlRasterRenderScaled(void *rasterIn, void *rectIn, RwInt32 numIn) {
    return _rwDlRasterRenderGeneric(rasterIn, rectIn, TRUE, TRUE);
}

/* Sets up GX to clear raster: untextured positions colored by the material color, and the
 * viewport, scissor and projection of the frame buffer; a camera texture is drawn into a fixed
 * 640x528 frame buffer with a pixel format that has alpha when the raster has */
static void _rwDlRasterCamera_ZClearRectInit(RwRaster *raster) {
    /* The orthographic projection; the x and y scales are set for the frame buffer's size */
    static f32 projVector[7] = {GX_ORTHOGRAPHIC, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, -1.0f};
    /* The position matrix: pixel centers, toward the camera */
    static f32 posMatrix[3][4] = {
        {1.0f, 0.0f, 0.0f, 0.5f},
        {0.0f, 1.0f, 0.0f, 0.5f},
        {0.0f, 0.0f, -1.0f, 0.0f},
    };

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);

    if (raster->cType == rwRASTERTYPECAMERATEXTURE) {
        RwGameCubeRasterExtension *rasExt =
            RWPLUGINOFFSET(RwGameCubeRasterExtension, raster->parent, _RwGameCubeRasterExtOffset);

        /* the original compares the frame buffer's pixel format (_RwDlPixelFormat) here, not the
         * format currently set (_RwDlCurPixelFormat) that it updates and that
         * _rwDlCameraBeginUpdate compares */
        if (rasExt->flags & rwGAMECUBERASTERHASALPHA) {
            if (_RwDlPixelFormat != GX_PF_RGBA6_Z24) {
                GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
                _RwDlCurPixelFormat = GX_PF_RGBA6_Z24;
            }
        } else if (_RwDlPixelFormat != GX_PF_RGB8_Z24) {
            GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
            _RwDlCurPixelFormat = GX_PF_RGB8_Z24;
        }
        GXSetViewport(0.0f, 0.0f, 640.0f, 528.0f, 0.0f, 1.0f);
        GXSetScissor(0, 0, 640, 528);
        projVector[1] = 2.0f / 639.0f;
        projVector[3] = -2.0f / 527.0f;
    } else {
        if (_RwDlCurPixelFormat != _RwDlPixelFormat) {
            GXSetPixelFmt(_RwDlPixelFormat, GX_ZC_LINEAR);
            _RwDlCurPixelFormat = _RwDlPixelFormat;
        }

        if (_RwDlRenderMode->field_rendering) {
            GXSetViewportJitter(0.0f, 0.0f, _RwDlRenderMode->fbWidth, _RwDlRenderMode->xfbHeight,
                                0.0f, 1.0f, VIGetNextField() ^ 1);
        } else {
            GXSetViewport(0.0f, 0.0f, _RwDlRenderMode->fbWidth, _RwDlRenderMode->xfbHeight, 0.0f,
                          1.0f);
        }

        if (_RwDlFSAA == 0) {
            GXSetScissor(0, 0, _RwDlRenderMode->fbWidth, _RwDlRenderMode->xfbHeight);
        } else if (_RwDlFSAATop != 0) {
            GXSetScissor(0, 0, _RwDlRenderMode->fbWidth, _RwDlHalfHeight + 2);
            GXSetScissorBoxOffset(0, 0);
        } else {
            GXSetScissor(0, _RwDlHalfHeight - 2, _RwDlRenderMode->fbWidth, _RwDlHalfHeight + 2);
            GXSetScissorBoxOffset(0, _RwDlHalfHeight - 2);
        }

        projVector[1] = 2.0f / _RwDlRenderMode->fbWidth;
        projVector[3] = -2.0f / _RwDlRenderMode->xfbHeight;
    }
    GXSetProjectionv(projVector);
    GXLoadPosMtxImm(posMatrix, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
}

/* Clears rect of raster (in frame buffer coordinates) to color and/or the far Z by drawing a quad,
 * as clearFlags selects. Afterwards it turns fog back on if it was on, sets the cached blend mode,
 * Z compare and Z write (with the Z test on) and cull mode, and turns color updates on; alpha
 * testing stays off for opaque drawing, and the GX setup of the clear is left as is. */
void _rwDlRasterCamera_ZClearRect(RwRaster *raster, RwRect *rect, RwRGBA *color,
                                  RwInt32 clearFlags) {
    RwBool enableFog = FALSE;
    GXColor clearColor;

    if (clearFlags & rwCAMERACLEARIMAGE) {
        clearColor.r = color->red;
        clearColor.g = color->green;
        clearColor.b = color->blue;
        clearColor.a = color->alpha;
        if (clearFlags & rwCAMERACLEARZ) {
            GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
        } else {
            GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
        }
    } else if (clearFlags & rwCAMERACLEARZ) {
        /* Only the Z buffer: leave the colors */
        clearColor.r = 0;
        clearColor.g = 0;
        clearColor.b = 0;
        clearColor.a = 255;
        GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
        GXSetColorUpdate(GX_FALSE);
    } else {
        return;
    }

    GXSetChanMatColor(GX_COLOR0A0, clearColor);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    GXSetCullMode(GX_CULL_NONE);
    _rwDlRenderStateSetZCompLoc(TRUE);
    if (_RwDlStateCache.fogEnable) {
        _rwDlRenderStateFogEnable(FALSE);
        enableFog = TRUE;
    }
    _rwDlRasterCamera_ZClearRectInit(raster);

    /* The far plane, just in front of it */
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(rect->x, rect->y, 0.99999994f);
    GXPosition3f32(rect->x, rect->y + rect->h, 0.99999994f);
    GXPosition3f32(rect->x + rect->w, rect->y + rect->h, 0.99999994f);
    GXPosition3f32(rect->x + rect->w, rect->y, 0.99999994f);

    if (enableFog) {
        _rwDlRenderStateFogEnable(TRUE);
    }
    _rwDlSetRenderStateSrcDestBlend(_RwDlStateCache.srcBlend, _RwDlStateCache.dstBlend);
    GXSetZMode(GX_TRUE, _RwDlStateCache.zCompare, _RwDlStateCache.zWriteEnable);
    GXSetCullMode(_RwDlStateCache.cullMode - 1);
    GXSetColorUpdate(GX_TRUE);
}

/* Clears rect of the raster context to packedColor, a pixel value of its format: a camera raster
 * through a drawn quad, a Z raster to the far Z, and other rasters by writing their locked
 * pixels */
static RwBool _rwDlRasterClearGeneric(RwRaster *raster, RwRect *rect, RwInt32 packedColor) {
    switch (_RwDlRasterTarget->cType) {
    case rwRASTERTYPECAMERA: {
        RwRGBA color;

        RwRGBASetFromPixel(&color, packedColor, RwRasterGetFormat(_RwDlRasterTarget));
        rect->x += _RwDlRasterTarget->nOffsetX;
        rect->y += _RwDlRasterTarget->nOffsetY;
        _rwDlRasterCamera_ZClearRect(raster, rect, &color, rwCAMERACLEARIMAGE);
        break;
    }
    case rwRASTERTYPEZBUFFER:
        rect->x += _RwDlRasterTarget->nOffsetX;
        rect->y += _RwDlRasterTarget->nOffsetY;
        _rwDlRasterCamera_ZClearRect(raster, rect, NULL, rwCAMERACLEARZ);
        break;
    case rwRASTERTYPENORMAL:
    case rwRASTERTYPETEXTURE:
    case rwRASTERTYPECAMERATEXTURE: {
        RwBool rasterLocked = FALSE;

        if (_RwDlRasterTarget->parent == _RwDlRasterTarget && _RwDlRasterTarget->nOffsetX == 0 &&
            _RwDlRasterTarget->nOffsetY == 0 && _RwDlRasterTarget->width == rect->w &&
            _RwDlRasterTarget->height == rect->h) {
            /* The whole raster */
            if (!(_RwDlRasterTarget->privateFlags & rwRASTERPIXELLOCKEDWRITE)) {
                rasterLocked = TRUE;
                RwRasterLock(_RwDlRasterTarget, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);
            }
            if (packedColor == 0 || packedColor == -1) {
                /* Every byte of the pixels is the same */
                memset(_RwDlRasterTarget->cpPixels, packedColor,
                       _RwDlRasterTarget->stride * _RwDlRasterTarget->height);
                if (rasterLocked) {
                    RwRasterUnlock(_RwDlRasterTarget);
                }
                return TRUE;
            }
        } else if (!(_RwDlRasterTarget->privateFlags & rwRASTERPIXELLOCKEDWRITE)) {
            rasterLocked = TRUE;
            RwRasterLock(_RwDlRasterTarget, 0, rwRASTERLOCKWRITE | rwRASTERLOCKREAD);
        }

        switch (_RwDlRasterTarget->depth) {
        case 4: {
            RwInt32 y;
            /* Both pixels of each byte */
            RwUInt8 color = ((packedColor << 4) & 0xF0) | (packedColor & 0xF);

            for (y = 0; y < rect->h; y++) {
                RwUInt8 *pixel = _RwDlRasterTarget->cpPixels +
                                 _RwDlRasterTarget->stride * (rect->y + y) + (rect->x >> 1);

                memset(pixel, color, rect->w >> 1);
            }
            break;
        }
        case 8: {
            RwInt32 y;

            for (y = 0; y < rect->h; y++) {
                RwUInt8 *pixel = _RwDlRasterTarget->cpPixels +
                                 _RwDlRasterTarget->stride * (rect->y + y) + rect->x;

                memset(pixel, packedColor & 0xFF, rect->w);
            }
            break;
        }
        case 16: {
            RwInt32 y;
            RwUInt16 color = packedColor;
            RwInt32 x;

            for (y = 0; y < rect->h; y++) {
                RwUInt16 *pixel =
                    (RwUInt16 *)(_RwDlRasterTarget->cpPixels +
                                 _RwDlRasterTarget->stride * (rect->y + y) + (rect->x << 1));

                for (x = 0; x < rect->w; x++) {
                    *pixel++ = color;
                }
            }
            break;
        }
        case 32: {
            RwInt32 y;
            RwInt32 x;

            for (y = 0; y < rect->h; y++) {
                RwUInt32 *pixel =
                    (RwUInt32 *)(_RwDlRasterTarget->cpPixels +
                                 _RwDlRasterTarget->stride * (rect->y + y) + (rect->x << 2));

                for (x = 0; x < rect->w; x++) {
                    *pixel++ = packedColor;
                }
            }
            break;
        }
        case 24:
        default:
            RWERRORCORE((E_RW_INVRASTERDEPTH));
            break;
        }

        if (rasterLocked) {
            RwRasterUnlock(_RwDlRasterTarget);
        }
        break;
    }
    default:
        RWERRORCORE((E_RW_INVRASTERFORMAT));
        return FALSE;
    }
    return TRUE;
}

/* Clears a rectangle of the raster context (the standard raster clear rectangle
 * function) */
RwBool _rwDlRasterClearRect(void *out, void *rectIn, RwInt32 packedColor) {
    return _rwDlRasterClearGeneric(_RwDlRasterTarget, rectIn, packedColor);
}

/* Clears the raster context (the standard raster clear function) */
RwBool _rwDlRasterClear(void *out, void *inOut, RwInt32 packedColor) {
    RwRect rect;

    rect.x = 0;
    rect.y = 0;
    rect.w = _RwDlRasterTarget->width;
    rect.h = _RwDlRasterTarget->height;
    return _rwDlRasterClearGeneric(_RwDlRasterTarget, &rect, packedColor);
}

/* Sets the raster context (the standard set raster context function) */
RwBool _rwDlSetRasterContext(void *out, void *rasIn, RwInt32 numIn) {
    RwRaster *raster = (RwRaster *)rasIn;

    _RwDlRasterTarget = raster;
    return TRUE;
}
