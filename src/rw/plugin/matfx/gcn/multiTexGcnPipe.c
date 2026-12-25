/* RenderWare material effects plugin (plugin ID 0x120), GameCube multi-texture effects: the engine
 * plugin (plugin ID 0x129) with the frames effects can project from, setting up the GX state of an
 * effect and rendering a mesh with it. */
#include "rw/rpmatfx.h"
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <string.h>
#include "layout_check.h"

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

static void *GameCubeMTOpen(void *object, RwInt32 offset, RwInt32 size) {
    memset(MTGAMECUBEGLOBALS(), 0, sizeof(MTGameCubeGlobals));
    return object;
}

static void *GameCubeMTClose(void *object, RwInt32 offset, RwInt32 size) {
    return object;
}

/* Sets up a TEV stage. The casts of the byte flags to GXBool are the original's: with them the
 * compiler loads the flag before the other arguments (0x804A67E8, 0x804A6884 and 0x804A68A0),
 * without them in argument order. */
static inline RwBool GameCubeMTEffectSetupTevStage(RwUInt32 index, RpGameCubeTevStage *stage,
                                                   _TevRasSrc rasSrc) {
    GXTevStageID tevStageID = (GXTevStageID)index;
    GXChannelID channelID;

    if (stage->indirect != 0) {
        RpGameCubeTevInd ind;

        RpGameCubeTevIndUnpack(&ind, &stage->indirect);
        GXSetTevIndirect(tevStageID, ind.indStage, ind.format, ind.biasSel, ind.matrixSel,
                         ind.wrapS, ind.wrapT, (GXBool)ind.addPrev, (GXBool)ind.utcLod,
                         ind.alphaSel);
    } else {
        GXSetTevDirect(tevStageID);
    }
    GXSetTevColorIn(tevStageID, stage->op.colorA, stage->op.colorB, stage->op.colorC,
                    stage->op.colorD);
    GXSetTevAlphaIn(tevStageID, stage->op.alphaA, stage->op.alphaB, stage->op.alphaC,
                    stage->op.alphaD);
    channelID = stage->channelID;
    if (channelID <= GX_COLOR1A1 && rasSrc == TEVRAS_CH0A0) {
        channelID = GX_COLOR0A0;
    }
    GXSetTevOrder(tevStageID, stage->texCoordID, stage->texMapID, channelID);
    GXSetTevKColorSel(tevStageID, stage->op.colorSel);
    GXSetTevKAlphaSel(tevStageID, stage->op.alphaSel);
    GXSetTevColorOp(tevStageID, stage->op.colorOp, stage->op.colorBias, stage->op.colorScale,
                    (GXBool)stage->op.colorClamp, stage->op.colorOutReg);
    GXSetTevAlphaOp(tevStageID, stage->op.alphaOp, stage->op.alphaBias, stage->op.alphaScale,
                    (GXBool)stage->op.alphaClamp, stage->op.alphaOutReg);
    return TRUE;
}

/* The matrix a texture matrix source projects from, combined with the object's LTM: a projection
 * frame's inverse LTM, the camera's view or the LTM itself; NULL for an unknown source */
static RwMatrix *GetTexFrameMatrix(RpGameCubeTexFrameID refFrame, RwMatrix *objectLTM,
                                   RwMatrix *scratch) {
    if (refFrame >= rpGAMECUBETEXFRAME_MISC0) {
        MTGameCubeGlobals *globals = MTGAMECUBEGLOBALS();
        RwUInt32 index = refFrame - rpGAMECUBETEXFRAME_MISC0;
        RwUInt32 numFrames = globals->numFrames;
        RwFrame **frames = globals->frames;

        if (index < numFrames && frames != NULL && frames[index] != NULL) {
            if (objectLTM != NULL) {
                RwMatrix invLTM;

                RwMatrixInvert(&invLTM, RwFrameGetLTM(frames[index]));
                RwMatrixMultiply(scratch, objectLTM, &invLTM);
            } else {
                RwMatrixInvert(scratch, RwFrameGetLTM(frames[index]));
            }
            return scratch;
        }
        if (objectLTM != NULL) {
            return objectLTM;
        }
        RwMatrixSetIdentity(scratch);
        return scratch;
    } else if (refFrame == rpGAMECUBETEXFRAME_CAMERA) {
        RwMatrix *matrix;

        if (objectLTM != NULL) {
            RwMatrixMultiply(scratch, objectLTM, &_RwDlInvCamLTM);
            matrix = scratch;
        } else {
            matrix = &_RwDlInvCamLTM;
        }
        return matrix;
    } else if (refFrame == rpGAMECUBETEXFRAME_WORLD) {
        if (objectLTM != NULL) {
            return objectLTM;
        }
        return NULL;
    }
    return NULL;
}

/* Sets up the GX state of a GameCube effect for a material's texture set: the TEV colours, the
 * texture and indirect matrices, the indirect and TEV stages, the texture coordinate generators
 * (whose texture coordinates follow the material's coordinate sets), alpha testing and blending. */
