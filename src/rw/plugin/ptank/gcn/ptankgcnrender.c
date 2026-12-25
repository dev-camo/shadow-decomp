/* RenderWare particle tank plugin (plugin ID 0x12F), GameCube: the lighting and render callbacks of
 * the tank pipeline, which set up GX for the tank's streams and run its particle kernel
 * (hand-written assembly, one of the files ptankgcn_nc_*.c and ptankgcn_cc_*.c). */
#include "rw/rpptank.h"
#include <dolphin/gx.h>

static const GXColor OpaqueWhite = {255, 255, 255, 255};
static const GXColor OpaqueBlack = {0, 0, 0, 255};

/* The lighting callback of the tank pipeline: only tanks with normals are lit */
void *_rxPTankGameCubeLightingCallback(void *object, RxGameCubePipeData *pipeData) {
    if ((pipeData->flags & rpGEOMETRYNORMALS) == rpGEOMETRYNORMALS) {
        _rxGCAtomicDefaultLightingCallback(object, pipeData);
    } else {
        pipeData->lightMask = 0;
        pipeData->ambientLight = FALSE;
        pipeData->numLights = 0;
    }
    return object;
}

/* Draws the active particles of a tank as quads with its kernel */
static inline void PTankGameCubeVtxRender(RpAtomic *atomic) {
    RpPTankAtomicExtPrv *pTankPrvData = PTANKEXT(atomic);
    RpGeometry *geometry = atomic->geometry;
    RpPTankData *pTankData = &pTankPrvData->publicData;
    PTankKernel vtxRender = (PTankKernel)pTankPrvData->insPosCB;
    RwUInt16 actPCount = pTankPrvData->actPCount;
    RwUInt32 flags = pTankPrvData->platFlags;
    RpGameCubeVtxFmt *vtxFmt;
    register RwUInt32 posGQR; /* asm operands need registers */
    register RwUInt32 normGQR;

    GXBegin(GX_QUADS, GX_VTXFMT0, pTankPrvData->actPCount * 4);

    /* the kernels write positions and normals to the vertex FIFO with paired-single quantized
     * stores */
    posGQR = 0;
    normGQR = posGQR;
    vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    if (vtxFmt != NULL) {
        /* GX component type to quantization type, and the scale of normals */
        RwUInt8 vtxFmtTypeConvTable[5] = {4, 6, 5, 7, 0};
        RwUInt8 vtxFmtNormConvTable[5] = {0, 6, 0, 14, 0};

        posGQR = (vtxFmt->posFrac << 8) | vtxFmtTypeConvTable[vtxFmt->pos];
        posGQR |= posGQR << 16;
        normGQR = vtxFmtTypeConvTable[vtxFmt->norm] | (vtxFmtNormConvTable[vtxFmt->norm] << 8);
        normGQR |= normGQR << 16;
    }
    // clang-format off
    asm {
        mtspr GQR6, posGQR
        mtspr GQR7, normGQR
    }
    // clang-format on

    vtxRender(actPCount, flags, pTankData);
}

/* The render callback of the tank pipeline: sets up GX for the tank's streams and runs its
 * particle kernel */
RpAtomic *_rxPTankGameCubeRenderCallBack(RpAtomic *object, RxGameCubePipeData *pipeData) {
    GXColorSrc chanAmbSrc;
    GXColorSrc chanMatSrc;
    GXBool lightingEnable;
    RpGameCubeVtxFmt *fmt;
    RwUInt32 flags;
    RpPTankAtomicExtPrv *pTankPrvData;
    RwRGBA ambient;
    RpMeshHeader *meshHeader;
    RwTexture *texture;

    pTankPrvData = PTANKEXT(object);
    flags = pTankPrvData->platFlags;
    fmt = GAMECUBEVERTEXFORMAT(object->geometry);

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, fmt->pos, fmt->posFrac);
    if (pipeData->flags & rpGEOMETRYNORMALS) {
        GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, fmt->norm, 0);
    }
    if (pipeData->flags & rpGEOMETRYPRELIT) {
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, fmt->preLight, 0);
    }
    if (pipeData->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, fmt->texCoord[0], fmt->texCoordFrac[0]);
    }
    _rwDlTransformSetup(NULL, (pipeData->flags >> 4) & 1);

    /* RwRGBA and GXColor share their layout (four bytes, red first), so colors are passed as is */
    if (pipeData->numLights > 0) {
        lightingEnable = GX_TRUE;
        if (flags & PTANKPLATFLAGCOLORSTREAMS) {
            chanAmbSrc = GX_SRC_VTX;
        } else {
            chanAmbSrc = GX_SRC_REG;
            if (flags & PTANKPLATFLAGCNSCOLOR) {
                GXSetChanAmbColor(GX_COLOR0A0, *(GXColor *)&pTankPrvData->publicData.cColor);
            } else if (pipeData->ambientLight) {
                RwRGBAFromRwRGBAReal(&ambient, &pipeData->ambientLightColor);
                GXSetChanAmbColor(GX_COLOR0A0, *(GXColor *)&ambient);
            } else {
                GXSetChanAmbColor(GX_COLOR0A0, OpaqueBlack);
            }
        }
        chanMatSrc = GX_SRC_REG;
        GXSetChanMatColor(GX_COLOR0A0, OpaqueWhite);
    } else {
        lightingEnable = GX_FALSE;
        chanAmbSrc = GX_SRC_REG;
        if (flags & PTANKPLATFLAGCNSCOLOR) {
            chanMatSrc = GX_SRC_REG;
            GXSetChanMatColor(GX_COLOR0A0, *(GXColor *)&pTankPrvData->publicData.cColor);
        } else if (flags & PTANKPLATFLAGCOLORSTREAMS) {
            chanMatSrc = GX_SRC_VTX;
        } else {
            chanMatSrc = GX_SRC_REG;
            if (pipeData->ambientLight) {
                RwRGBAFromRwRGBAReal(&ambient, &pipeData->ambientLightColor);
                GXSetChanMatColor(GX_COLOR0A0, *(GXColor *)&ambient);
            } else {
                GXSetChanMatColor(GX_COLOR0A0, OpaqueBlack);
            }
        }
    }

    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, lightingEnable, chanAmbSrc, chanMatSrc, pipeData->lightMask,
                  GX_DF_CLAMP, GX_AF_SPOT);
    GXSetChanCtrl(GX_ALPHA0, lightingEnable, chanAmbSrc, chanMatSrc, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetNumTevStages(1);

    if (pipeData->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    } else {
        GXSetNumTexGens(0);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    }

    meshHeader = pipeData->meshHeader;
    if (pipeData->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        texture = ((RpMesh *)(meshHeader + 1))->material->texture;
        _rwDlTextureSet(texture, 0);
        if (texture != NULL && texture->raster != NULL) {
            _rwDlRenderStateSetZCompLoc(
                (RWPLUGINOFFSET(RwGameCubeRasterExtension, texture->raster->parent,
                                _RwGameCubeRasterExtOffset)
                     ->flags &
                 1) ^
                1);
        } else {
            _rwDlRenderStateSetZCompLoc(TRUE);
        }
    } else {
        _rwDlRenderStateSetZCompLoc(TRUE);
    }

    PTankGameCubeVtxRender(object);
    return object;
}
