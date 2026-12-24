/* RenderWare GameCube 2D immediate mode: lines, triangles and primitives of 2D vertices are drawn
 * with an orthographic projection of the frame buffer, through the current camera's raster
 * viewport. */
#include "rw/rwcore.h"
#include <dolphin/gx.h>
#include <dolphin/vi.h>

/* The GX primitive of each RenderWare primitive type */
static GXPrimitive _rwDlPrimConvTbl[7] = {
    0, GX_LINES, GX_LINESTRIP, GX_TRIANGLES, GX_TRIANGLESTRIP, GX_TRIANGLEFAN, GX_POINTS,
};

/* The orthographic projection of the frame buffer; the x and y scales are set for its size */
static f32 projVector[7] = {GX_ORTHOGRAPHIC, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, -1.0f};

/* The position matrix of 2D vertices; the translation is set for the camera raster's offset */
static f32 posMatrix[3][4] = {
    {1.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, -1.0f, 0.0f},
};

/* The projection in use before 2D rendering began */
static f32 _rwDlProjectionMatrix[7];

/* Sets up GX for 2D vertices: their vertex format and color channels, texturing when a texture is
 * set, the frame buffer viewport and projection and the camera raster's offset */
void _rw2DRenderPrimitiveInit(void) {
    RwCamera *camera;
    RwRaster *raster;

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetNumTevStages(1);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);

    if (_RwDlTexture->raster != NULL) {
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        _rwDlTextureRasterFlush();
    } else {
        GXSetNumTexGens(0);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    }

    if (_RwDlRenderMode->field_rendering) {
        GXSetViewportJitter(0.0f, 0.0f, _RwDlRenderMode->fbWidth, _RwDlRenderMode->xfbHeight, 0.0f,
                            1.0f, VIGetNextField() ^ 1);
    } else {
        GXSetViewport(0.0f, 0.0f, _RwDlRenderMode->fbWidth, _RwDlRenderMode->xfbHeight, 0.0f, 1.0f);
    }

    camera = RwEngineInstance->curCamera;
    raster = camera->frameBuffer;
    projVector[1] = 2.0f / _RwDlRenderMode->fbWidth;
    projVector[3] = -2.0f / _RwDlRenderMode->xfbHeight;
    GXGetProjectionv(_rwDlProjectionMatrix);
    GXSetProjectionv(projVector);

    posMatrix[0][3] = 0.5f + raster->nOffsetX;
    posMatrix[1][3] = 0.5f + raster->nOffsetY;
    GXLoadPosMtxImm(posMatrix, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
}

/* Restores GX after 2D vertices: the viewport and scissor of the camera's raster when it is a
 * subraster, and the projection */