RpMTEffect *_rpGameCubeMTEffectSend(RpMTEffect *effect, RwUInt32 numTextures,
                                    const RwUInt8 *coordMap, RwMatrix *objectLTM) {
    RpGameCubeMTConfig *config = RpGameCubeMTEffectGetConfig(effect);
    _TevRasSrc rasSrc;
    RwInt8 texGenTexture[GX_MAX_TEXCOORD];
    RwInt32 i;

    if (config->flags & rpMTGCNEFFECTTEVCOLORS) {
        GXSetTevColorS10(GX_TEVREG0, *(GXColorS10 *)&config->reg[0]);
        GXSetTevColorS10(GX_TEVREG1, *(GXColorS10 *)&config->reg[1]);
        GXSetTevColorS10(GX_TEVREG2, *(GXColorS10 *)&config->reg[2]);
        GXSetTevColorS10(GX_TEVPREV, *(GXColorS10 *)&config->reg[3]);
    }
    if (config->flags & rpMTGCNEFFECTKCOLORS) {
        GXSetTevKColor(GX_KCOLOR0, *(GXColor *)&config->kreg[0]);
        GXSetTevKColor(GX_KCOLOR1, *(GXColor *)&config->kreg[1]);
        GXSetTevKColor(GX_KCOLOR2, *(GXColor *)&config->kreg[2]);
        GXSetTevKColor(GX_KCOLOR3, *(GXColor *)&config->kreg[3]);
    }
    if (config->flags & rpMTGCNEFFECTENVMATRIX) {
        RwMatrix tmpMatrix;
        RwMatrix *matrix;
        Mtx texMtx;

        if (objectLTM != NULL) {
            matrix = RwMatrixMultiply(&tmpMatrix, objectLTM, &_RwDlInvCamLTM);
        } else {
            matrix = &_RwDlInvCamLTM;
        }
        texMtx[0][0] = -0.5f * matrix->right.x;
        texMtx[0][1] = -0.5f * matrix->up.x;
        texMtx[0][2] = -0.5f * matrix->at.x;
        texMtx[0][3] = 0.5f;
        texMtx[1][0] = -0.5f * matrix->right.y;
        texMtx[1][1] = -0.5f * matrix->up.y;
        texMtx[1][2] = -0.5f * matrix->at.y;
        texMtx[1][3] = 0.5f;
        GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX2x4);
    }

    for (i = 0; i < config->numTexMtx; i++) {
        RpGameCubeTexMtx *texMtx = &config->texMtx[i];
        RwMatrix temp;
        RwMatrix *matrix = GetTexFrameMatrix(texMtx->refFrame, objectLTM, &temp);

        if (matrix != NULL) {
            Mtx mtx;
            Mtx mtx2;

            mtx[0][0] = matrix->right.x;
            mtx[0][1] = matrix->up.x;
            mtx[0][2] = matrix->at.x;
            mtx[1][0] = matrix->right.y;
            mtx[1][1] = matrix->up.y;
            mtx[1][2] = matrix->at.y;
            mtx[2][0] = matrix->right.z;
            mtx[2][1] = matrix->up.z;
            mtx[2][2] = matrix->at.z;
            if (texMtx->flags & rpMTGCNTEXMTXTRANSLATION) {
                mtx[0][3] = matrix->pos.x;
                mtx[1][3] = matrix->pos.y;
                mtx[2][3] = matrix->pos.z;
            } else {
                mtx[0][3] = 0.0f;
                mtx[1][3] = 0.0f;
                mtx[2][3] = 0.0f;
            }
            PSMTXConcat(texMtx->data, mtx, mtx2);
            GXLoadTexMtxImm(mtx2, texMtx->offset,
                            (texMtx->flags & rpMTGCNTEXMTX2X4) ? GX_MTX2x4 : GX_MTX3x4);
        } else {
            GXLoadTexMtxImm(texMtx->data, texMtx->offset,
                            (texMtx->flags & rpMTGCNTEXMTX2X4) ? GX_MTX2x4 : GX_MTX3x4);
        }
    }

    for (i = 0; i < config->numIndMtx; i++) {
        RpGameCubeIndMtx *indMtx = &config->indMtx[i];
        RwMatrix scratch;
        RwMatrix *matrix = GetTexFrameMatrix(indMtx->refFrame, objectLTM, &scratch);
        RwReal(*pMtx)[3];
        RwReal mtx[2][3];

        if (matrix != NULL) {
            const RwV3d *u = (const RwV3d *)indMtx->data[0];
            const RwV3d *v = (const RwV3d *)indMtx->data[1];

            mtx[0][0] = u->x * matrix->right.x + u->y * matrix->right.y + u->z * matrix->right.z;
            mtx[0][1] = u->x * matrix->up.x + u->y * matrix->up.y + u->z * matrix->up.z;
            mtx[0][2] = u->x * matrix->at.x + u->y * matrix->at.y + u->z * matrix->at.z;
            mtx[1][0] = v->x * matrix->right.x + v->y * matrix->right.y + v->z * matrix->right.z;
            mtx[1][1] = v->x * matrix->up.x + v->y * matrix->up.y + v->z * matrix->up.z;
            mtx[1][2] = v->x * matrix->at.x + v->y * matrix->at.y + v->z * matrix->at.z;
            pMtx = mtx;
        } else {
            pMtx = indMtx->data;
        }
        GXSetIndTexMtx(indMtx->id, pMtx, (RwInt8)indMtx->scale);
    }

    rasSrc = (config->flags & rpMTGCNEFFECTCOLOR0) ? TEVRAS_CH0A0 : TEVRAS_NORM;
    for (i = 0; i < config->numTexGens; i++) {
        texGenTexture[i] = -1;
    }

    if (config->numIndStages != 0) {
        GXSetNumIndStages(config->numIndStages);
        for (i = 0; i < config->numIndStages; i++) {
            RpGameCubeIndStage *stage = &config->indStages[i];

            if (!(stage->flags & rpMTGCNDISABLED)) {
                GXSetIndTexOrder(i, stage->texCoordID, stage->texMapID);
                GXSetIndTexCoordScale(i, stage->scaleS, stage->scaleT);
                texGenTexture[stage->texCoordID] = stage->texMapID;
            }
        }
    }

    if (config->numTevStages != 0) {
        GXSetNumTevStages(config->numTevStages);
        for (i = 0; i < config->numTevStages; i++) {
            RpGameCubeTevStage *stage = &config->tevStages[i];

            if (stage->flags & rpMTGCNDISABLED) {
                continue;
            }
            GameCubeMTEffectSetupTevStage(i, stage, rasSrc);
            texGenTexture[stage->texCoordID] = stage->texMapID;
        }
    }

    GXSetNumTexGens(config->numTexGens);
    for (i = 0; i < config->numTexGens; i++) {
        RpGameCubeTexGen *texGen = &config->texGens[i];
        GXTexGenSrc src;

        if (texGen->flags & rpMTGCNDISABLED) {
            continue;
        }
        src = texGen->srcParam;
        if (coordMap != NULL && src >= GX_TG_TEX0 && src <= GX_TG_TEX7 && texGenTexture[i] >= 0) {
            src = coordMap[texGenTexture[i]] + GX_TG_TEX0;
        }
        GXSetTexCoordGen2(i, texGen->func, src, texGen->mtx,
                          (texGen->flags & rpMTGCNTEXGENNORMALIZE) != 0, texGen->postMtx);
        if (texGen->flags & rpMTGCNTEXGENSCALEMANUALLY) {
            GXSetTexCoordScaleManually(i, GX_TRUE, texGen->scaleS, texGen->scaleT);
        }
    }

    if (config->flags & rpMTGCNEFFECTALPHATEST) {
        _rwDlRenderStateSetZCompLoc(FALSE);
    } else {
        _rwDlRenderStateSetZCompLoc(TRUE);
    }
    if (config->flags & rpMTGCNEFFECTBLEND) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)config->srcBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)config->destBlend);
    }
    return effect;
}

