/* RenderWare material effects plugin (plugin ID 0x120), GameCube multi-texture effects: the engine
 * plugin (plugin ID 0x129) with the frames effects can project from, setting up the GX state of an
 * effect and rendering a mesh with it. */
#include "rw/rpmatfx.h"
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <string.h>
#include "layout_check.h"

/* Texture matrix sources: the object's LTM, the camera's view, or (from 16) one of the engine's
 * projection frames (inferred) */
#define rpMTGCNSOURCELTM 2
#define rpMTGCNSOURCECAMERA 3
#define rpMTGCNSOURCEFRAME0 16

/* The colour channel of a TEV stage whose channel is one of the colour channels. The original loads
 * one of the two values after a branch (0x804A667C to 0x804A6688); for two integers the compiler
 * would compute 1 or 2 from the effect's flag. */
typedef enum _TevRasSrc {
    NATevRasSrc = 0,
    TEVRAS_NORM = 1, /* the stage's own */
    TEVRAS_CH0A0 = 2 /* channel 0 */
} _TevRasSrc;

/* The GameCube engine plugin's globals: frames that texture matrices can project from (name
 * inferred) */
typedef struct MTGameCubeGlobals {
    /* 0x0 */ RwUInt32 numFrames;
    /* 0x4 */ RwFrame **frames;
} MTGameCubeGlobals;
CHECK_SIZEOF(MTGameCubeGlobals, 0x8);

RwInt32 _rpGameCubeMTEngineOffset; /* engine plugin offset */

/* the engine plugin's globals (name inferred) */
#define MTGAMECUBEGLOBALS()                                                                        \
    RWPLUGINOFFSET(MTGameCubeGlobals, RwEngineInstance, _rpGameCubeMTEngineOffset)

static void *GameCubeMTOpen(void *instance, RwInt32 offset, RwInt32 size) {
    memset(MTGAMECUBEGLOBALS(), 0, sizeof(MTGameCubeGlobals));
    return instance;
}

static void *GameCubeMTClose(void *instance, RwInt32 offset, RwInt32 size) {
    return instance;
}

/* Sets up a TEV stage. The casts of the byte flags to GXBool are the original's: with them the
 * compiler loads the flag before the other arguments (0x804A67E8, 0x804A6884 and 0x804A68A0),
 * without them in argument order. */
static inline RwBool GameCubeMTEffectSetupTevStage(RwUInt32 index, MTEffectGameCubeTevStage *stage,
                                                   _TevRasSrc rasSrc) {
    GXTevStageID tevStageID = (GXTevStageID)index;
    GXChannelID channelID;

    if (stage->indirect != 0) {
        MTEffectGameCubeIndirect ind;

        RpGameCubeTevIndUnpack(&ind, &stage->indirect);
        GXSetTevIndirect(tevStageID, ind.indStage, ind.format, ind.biasSel, ind.matrixSel,
                         ind.wrapS, ind.wrapT, (GXBool)ind.addPrev, (GXBool)ind.utcLod,
                         ind.alphaSel);
    } else {
        GXSetTevDirect(tevStageID);
    }
    GXSetTevColorIn(tevStageID, stage->colorIn[0], stage->colorIn[1], stage->colorIn[2],
                    stage->colorIn[3]);
    GXSetTevAlphaIn(tevStageID, stage->alphaIn[0], stage->alphaIn[1], stage->alphaIn[2],
                    stage->alphaIn[3]);
    channelID = stage->color;
    if (channelID <= GX_COLOR1A1 && rasSrc == TEVRAS_CH0A0) {
        channelID = GX_COLOR0A0;
    }
    GXSetTevOrder(tevStageID, stage->texCoord, stage->texMap, channelID);
    GXSetTevKColorSel(tevStageID, stage->kColorSel);
    GXSetTevKAlphaSel(tevStageID, stage->kAlphaSel);
    GXSetTevColorOp(tevStageID, stage->colorOp, stage->colorBias, stage->colorScale,
                    (GXBool)stage->colorClamp, stage->colorOut);
    GXSetTevAlphaOp(tevStageID, stage->alphaOp, stage->alphaBias, stage->alphaScale,
                    (GXBool)stage->alphaClamp, stage->alphaOut);
    return TRUE;
}

