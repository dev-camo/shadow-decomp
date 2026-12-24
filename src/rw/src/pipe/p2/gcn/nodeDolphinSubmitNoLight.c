/* RenderWare immediate mode 3D, GameCube: the nodes of the Im3D pipelines. The transform node
 * keeps the transform's pool; the render node sends its vertices, in order or indexed, straight
 * to the GX FIFO, unlit and coloured by the vertex colours. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>

/* the GX primitive of each RenderWare primitive type */
static GXPrimitive _rwDlPrimConvTbl[] = {
    (GXPrimitive)0,   GX_LINES,       GX_LINESTRIP, GX_TRIANGLES,
    GX_TRIANGLESTRIP, GX_TRIANGLEFAN, GX_POINTS,
};

static rwIm3DPool *_rwDlImmPool; /* the pool of the transform being rendered */

/* Keeps the transform's pool for the render node */
static RwBool _rwDlImmInstanceNode(RxPipelineNode *self, const RxPipelineNodeParam *params) {
    _rwDlImmPool = params->dataParam;
    return TRUE;
}

RxNodeDefinition *RxNodeDefinitionGetGameCubeImmInstance(void) {
    static RwChar _ImmInstance_csl[] = "ImmInstance.csl";

    static RxNodeDefinition nodeImmInstanceCSL = {
        _ImmInstance_csl,         {_rwDlImmInstanceNode, NULL, NULL, NULL, NULL, NULL, NULL},
        {0, NULL, NULL, 0, NULL}, 0,
        rxNODEDEFCONST,           0,
    };

    return &nodeImmInstanceCSL;
}

/* Sets the vertex format (positions, colours and, with rwIM3D_VERTEXUV, texture coordinates),
 * unlit vertex colour channels and one TEV stage, textured or not, for the stash's vertices */
static void _rw3DRenderPrimitiveInit(_rwIm3DPoolStash *stash) {
    _rwDlTransformSetup(stash->ltm, FALSE);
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
    if (stash->flags & rwIM3D_VERTEXUV) {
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
}

/* Renders the pool's vertices as its primitive */
static RwBool DlSubmitNode(RxPipelineNode *self, const RxPipelineNodeParam *params) {
    RxObjSpace3DVertex *verts = _rwDlImmPool->elements;
    _rwIm3DPoolStash *stash = &_rwDlImmPool->stash;

    if (stash->indices != NULL) {
        RwImVertexIndex *indices = stash->indices;

        _rw3DRenderPrimitiveInit(stash);
        GXBegin(_rwDlPrimConvTbl[stash->primType], GX_VTXFMT0, stash->numIndices);
        switch (stash->primType) {
        case rwPRIMTYPETRISTRIP:
        case rwPRIMTYPETRIFAN:
        case rwPRIMTYPEPOLYLINE: {
            RwUInt16 numVertices = stash->numIndices;

            if (stash->flags & rwIM3D_VERTEXUV) {
                while (numVertices--) {
                    RxObjSpace3DVertex *vert = &verts[*indices++];

                    _rwDlSendVertexUV(vert);
                }
            } else {
                while (numVertices--) {
                    RxObjSpace3DVertex *vert = &verts[*indices++];

                    _rwDlSendVertex(vert);
                }
            }
            break;
        }
        case rwPRIMTYPETRILIST: {
            RwUInt16 numTriangles = stash->numIndices / 3;

            if (stash->flags & rwIM3D_VERTEXUV) {
                while (numTriangles--) {
                    RxObjSpace3DVertex *vert;

                    vert = &verts[indices[0]];
                    _rwDlSendVertexUV(vert);
                    vert = &verts[indices[1]];
                    _rwDlSendVertexUV(vert);
                    vert = &verts[indices[2]];
                    _rwDlSendVertexUV(vert);
                    indices += 3;
                }
            } else {
                while (numTriangles--) {
                    RxObjSpace3DVertex *vert;

                    vert = &verts[indices[0]];
                    _rwDlSendVertex(vert);
                    vert = &verts[indices[1]];
                    _rwDlSendVertex(vert);
                    vert = &verts[indices[2]];
                    _rwDlSendVertex(vert);
                    indices += 3;
                }
            }
            break;
        }
        case rwPRIMTYPELINELIST: {
            RwUInt16 numLines = stash->numIndices >> 1;

            if (stash->flags & rwIM3D_VERTEXUV) {
                while (numLines--) {
                    RxObjSpace3DVertex *vert;

                    vert = &verts[indices[0]];
                    _rwDlSendVertexUV(vert);
                    vert = &verts[indices[1]];
                    _rwDlSendVertexUV(vert);
                    indices += 2;
                }
            } else {
                while (numLines--) {
                    RxObjSpace3DVertex *vert;

                    vert = &verts[indices[0]];
                    _rwDlSendVertex(vert);
                    vert = &verts[indices[1]];
                    _rwDlSendVertex(vert);
                    indices += 2;
                }
            }
            break;
        }
        default:
            RWERRORCORE((E_RX_INVALIDPRIMTYPE));
            break;
        }
    } else {
        _rw3DRenderPrimitiveInit(stash);
        GXBegin(_rwDlPrimConvTbl[stash->primType], GX_VTXFMT0, _rwDlImmPool->numElements);
        switch (stash->primType) {
        case rwPRIMTYPETRISTRIP:
        case rwPRIMTYPETRIFAN:
        case rwPRIMTYPEPOLYLINE: {
            RwUInt16 numVertices = _rwDlImmPool->numElements;

            if (stash->flags & rwIM3D_VERTEXUV) {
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
        }
        case rwPRIMTYPETRILIST: {
            RwUInt16 numTriangles = _rwDlImmPool->numElements / 3;

            if (stash->flags & rwIM3D_VERTEXUV) {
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
        case rwPRIMTYPELINELIST: {
            RwUInt16 numLines = _rwDlImmPool->numElements >> 1;

            if (stash->flags & rwIM3D_VERTEXUV) {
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
        default:
            RWERRORCORE((E_RX_INVALIDPRIMTYPE));
            break;
        }
    }
    return TRUE;
}

RxNodeDefinition *RxNodeDefinitionGetGameCubeSubmitNoLight(void) {
    static RwChar _SubmitNoLight_csl[] = "SubmitNoLight.csl";

    static RxNodeDefinition nodeDlSubmitNoLightCSL = {
        _SubmitNoLight_csl,       {DlSubmitNode, NULL, NULL, NULL, NULL, NULL, NULL},
        {0, NULL, NULL, 0, NULL}, 0,
        rxNODEDEFCONST,           0,
    };

    return &nodeDlSubmitNoLightCSL;
}
