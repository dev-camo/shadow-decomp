/* RenderWare material effects plugin (plugin ID 0x120), GameCube multi-texture effects: their
 * stream format, creating them and unpacking a TEV stage's indirect setup. */
#include "rw/rpmatfx.h"
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <string.h>
#include "layout_check.h"

#define rwMEMHINT_GCNMTEFFECT (rwMEMHINTDUR_EVENT | rpID_GCNMATPLUGIN)

/* A TEV stage's texture map, flagged in its stream record's flags (inferred) */
#define rpMTGCNTEXMAPDISABLE 0x100
#define rpMTGCNSTREAMTEXMAPDISABLE 0x80

/* The GameCube effect's header in a stream */
typedef struct _StreamMTConfig {
    /* 0x00 */ RwUInt8 numTexGens;
    /* 0x01 */ RwUInt8 numTevStages;
    /* 0x02 */ RwUInt8 flags;
    /* 0x03 */ RwUInt8 blending; /* the source blend mode in the high nibble */
    /* 0x04 */ RpGXColorS10 reg[4];
    /* 0x24 */ RwRGBA kreg[4];
    /* 0x34 */ RwUInt8 numTexMtx;
    /* 0x35 */ RwUInt8 numIndMtx;
    /* 0x36 */ RwUInt8 numIndStages;
    /* 0x37 */ RwUInt8 pad;
} _StreamMTConfig;
CHECK_SIZEOF(_StreamMTConfig, 0x38);

/* A texture coordinate generator in a stream */
typedef struct _StreamTexGen {
    /* 0x0 */ RwUInt8 flags;
    /* 0x1 */ RwUInt8 func;
    /* 0x2 */ RwUInt8 srcParam;
    /* 0x3 */ RwUInt8 mtx;
    /* 0x4 */ RwUInt8 postMtx;
    /* 0x5 */ RwUInt8 pad[3];
    /* 0x8 */ RwUInt16 scaleS;
    /* 0xA */ RwUInt16 scaleT;
} _StreamTexGen;
CHECK_SIZEOF(_StreamTexGen, 0xC);

/* A texture matrix's header in a stream; its matrix follows */
typedef struct _StreamTexMtx {
    /* 0x0 */ RwUInt8 offset;
    /* 0x1 */ RwUInt8 refFrame;
    /* 0x2 */ RwUInt8 flags;
    /* 0x3 */ RwUInt8 pad;
} _StreamTexMtx;
CHECK_SIZEOF(_StreamTexMtx, 0x4);

/* An indirect texture matrix's header in a stream; its offsets follow */
typedef struct _StreamIndMtx {
    /* 0x0 */ RwUInt8 id;
    /* 0x1 */ RwUInt8 refFrame;
    /* 0x2 */ RwUInt8 flags;
    /* 0x3 */ RwInt8 scale;
} _StreamIndMtx;
CHECK_SIZEOF(_StreamIndMtx, 0x4);

/* An indirect texture stage in a stream */
typedef struct _StreamIndStage {
    /* 0x0 */ RwUInt8 flags;
    /* 0x1 */ RwUInt8 texCoordID;
    /* 0x2 */ RwUInt8 texMapID;
    /* 0x3 */ RwUInt8 scaleS;
    /* 0x4 */ RwUInt8 scaleT;
    /* 0x5 */ RwUInt8 pad[3];
} _StreamIndStage;
CHECK_SIZEOF(_StreamIndStage, 0x8);

/* A TEV stage in a stream */
typedef struct _StreamTevStage {
    /* 0x00 */ RwUInt8 colorA;
    /* 0x01 */ RwUInt8 colorB;
    /* 0x02 */ RwUInt8 colorC;
    /* 0x03 */ RwUInt8 colorD;
    /* 0x04 */ RwUInt8 alphaA;
    /* 0x05 */ RwUInt8 alphaB;
    /* 0x06 */ RwUInt8 alphaC;
    /* 0x07 */ RwUInt8 alphaD;
    /* 0x08 */ RwUInt8 colorOp;
    /* 0x09 */ RwUInt8 colorBias;
    /* 0x0A */ RwUInt8 colorScale;
    /* 0x0B */ RwUInt8 colorClamp;
    /* 0x0C */ RwUInt8 colorOutReg;
    /* 0x0D */ RwUInt8 alphaOp;
    /* 0x0E */ RwUInt8 alphaBias;
    /* 0x0F */ RwUInt8 alphaScale;
    /* 0x10 */ RwUInt8 alphaClamp;
    /* 0x11 */ RwUInt8 alphaOutReg;
    /* 0x12 */ RwUInt8 colorSel;
    /* 0x13 */ RwUInt8 alphaSel;
    /* 0x14 */ RwUInt8 texCoordID;
    /* 0x15 */ RwUInt8 texMapID;
    /* 0x16 */ RwUInt8 channelID;
    /* 0x17 */ RwUInt8 flags;
    /* 0x18 */ RwUInt32 indirect;
} _StreamTevStage;
CHECK_SIZEOF(_StreamTevStage, 0x1C);