/* The matrix a texture matrix source projects from, combined with the object's LTM: a projection
 * frame's inverse LTM, the camera's view or the LTM itself; NULL for an unknown source */
static RwMatrix *GetTexFrameMatrix(RwInt32 source, RwMatrix *ltm, RwMatrix *result) {
    if (source >= rpMTGCNSOURCEFRAME0) {
        MTGameCubeGlobals *globals = MTGAMECUBEGLOBALS();
        RwUInt32 index = source - rpMTGCNSOURCEFRAME0;
        RwUInt32 numFrames = globals->numFrames;
        RwFrame **frames = globals->frames;

        if (index < numFrames && frames != NULL && frames[index] != NULL) {
            if (ltm != NULL) {
                RwMatrix inverse;

                RwMatrixInvert(&inverse, RwFrameGetLTM(frames[index]));
                RwMatrixMultiply(result, ltm, &inverse);
            } else {
                RwMatrixInvert(result, RwFrameGetLTM(frames[index]));
            }
            return result;
        }
        if (ltm != NULL) {
            return ltm;
        }
        RwMatrixSetIdentity(result);
        return result;
    } else if (source == rpMTGCNSOURCECAMERA) {
        RwMatrix *matrix;

        if (ltm != NULL) {
            RwMatrixMultiply(result, ltm, &_RwDlInvCamLTM);
            matrix = result;
        } else {
            matrix = &_RwDlInvCamLTM;
        }
        return matrix;
    } else if (source == rpMTGCNSOURCELTM) {
        if (ltm != NULL) {
            return ltm;
        }
        return NULL;
    }
    return NULL;
}

/* Sets up the GX state of a GameCube effect for a material's texture set: the TEV colours, the
 * texture and indirect matrices, the indirect and TEV stages, the texture coordinate generators
 * (whose texture coordinates follow the material's coordinate sets), alpha testing and blending. */