/* Undoes what an effect set and later rendering does not set itself.
 * The compiler expanded this function in _rpGameCubeMTMeshRenderCallBack. A debug build of another
 * GameCube game with this version of the library has it as a function of its own, with this name,
 * parameter and variables. */
static inline void _rpGameCubeMTEffectClean(RpMTEffect *effect) {
    RpGameCubeMTConfig *config = RpGameCubeMTEffectGetConfig(effect);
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

void _rpGameCubeMTMeshRenderCallBack(RxGameCubeDisplayList *dList, RpMaterial *material,
                                     RpAtomic *object, RxGameCubePipeData *pipeData,
                                     RwMatrix *objectLTM) {
    RpMultiTexture *mt = RpMaterialGetMultiTexture(material, rwID_GAMECUBE);
    rpMultiTextureGameCubeExt *mtExt = mt->extension;
    RwBlendFunction srcBlend;
    RwBlendFunction dstBlend;
    RwInt32 i;

    RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &dstBlend);
    for (i = 0; i < mt->numTextures; i++) {
        _rwDlTextureSet(mt->textures[i], i);
    }
    if (mtExt->preRenderCallBack != NULL) {
        mtExt->preRenderCallBack(material, object, pipeData, mtExt->callBackData);
    }

    if (mt->effect != NULL) {
        _rpGameCubeMTEffectSend(mt->effect, mt->numTextures, mt->coordMap, objectLTM);
        GXCallDisplayList(dList->displayList, dList->size);
        _rpGameCubeMTEffectClean(mt->effect);
    } else {
        GXCallDisplayList(dList->displayList, dList->size);
    }

    if (mtExt->postRenderCallBack != NULL) {
        mtExt->postRenderCallBack(material, object, pipeData, mtExt->callBackData);
    }
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)dstBlend);
}

RwBool _rpGameCubeMTPipePluginAttach(void) {
    _rpGameCubeMTEngineOffset = RwEngineRegisterPlugin(sizeof(MTGameCubeGlobals), rpID_GCNMATPLUGIN,
                                                       GameCubeMTOpen, GameCubeMTClose);
    return _rpGameCubeMTEngineOffset >= 0;
}
