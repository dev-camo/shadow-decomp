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
 * unlit vertex colour channels and one TEV stage, textured or not, for the pool's vertices */
static inline void Im3DSetVertexFormat(rwIm3DPool *pool) {
    _rwDlTransformSetup(pool->stash.ltm, FALSE);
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
    if (pool->stash.flags & rwIM3D_VERTEXUV) {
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

/* Sends a vertex's position and colour, and its texture coordinates for the textured format */
static inline void Im3DSendVertex(RwIm3DVertex *vertex) {
    GXPosition3f32(vertex->x, vertex->y, vertex->z);
    GXColor4u8(vertex->r, vertex->g, vertex->b, vertex->a);
}

static inline void Im3DSendVertexUV(RwIm3DVertex *vertex) {
    GXPosition3f32(vertex->x, vertex->y, vertex->z);
    GXColor4u8(vertex->r, vertex->g, vertex->b, vertex->a);
    GXTexCoord2f32(vertex->u, vertex->v);
}

/* Renders the pool's vertices as its primitive */
static RwBool DlSubmitNode(RxPipelineNode *self, const RxPipelineNodeParam *params) {
    rwIm3DPool *pool = _rwDlImmPool;
    RwIm3DVertex *vertices = pool->elements;
    RwUInt16 count;

    if (pool->stash.indices != NULL) {
        RwImVertexIndex *indices = pool->stash.indices;

        Im3DSetVertexFormat(pool);
        GXBegin(_rwDlPrimConvTbl[pool->stash.primType], GX_VTXFMT0, pool->stash.numIndices);
        switch (pool->stash.primType) {
        case rwPRIMTYPETRISTRIP:
        case rwPRIMTYPETRIFAN:
        case rwPRIMTYPEPOLYLINE:
            count = pool->stash.numIndices;
            if (pool->stash.flags & rwIM3D_VERTEXUV) {
                while (count--) {
                    RwIm3DVertex *vertex = &vertices[*indices++];

                    Im3DSendVertexUV(vertex);
                }
            } else {
                while (count--) {
                    RwIm3DVertex *vertex = &vertices[*indices++];

                    Im3DSendVertex(vertex);
                }
            }
            break;
        case rwPRIMTYPETRILIST:
            count = pool->stash.numIndices / 3;
            if (pool->stash.flags & rwIM3D_VERTEXUV) {
                while (count--) {
                    Im3DSendVertexUV(&vertices[indices[0]]);
                    Im3DSendVertexUV(&vertices[indices[1]]);
                    Im3DSendVertexUV(&vertices[indices[2]]);
                    indices += 3;
                }
            } else {
                while (count--) {
                    Im3DSendVertex(&vertices[indices[0]]);
                    Im3DSendVertex(&vertices[indices[1]]);
                    Im3DSendVertex(&vertices[indices[2]]);
                    indices += 3;
                }
            }
            break;
        case rwPRIMTYPELINELIST:
            count = pool->stash.numIndices >> 1;
            if (pool->stash.flags & rwIM3D_VERTEXUV) {
                while (count--) {
                    Im3DSendVertexUV(&vertices[indices[0]]);
                    Im3DSendVertexUV(&vertices[indices[1]]);
                    indices += 2;
                }
            } else {
                while (count--) {
                    Im3DSendVertex(&vertices[indices[0]]);
                    Im3DSendVertex(&vertices[indices[1]]);
                    indices += 2;
                }
            }
            break;
        default:
            RWERRORCORE((E_RX_INVALIDPRIMTYPE));
            break;
        }
    } else {
        Im3DSetVertexFormat(pool);
        /* this branch reads the vertex count through the pool pointer each time, as the original
         * does */
        GXBegin(_rwDlPrimConvTbl[pool->stash.primType], GX_VTXFMT0, _rwDlImmPool->numElements);
        switch (pool->stash.primType) {
        case rwPRIMTYPETRISTRIP:
        case rwPRIMTYPETRIFAN:
        case rwPRIMTYPEPOLYLINE:
            count = _rwDlImmPool->numElements;
            if (pool->stash.flags & rwIM3D_VERTEXUV) {
                while (count--) {
                    Im3DSendVertexUV(vertices);
                    vertices++;
                }
            } else {
                while (count--) {
                    Im3DSendVertex(vertices);
                    vertices++;
                }
            }
            break;
        case rwPRIMTYPETRILIST:
            count = _rwDlImmPool->numElements / 3;
            if (pool->stash.flags & rwIM3D_VERTEXUV) {
                while (count--) {
                    Im3DSendVertexUV(&vertices[0]);
                    Im3DSendVertexUV(&vertices[1]);
                    Im3DSendVertexUV(&vertices[2]);
                    vertices += 3;
                }
            } else {
                while (count--) {
                    Im3DSendVertex(&vertices[0]);
                    Im3DSendVertex(&vertices[1]);
                    Im3DSendVertex(&vertices[2]);
                    vertices += 3;
                }
            }
            break;
        case rwPRIMTYPELINELIST:
            count = _rwDlImmPool->numElements >> 1;
            if (pool->stash.flags & rwIM3D_VERTEXUV) {
                while (count--) {
                    Im3DSendVertexUV(&vertices[0]);
                    Im3DSendVertexUV(&vertices[1]);
                    vertices += 2;
                }
            } else {
                while (count--) {
                    Im3DSendVertex(&vertices[0]);
                    Im3DSendVertex(&vertices[1]);
                    vertices += 2;
                }
            }
            break;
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