/* The bytes of a GameCube effect's data in a stream */
static RwInt32 GameCubeMTEffectStreamGetSize(const RpMTEffect *effect) {
    RwInt32 size = sizeof(_StreamMTConfig);
    const RpGameCubeMTConfig *config = &((const RpMTEffectGameCube *)effect)->data;

    size += config->numTexMtx * (sizeof(_StreamTexMtx) + sizeof(Mtx));
    size += config->numTexGens * sizeof(_StreamTexGen);
    size += config->numIndMtx * (sizeof(_StreamIndMtx) + sizeof(RwReal[2][3]));
    size += config->numIndStages * sizeof(_StreamIndStage);
    size += config->numTevStages * sizeof(_StreamTevStage);
    return size;
}

static const RpMTEffect *GameCubeMTEffectStreamWrite(const RpMTEffect *effect, RwStream *stream) {
    const RpGameCubeMTConfig *config = &((const RpMTEffectGameCube *)effect)->data;
    RwUInt32 i;
    _StreamMTConfig binConfig;

    if (_rwStreamWriteVersionedChunkHeader(stream, rwID_EXTENSION,
                                           GameCubeMTEffectStreamGetSize(effect), RW_STREAM_VERSION,
                                           RW_STREAM_BUILD) == NULL) {
        return NULL;
    }

    binConfig.flags = config->flags;
    binConfig.numTevStages = config->numTevStages;
    binConfig.numTexGens = config->numTexGens;
    binConfig.numTexMtx = config->numTexMtx;
    binConfig.numIndMtx = config->numIndMtx;
    binConfig.numIndStages = config->numIndStages;
    //! @bug The original writes the last byte of the header without setting it.
#ifndef SHADOW_MATCHING
    binConfig.pad = 0;
#endif
    binConfig.blending = ((config->srcBlend & 0xF) << 4) | (config->destBlend & 0xF);
    memcpy(binConfig.kreg, config->kreg, sizeof(binConfig.kreg));
    memcpy(binConfig.reg, config->reg, sizeof(binConfig.reg));
    RwMemLittleEndian16(binConfig.reg, sizeof(binConfig.reg));
    if (RwStreamWrite(stream, &binConfig, sizeof(binConfig)) == NULL) {
        return NULL;
    }

    for (i = 0; i < config->numTexGens; i++) {
        const RpGameCubeTexGen *texGen = &config->texGens[i];
        _StreamTexGen binTexGen;

        binTexGen.flags = texGen->flags;
        binTexGen.func = texGen->func;
        binTexGen.srcParam = texGen->srcParam;
        binTexGen.mtx = texGen->mtx;
        binTexGen.postMtx = texGen->postMtx;
        binTexGen.pad[0] = 0;
        binTexGen.pad[1] = 0;
        binTexGen.pad[2] = 0;
        binTexGen.scaleS = texGen->scaleS;
        binTexGen.scaleT = texGen->scaleT;
        RwMemLittleEndian16(&binTexGen.scaleS, sizeof(binTexGen.scaleS) + sizeof(binTexGen.scaleT));
        if (RwStreamWrite(stream, &binTexGen, sizeof(binTexGen)) == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < config->numTevStages; i++) {
        const RpGameCubeTevStage *tevStage = &config->tevStages[i];
        _StreamTevStage binTevStage;

        binTevStage.colorA = tevStage->op.colorA;
        binTevStage.colorB = tevStage->op.colorB;
        binTevStage.colorC = tevStage->op.colorC;
        binTevStage.colorD = tevStage->op.colorD;
        binTevStage.alphaA = tevStage->op.alphaA;
        binTevStage.alphaB = tevStage->op.alphaB;
        binTevStage.alphaC = tevStage->op.alphaC;
        binTevStage.alphaD = tevStage->op.alphaD;
        binTevStage.colorOp = tevStage->op.colorOp;
        binTevStage.colorBias = tevStage->op.colorBias;
        binTevStage.colorScale = tevStage->op.colorScale;
        binTevStage.colorClamp = tevStage->op.colorClamp;
        binTevStage.colorOutReg = tevStage->op.colorOutReg;
        binTevStage.alphaOp = tevStage->op.alphaOp;
        binTevStage.alphaBias = tevStage->op.alphaBias;
        binTevStage.alphaScale = tevStage->op.alphaScale;
        binTevStage.alphaClamp = tevStage->op.alphaClamp;
        binTevStage.alphaOutReg = tevStage->op.alphaOutReg;
        binTevStage.colorSel = tevStage->op.colorSel;
        binTevStage.alphaSel = tevStage->op.alphaSel;
        binTevStage.texCoordID = tevStage->texCoordID;
        binTevStage.texMapID = tevStage->texMapID;
        binTevStage.channelID = tevStage->channelID;
        binTevStage.flags = tevStage->flags;
        binTevStage.indirect = tevStage->indirect;
        RwMemLittleEndian32(&binTevStage.indirect, sizeof(binTevStage.indirect));
        if (tevStage->texMapID & rpMTGCNTEXMAPDISABLE) {
            binTevStage.flags |= rpMTGCNSTREAMTEXMAPDISABLE;
        }
        if (RwStreamWrite(stream, &binTevStage, sizeof(binTevStage)) == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < config->numTexMtx; i++) {
        const RpGameCubeTexMtx *texMtx = &config->texMtx[i];
        _StreamTexMtx binTexMtx;

        binTexMtx.offset = texMtx->offset;
        binTexMtx.refFrame = texMtx->refFrame;
        binTexMtx.flags = texMtx->flags;
        binTexMtx.pad = 0;
        if (RwStreamWrite(stream, &binTexMtx, sizeof(binTexMtx)) == NULL ||
            RwStreamWriteReal(stream, &texMtx->data[0][0], sizeof(Mtx)) == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < config->numIndMtx; i++) {
        const RpGameCubeIndMtx *indMtx = &config->indMtx[i];
        _StreamIndMtx binIndMtx;

        binIndMtx.id = indMtx->id;
        binIndMtx.refFrame = indMtx->refFrame;
        binIndMtx.flags = indMtx->flags;
        binIndMtx.scale = indMtx->scale;
        if (RwStreamWrite(stream, &binIndMtx, sizeof(binIndMtx)) == NULL ||
            RwStreamWriteReal(stream, &indMtx->data[0][0], sizeof(indMtx->data)) == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < config->numIndStages; i++) {
        const RpGameCubeIndStage *indStage = &config->indStages[i];
        _StreamIndStage binIndStage;

        binIndStage.flags = indStage->flags;
        binIndStage.texCoordID = indStage->texCoordID;
        binIndStage.texMapID = indStage->texMapID;
        binIndStage.scaleS = indStage->scaleS;
        binIndStage.scaleT = indStage->scaleT;
        binIndStage.pad[0] = 0;
        binIndStage.pad[1] = 0;
        binIndStage.pad[2] = 0;
        if (RwStreamWrite(stream, &binIndStage, sizeof(binIndStage)) == NULL) {
            return NULL;
        }
    }
    return effect;
}

static RpMTEffect *GameCubeMTEffectStreamRead(RwStream *stream, RwPlatformID platformID,
                                              RwUInt32 version, RwUInt32 length) {
    RpMTEffect *effect;
    _StreamMTConfig binConfig;
    RpGameCubeMTConfig *config;
    RwUInt32 i;
    RwUInt32 size;

    size = sizeof(binConfig);
    if (RwStreamRead(stream, &binConfig, size) != size) {
        return NULL;
    }
    effect =
        RpGameCubeMTEffectCreate(binConfig.numTevStages, binConfig.numTexGens, binConfig.numTexMtx,
                                 binConfig.numIndStages, binConfig.numIndMtx);
    if (effect == NULL) {
        return NULL;
    }

    config = RpGameCubeMTEffectGetConfig(effect);
    config->flags = binConfig.flags;
    config->srcBlend = (binConfig.blending >> 4) & 0xF;
    config->destBlend = binConfig.blending & 0xF;
    memcpy(config->kreg, binConfig.kreg, sizeof(config->kreg));
    RwMemNative32(binConfig.reg, sizeof(binConfig.reg));
    memcpy(config->reg, binConfig.reg, sizeof(config->reg));

    for (i = 0; i < config->numTexGens; i++) {
        _StreamTexGen binTexGen;
        RpGameCubeTexGen *texGen = &config->texGens[i];

        size = sizeof(binTexGen);
        if (RwStreamRead(stream, &binTexGen, size) != size) {
            RwFree(effect);
            return NULL;
        }
        texGen->flags = binTexGen.flags;
        texGen->func = binTexGen.func;
        texGen->srcParam = binTexGen.srcParam;
        texGen->mtx = binTexGen.mtx;
        texGen->postMtx = binTexGen.postMtx;
        RwMemNative32(&binTexGen.scaleS, sizeof(binTexGen.scaleS) + sizeof(binTexGen.scaleT));
        texGen->scaleS = binTexGen.scaleS;
        texGen->scaleT = binTexGen.scaleT;
    }

    for (i = 0; i < config->numTevStages; i++) {
        _StreamTevStage binTevStage;
        RpGameCubeTevStage *tevStage = &config->tevStages[i];

        size = sizeof(binTevStage);
        if (RwStreamRead(stream, &binTevStage, size) != size) {
            RwFree(effect);
            return NULL;
        }
        tevStage->op.colorA = binTevStage.colorA;
        tevStage->op.colorB = binTevStage.colorB;
        tevStage->op.colorC = binTevStage.colorC;
        tevStage->op.colorD = binTevStage.colorD;
        tevStage->op.alphaA = binTevStage.alphaA;
        tevStage->op.alphaB = binTevStage.alphaB;
        tevStage->op.alphaC = binTevStage.alphaC;
        tevStage->op.alphaD = binTevStage.alphaD;
        tevStage->op.colorOp = binTevStage.colorOp;
        tevStage->op.colorBias = binTevStage.colorBias;
        tevStage->op.colorScale = binTevStage.colorScale;
        tevStage->op.colorClamp = binTevStage.colorClamp;
        tevStage->op.colorOutReg = binTevStage.colorOutReg;
        tevStage->op.alphaOp = binTevStage.alphaOp;
        tevStage->op.alphaBias = binTevStage.alphaBias;
        tevStage->op.alphaScale = binTevStage.alphaScale;
        tevStage->op.alphaClamp = binTevStage.alphaClamp;
        tevStage->op.alphaOutReg = binTevStage.alphaOutReg;
        tevStage->op.colorSel = binTevStage.colorSel;
        tevStage->op.alphaSel = binTevStage.alphaSel;
        tevStage->texCoordID = binTevStage.texCoordID;
        tevStage->texMapID = binTevStage.texMapID;
        tevStage->channelID = binTevStage.channelID;
        tevStage->flags = binTevStage.flags;
        RwMemNative32(&binTevStage.indirect, sizeof(binTevStage.indirect));
        tevStage->indirect = binTevStage.indirect;
        if (tevStage->flags & rpMTGCNSTREAMTEXMAPDISABLE) {
            tevStage->texMapID |= rpMTGCNTEXMAPDISABLE;
            tevStage->flags &= ~rpMTGCNSTREAMTEXMAPDISABLE;
        }
    }

    for (i = 0; i < config->numTexMtx; i++) {
        RpGameCubeTexMtx *texMtx = &config->texMtx[i];
        _StreamTexMtx binTexMtx;

        size = sizeof(binTexMtx);
        if (RwStreamRead(stream, &binTexMtx, size) != size ||
            RwStreamReadReal(stream, &texMtx->data[0][0], sizeof(Mtx)) == NULL) {
            RwFree(effect);
            return NULL;
        }
        texMtx->offset = binTexMtx.offset;
        texMtx->refFrame = binTexMtx.refFrame;
        texMtx->flags = binTexMtx.flags;
    }

    for (i = 0; i < config->numIndMtx; i++) {
        RpGameCubeIndMtx *indMtx = &config->indMtx[i];
        _StreamIndMtx binIndMtx;

        size = sizeof(binIndMtx);
        if (RwStreamRead(stream, &binIndMtx, size) != size ||
            RwStreamReadReal(stream, &indMtx->data[0][0], sizeof(indMtx->data)) == NULL) {
            RwFree(effect);
            return NULL;
        }
        indMtx->id = binIndMtx.id;
        indMtx->refFrame = binIndMtx.refFrame;
        indMtx->flags = binIndMtx.flags;
        indMtx->scale = binIndMtx.scale;
    }

    for (i = 0; i < config->numIndStages; i++) {
        RpGameCubeIndStage *indStage = &config->indStages[i];
        _StreamIndStage binIndStage;

        size = sizeof(binIndStage);
        if (RwStreamRead(stream, &binIndStage, size) != size) {
            RwFree(effect);
            return NULL;
        }
        indStage->flags = binIndStage.flags;
        indStage->texCoordID = binIndStage.texCoordID;
        indStage->texMapID = binIndStage.texMapID;
        indStage->scaleS = binIndStage.scaleS;
        indStage->scaleT = binIndStage.scaleT;
    }
    return effect;
}

RwBool _rpGameCubeMTDataPluginAttach(void) {
    RwBool result = _rpMTEffectRegisterPlatform(rwID_GAMECUBE, GameCubeMTEffectStreamRead,
                                                GameCubeMTEffectStreamWrite,
                                                GameCubeMTEffectStreamGetSize, NULL);

    return result;
}

#define ALIGN4(x) (((x) + 3) & ~3)

RpMTEffect *RpGameCubeMTEffectCreate(RwUInt32 numTevStages, RwUInt32 numTexGens, RwUInt32 numTexMtx,
                                     RwUInt32 numIndStages, RwUInt32 numIndMtx) {
    RpMTEffect *effect;
    RpGameCubeMTConfig *config;
    RwUInt32 size;
    RwUInt8 *offsetData;

    size = sizeof(RpMTEffectGameCube) + numTexGens * sizeof(RpGameCubeTexGen);
    size = ALIGN4(size) + numTevStages * sizeof(RpGameCubeTevStage);
    size = ALIGN4(size) + numIndStages * sizeof(RpGameCubeIndStage);
    size = ALIGN4(size) + numTexMtx * sizeof(RpGameCubeTexMtx);
    size = ALIGN4(size) + numIndMtx * sizeof(RpGameCubeIndMtx);
    size = ALIGN4(size);
    effect = (RpMTEffect *)RwMalloc(size, rwMEMHINT_GCNMTEFFECT);
    if (effect == NULL) {
        RWERRORPLUGIN(rpID_MATFXPLUGIN, (E_RW_NOMEM, size));
        return NULL;
    }
    memset(effect, 0, size);
    _rpMTEffectInit(effect, rwID_GAMECUBE);

    config = &((RpMTEffectGameCube *)effect)->data;
    config->maxNumTevStages = numTevStages;
    config->maxNumTexGens = numTexGens;
    config->maxNumIndStages = numIndStages;
    config->maxNumTexMtx = numTexMtx;
    config->maxNumIndMtx = numIndMtx;
    config->numTevStages = config->maxNumTevStages;
    config->numTexGens = config->maxNumTexGens;
    config->numIndStages = config->maxNumIndStages;
    config->numTexMtx = config->maxNumTexMtx;
    config->numIndMtx = config->maxNumIndMtx;

    offsetData = (RwUInt8 *)effect + sizeof(RpMTEffectGameCube);
    if (numTexMtx != 0) {
        config->texMtx = (RpGameCubeTexMtx *)offsetData;
        offsetData += numTexMtx * sizeof(RpGameCubeTexMtx);
    }
    if (numTexGens != 0) {
        config->texGens = (RpGameCubeTexGen *)offsetData;
        offsetData += numTexGens * sizeof(RpGameCubeTexGen);
    }
    if (numIndMtx != 0) {
        config->indMtx = (RpGameCubeIndMtx *)offsetData;
        offsetData += numIndMtx * sizeof(RpGameCubeIndMtx);
    }
    if (numIndStages != 0) {
        config->indStages = (RpGameCubeIndStage *)offsetData;
        offsetData += numIndStages * sizeof(RpGameCubeIndStage);
    }
    if (numTevStages != 0) {
        config->tevStages = (RpGameCubeTevStage *)offsetData;
    }
    return effect;
}

RpGameCubeMTConfig *RpGameCubeMTEffectGetConfig(RpMTEffect *effect) {
    RpGameCubeMTConfig *config = &((RpMTEffectGameCube *)effect)->data;

    return config;
}

/* Unpacks a TEV stage's indirect setup */
void RpGameCubeTevIndUnpack(RpGameCubeTevInd *data, RwUInt32 *pkData) {
    RwUInt32 pk = *pkData;

    data->indStage = pk & 0x3;
    data->format = (pk >> 2) & 0x3;
    data->biasSel = (pk >> 4) & 0x7;
    data->matrixSel = (pk >> 7) & 0xF;
    data->wrapS = (pk >> 11) & 0x7;
    data->wrapT = (pk >> 14) & 0x7;
    data->addPrev = (pk >> 17) & 0x1;
    data->utcLod = (pk >> 18) & 0x1;
    data->alphaSel = (pk >> 19) & 0x3;
}