RpMTEffect *_rpGameCubeMTEffectSend(RpMTEffect *effect, RwUInt32 numTextures, const RwUInt8 *coords,
                                    RwMatrix *ltm) {
    MTEffectGameCube *data = RpGameCubeMTEffectGetConfig(effect);
    _TevRasSrc rasSrc;
    RwInt8 texMapOfTexCoord[GX_MAX_TEXCOORD];
    RwInt32 i;

    if (data->flags & rpMTGCNEFFECTTEVCOLORS) {
        GXSetTevColorS10(GX_TEVREG0, data->tevColors[0]);
        GXSetTevColorS10(GX_TEVREG1, data->tevColors[1]);
        GXSetTevColorS10(GX_TEVREG2, data->tevColors[2]);
        GXSetTevColorS10(GX_TEVPREV, data->tevColors[3]);
    }
    if (data->flags & rpMTGCNEFFECTKCOLORS) {
        GXSetTevKColor(GX_KCOLOR0, data->kColors[0]);
        GXSetTevKColor(GX_KCOLOR1, data->kColors[1]);
        GXSetTevKColor(GX_KCOLOR2, data->kColors[2]);
        GXSetTevKColor(GX_KCOLOR3, data->kColors[3]);
    }
    if (data->flags & rpMTGCNEFFECTENVMATRIX) {
        RwMatrix objectMatrix;
        RwMatrix *matrix;
        Mtx texMatrix;

        if (ltm != NULL) {
            matrix = RwMatrixMultiply(&objectMatrix, ltm, &_RwDlInvCamLTM);
        } else {
            matrix = &_RwDlInvCamLTM;
        }
        texMatrix[0][0] = -0.5f * matrix->right.x;
        texMatrix[0][1] = -0.5f * matrix->up.x;
        texMatrix[0][2] = -0.5f * matrix->at.x;
        texMatrix[0][3] = 0.5f;
        texMatrix[1][0] = -0.5f * matrix->right.y;
        texMatrix[1][1] = -0.5f * matrix->up.y;
        texMatrix[1][2] = -0.5f * matrix->at.y;
        texMatrix[1][3] = 0.5f;
        GXLoadTexMtxImm(texMatrix, GX_TEXMTX0, GX_MTX2x4);
    }

    for (i = 0; i < data->numTexMtx; i++) {
        MTEffectGameCubeTexMtx *texMtx = &data->texMtx[i];
        RwMatrix sourceMatrix;
        RwMatrix *source = GetTexFrameMatrix(texMtx->source, ltm, &sourceMatrix);

        if (source != NULL) {
            Mtx sourceMtx;
            Mtx result;

            sourceMtx[0][0] = source->right.x;
            sourceMtx[0][1] = source->up.x;
            sourceMtx[0][2] = source->at.x;
            sourceMtx[1][0] = source->right.y;
            sourceMtx[1][1] = source->up.y;
            sourceMtx[1][2] = source->at.y;
            sourceMtx[2][0] = source->right.z;
            sourceMtx[2][1] = source->up.z;
            sourceMtx[2][2] = source->at.z;
            if (texMtx->flags & rpMTGCNTEXMTXTRANSLATION) {
                sourceMtx[0][3] = source->pos.x;
                sourceMtx[1][3] = source->pos.y;
                sourceMtx[2][3] = source->pos.z;
            } else {
                sourceMtx[0][3] = 0.0f;
                sourceMtx[1][3] = 0.0f;
                sourceMtx[2][3] = 0.0f;
            }
            PSMTXConcat(texMtx->matrix, sourceMtx, result);
            GXLoadTexMtxImm(result, texMtx->id,
                            (texMtx->flags & rpMTGCNTEXMTX2X4) ? GX_MTX2x4 : GX_MTX3x4);
        } else {
            GXLoadTexMtxImm(texMtx->matrix, texMtx->id,
                            (texMtx->flags & rpMTGCNTEXMTX2X4) ? GX_MTX2x4 : GX_MTX3x4);
        }
    }

    for (i = 0; i < data->numIndMtx; i++) {
        MTEffectGameCubeIndMtx *indMtx = &data->indMtx[i];
        RwMatrix sourceMatrix;
        RwMatrix *source = GetTexFrameMatrix(indMtx->source, ltm, &sourceMatrix);
        RwReal(*offset)[3];
        RwReal combined[2][3];

        if (source != NULL) {
            combined[0][0] = indMtx->offset[0][0] * source->right.x +
                             indMtx->offset[0][1] * source->right.y +
                             indMtx->offset[0][2] * source->right.z;
            combined[0][1] = indMtx->offset[0][0] * source->up.x +
                             indMtx->offset[0][1] * source->up.y +
                             indMtx->offset[0][2] * source->up.z;
            combined[0][2] = indMtx->offset[0][0] * source->at.x +
                             indMtx->offset[0][1] * source->at.y +
                             indMtx->offset[0][2] * source->at.z;
            combined[1][0] = indMtx->offset[1][0] * source->right.x +
                             indMtx->offset[1][1] * source->right.y +
                             indMtx->offset[1][2] * source->right.z;
            combined[1][1] = indMtx->offset[1][0] * source->up.x +
                             indMtx->offset[1][1] * source->up.y +
                             indMtx->offset[1][2] * source->up.z;
            combined[1][2] = indMtx->offset[1][0] * source->at.x +
                             indMtx->offset[1][1] * source->at.y +
                             indMtx->offset[1][2] * source->at.z;
            offset = combined;
        } else {
            offset = indMtx->offset;
        }
        GXSetIndTexMtx(indMtx->id, offset, (RwInt8)indMtx->scaleExp);
    }

    rasSrc = (data->flags & rpMTGCNEFFECTCOLOR0) ? TEVRAS_CH0A0 : TEVRAS_NORM;
    for (i = 0; i < data->numTexGens; i++) {
        texMapOfTexCoord[i] = -1;
    }

    if (data->numIndStages != 0) {
        GXSetNumIndStages(data->numIndStages);
        for (i = 0; i < data->numIndStages; i++) {
            MTEffectGameCubeIndStage *indStage = &data->indStages[i];

            if (!(indStage->flags & rpMTGCNDISABLED)) {
                GXSetIndTexOrder(i, indStage->texCoord, indStage->texMap);
                GXSetIndTexCoordScale(i, indStage->scaleS, indStage->scaleT);
                texMapOfTexCoord[indStage->texCoord] = indStage->texMap;
            }
        }
    }

    if (data->numTevStages != 0) {
        GXSetNumTevStages(data->numTevStages);
        for (i = 0; i < data->numTevStages; i++) {
            MTEffectGameCubeTevStage *tev = &data->tevStages[i];

            if (tev->flags & rpMTGCNDISABLED) {
                continue;
            }
            GameCubeMTEffectSetupTevStage(i, tev, rasSrc);
            texMapOfTexCoord[tev->texCoord] = tev->texMap;
        }
    }

    GXSetNumTexGens(data->numTexGens);
    for (i = 0; i < data->numTexGens; i++) {
        MTEffectGameCubeTexGen *texGen = &data->texGens[i];
        GXTexGenSrc src;

        if (texGen->flags & rpMTGCNDISABLED) {
            continue;
        }
        src = texGen->src;
        if (coords != NULL && src >= GX_TG_TEX0 && src <= GX_TG_TEX7 && texMapOfTexCoord[i] >= 0) {
            src = coords[texMapOfTexCoord[i]] + GX_TG_TEX0;
        }
        GXSetTexCoordGen2(i, texGen->func, src, texGen->mtx,
                          (texGen->flags & rpMTGCNTEXGENNORMALIZE) != 0, texGen->postMtx);
        if (texGen->flags & rpMTGCNTEXGENSCALEMANUALLY) {
            GXSetTexCoordScaleManually(i, GX_TRUE, texGen->scaleS, texGen->scaleT);
        }
    }

    if (data->flags & rpMTGCNEFFECTALPHATEST) {
        _rwDlRenderStateSetZCompLoc(FALSE);
    } else {
        _rwDlRenderStateSetZCompLoc(TRUE);
    }
    if (data->flags & rpMTGCNEFFECTBLEND) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)data->srcBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)data->dstBlend);
    }
    return effect;
}