static void _rw2DRenderPrimativeTerm(void) {
    RwCamera *camera = RwEngineInstance->curCamera;
    RwRaster *raster = camera->frameBuffer;

    if (raster != raster->parent) {
        if (_RwDlFSAA == 0) {
            if (_RwDlRenderMode->field_rendering) {
                GXSetViewportJitter(raster->nOffsetX, raster->nOffsetY, raster->width,
                                    raster->height, 0.0f, 1.0f, VIGetNextField() ^ 1);
            } else {
                GXSetViewport(raster->nOffsetX, raster->nOffsetY, raster->width, raster->height,
                              0.0f, 1.0f);
            }
            GXSetScissor(raster->nOffsetX, raster->nOffsetY, raster->width, raster->height);
        } else {
            if (_RwDlRenderMode->field_rendering) {
                GXSetViewportJitter(raster->nOffsetX, raster->nOffsetY, raster->width,
                                    raster->height, 0.0f, 1.0f, VIGetNextField() ^ 1);
            } else {
                GXSetViewport(raster->nOffsetX, raster->nOffsetY * 2, raster->width,
                              raster->height * 2, 0.0f, 1.0f);
            }

            if (_RwDlFSAATop != 0) {
                if ((raster->nOffsetY + raster->height) * 2 <= _RwDlHalfHeight + 2) {
                    GXSetScissor(raster->nOffsetX, raster->nOffsetY * 2, _RwDlRenderMode->fbWidth,
                                 raster->height * 2);
                } else if (raster->nOffsetY * 2 > _RwDlHalfHeight + 2) {
                    GXSetScissor(0, 0, _RwDlRenderMode->fbWidth, _RwDlHalfHeight + 2);
                } else {
                    GXSetScissor(raster->nOffsetX, raster->nOffsetY * 2, _RwDlRenderMode->fbWidth,
                                 _RwDlHalfHeight + 2);
                }
                GXSetScissorBoxOffset(0, 0);
            } else {
                if (raster->nOffsetY * 2 >= _RwDlHalfHeight - 2) {
                    GXSetScissor(raster->nOffsetX, raster->nOffsetY * 2, _RwDlRenderMode->fbWidth,
                                 raster->height * 2);
                } else if ((raster->nOffsetY + raster->height) * 2 < _RwDlHalfHeight + 2) {
                    GXSetScissor(0, _RwDlHalfHeight - 2, _RwDlRenderMode->fbWidth,
                                 _RwDlHalfHeight + 2);
                } else {
                    GXSetScissor(raster->nOffsetX, _RwDlHalfHeight - 2, _RwDlRenderMode->fbWidth,
                                 raster->height * 2);
                }
                GXSetScissorBoxOffset(0, _RwDlHalfHeight - 2);
            }
        }
    }
    GXSetProjectionv(_rwDlProjectionMatrix);
}

/* Draws a triangle of 2D vertices */
RwBool _rwDlIm2DRenderTriangle(RwIm2DVertex *verts, RwInt32 numVertices, RwInt32 vert1,
                               RwInt32 vert2, RwInt32 vert3) {
    RwIm2DVertex *dlVert0 = &verts[vert1];
    RwIm2DVertex *dlVert1 = &verts[vert2];
    RwIm2DVertex *dlVert2 = &verts[vert3];

    _rw2DRenderPrimitiveInit();
    GXBegin(GX_TRIANGLES, GX_VTXFMT0, 3);
    if (_RwDlTexture->raster != NULL) {
        _rwDlSendVertexUV(dlVert0);
        _rwDlSendVertexUV(dlVert1);
        _rwDlSendVertexUV(dlVert2);
    } else {
        _rwDlSendVertex(dlVert0);
        _rwDlSendVertex(dlVert1);
        _rwDlSendVertex(dlVert2);
    }
    _rw2DRenderPrimativeTerm();
    return TRUE;
}

/* Draws a line of 2D vertices */
RwBool _rwDlIm2DRenderLine(RwIm2DVertex *verts, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2) {
    RwIm2DVertex *dlVert0 = &verts[vert1];
    RwIm2DVertex *dlVert1 = &verts[vert2];

    _rw2DRenderPrimitiveInit();
    GXBegin(GX_LINES, GX_VTXFMT0, 2);
    if (_RwDlTexture->raster != NULL) {
        _rwDlSendVertexUV(dlVert0);
        _rwDlSendVertexUV(dlVert1);
    } else {
        _rwDlSendVertex(dlVert0);
        _rwDlSendVertex(dlVert1);
    }
    _rw2DRenderPrimativeTerm();
    return TRUE;
}