/* Undoes what an effect set and later rendering does not set itself.
 * The compiler expanded this function in _rpGameCubeMTMeshRenderCallBack. A debug build of another
 * GameCube game with this version of the library has it as a function of its own, with this name,
 * parameter and variables. */
static inline void _rpGameCubeMTEffectClean(RpMTEffect *effect) {
    MTEffectGameCube *config = RpGameCubeMTEffectGetConfig(effect);
    RwInt32 i;

    for (i = 0; i < config->numTexGens; i++) {
        if (config->texGens[i].flags & rpMTGCNTEXGENSCALEMANUALLY) {
            GXSetTexCoordScaleManually(i, GX_FALSE, 0, 0);
        }
    }
    if (config->numIndStages != 0) {
        GXSetNumIndStages(0);
        for (i = 0; i < config->numIndStages; i++) {
            GXSetIndTexCoordScale(i, GX_ITS_1, GX_ITS_1);
        }
        for (i = 0; i < config->numTevStages; i++) {
            if (config->tevStages[i].indirect != 0) {
                GXSetTevDirect(i);
            }
        }
    }
}

void _rpGameCubeMTMeshRenderCallBack(RpGameCubeDisplayList *displayList, RpMaterial *material,
                                     RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh,
                                     RwMatrix *ltm) {
    RpMultiTexture *multiTexture = RpMaterialGetMultiTexture(material, rwID_GAMECUBE);
    MTGameCubeMaterialData *materialData = multiTexture->platformData;
    RwBlendFunction srcBlend;
    RwBlendFunction dstBlend;
    RwInt32 i;

    RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &dstBlend);
    for (i = 0; i < multiTexture->numTextures; i++) {
        _rwDlTextureSet(multiTexture->textures[i], i);
    }
    if (materialData->preRender != NULL) {
        materialData->preRender(material, atomic, renderMesh, materialData->data);
    }

    if (multiTexture->effect != NULL) {
        _rpGameCubeMTEffectSend(multiTexture->effect, multiTexture->numTextures,
                                multiTexture->coords, ltm);
        GXCallDisplayList(displayList->data, displayList->size);
        _rpGameCubeMTEffectClean(multiTexture->effect);
    } else {
        GXCallDisplayList(displayList->data, displayList->size);
    }

    if (materialData->postRender != NULL) {
        materialData->postRender(material, atomic, renderMesh, materialData->data);
    }
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)dstBlend);
}

RwBool _rpGameCubeMTPipePluginAttach(void) {
    _rpGameCubeMTEngineOffset = RwEngineRegisterPlugin(sizeof(MTGameCubeGlobals), rpID_GCNMATPLUGIN,
                                                       GameCubeMTOpen, GameCubeMTClose);
    return _rpGameCubeMTEngineOffset >= 0;
}