/* Draws a primitive of 2D vertices */
RwBool _rwDlIm2DRenderPrimitive(RwPrimitiveType primType, RwIm2DVertex *verts,
                                RwInt32 numVertices) {
    _rw2DRenderPrimitiveInit();
    GXBegin(_rwDlPrimConvTbl[primType], GX_VTXFMT0, numVertices);
    switch (primType) {
    case rwPRIMTYPEPOLYLINE:
    case rwPRIMTYPETRISTRIP:
    case rwPRIMTYPETRIFAN:
        if (_RwDlTexture->raster != NULL) {
            while (numVertices--) {
                _rwDlSendVertexUV(verts);
                verts++;
            }
        } else {
            while (numVertices--) {
                _rwDlSendVertex(verts);
                verts++;
            }
        }
        break;
    case rwPRIMTYPELINELIST: {
        RwInt32 numLines = numVertices >> 1;

        if (_RwDlTexture->raster != NULL) {
            while (numLines--) {
                _rwDlSendVertexUV(&verts[0]);
                _rwDlSendVertexUV(&verts[1]);
                verts += 2;
            }
        } else {
            while (numLines--) {
                _rwDlSendVertex(&verts[0]);
                _rwDlSendVertex(&verts[1]);
                verts += 2;
            }
        }
        break;
    }
    case rwPRIMTYPETRILIST: {
        RwInt32 numTriangles = numVertices / 3;

        if (_RwDlTexture->raster != NULL) {
            while (numTriangles--) {
                _rwDlSendVertexUV(&verts[0]);
                _rwDlSendVertexUV(&verts[1]);
                _rwDlSendVertexUV(&verts[2]);
                verts += 3;
            }
        } else {
            while (numTriangles--) {
                _rwDlSendVertex(&verts[0]);
                _rwDlSendVertex(&verts[1]);
                _rwDlSendVertex(&verts[2]);
                verts += 3;
            }
        }
        break;
    }
    default:
        RWERRORCORE((E_RX_INVALIDPRIMTYPE));
        break;
    }
    _rw2DRenderPrimativeTerm();
    return TRUE;
}

/* Draws an indexed primitive of 2D vertices */
RwBool _rwDlIm2DRenderIndexedPrimitive(RwPrimitiveType primType, RwIm2DVertex *verts,
                                       RwInt32 numVertices, RwImVertexIndex *indices,
                                       RwInt32 numIndices) {
    _rw2DRenderPrimitiveInit();
    GXBegin(_rwDlPrimConvTbl[primType], GX_VTXFMT0, numIndices);
    switch (primType) {
    case rwPRIMTYPEPOLYLINE:
    case rwPRIMTYPETRISTRIP:
    case rwPRIMTYPETRIFAN:
        if (_RwDlTexture->raster != NULL) {
            while (numIndices--) {
                RwIm2DVertex *curVert = &verts[*indices++];

                _rwDlSendVertexUV(curVert);
            }
        } else {
            while (numIndices--) {
                RwIm2DVertex *curVert = &verts[*indices++];

                _rwDlSendVertex(curVert);
            }
        }
        break;
    case rwPRIMTYPELINELIST: {
        RwInt32 numLines = numIndices >> 1;

        if (_RwDlTexture->raster != NULL) {
            while (numLines--) {
                RwIm2DVertex *curVert;

                curVert = &verts[indices[0]];
                _rwDlSendVertexUV(curVert);
                curVert = &verts[indices[1]];
                _rwDlSendVertexUV(curVert);
                indices += 2;
            }
        } else {
            while (numLines--) {
                RwIm2DVertex *curVert;

                curVert = &verts[indices[0]];
                _rwDlSendVertex(curVert);
                curVert = &verts[indices[1]];
                _rwDlSendVertex(curVert);
                indices += 2;
            }
        }
        break;
    }
    case rwPRIMTYPETRILIST: {
        RwInt32 numTriangles = numIndices / 3;

        if (_RwDlTexture->raster != NULL) {
            while (numTriangles--) {
                RwIm2DVertex *curVert;

                curVert = &verts[indices[0]];
                _rwDlSendVertexUV(curVert);
                curVert = &verts[indices[1]];
                _rwDlSendVertexUV(curVert);
                curVert = &verts[indices[2]];
                _rwDlSendVertexUV(curVert);
                indices += 3;
            }
        } else {
            while (numTriangles--) {
                RwIm2DVertex *curVert;

                curVert = &verts[indices[0]];
                _rwDlSendVertex(curVert);
                curVert = &verts[indices[1]];
                _rwDlSendVertex(curVert);
                curVert = &verts[indices[2]];
                _rwDlSendVertex(curVert);
                indices += 3;
            }
        }
        break;
    }
    default:
        RWERRORCORE((E_RX_INVALIDPRIMTYPE));
        break;
    }
    _rw2DRenderPrimativeTerm();
    return TRUE;
}
