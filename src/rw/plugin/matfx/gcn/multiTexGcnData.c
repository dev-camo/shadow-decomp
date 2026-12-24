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
    const RpGameCubeMTConfig *data = &((const RpMTEffectGameCube *)effect)->data;
    RwUInt32 size = sizeof(_StreamMTConfig);

    size += data->numTexMtx * (sizeof(_StreamTexMtx) + sizeof(Mtx));
    size += data->numTexGens * sizeof(_StreamTexGen);
    size += data->numIndMtx * (sizeof(_StreamIndMtx) + sizeof(RwReal[2][3]));
    size += data->numIndStages * sizeof(_StreamIndStage);
    size += data->numTevStages * sizeof(_StreamTevStage);
    return size;
}

static const RpMTEffect *GameCubeMTEffectStreamWrite(const RpMTEffect *effect, RwStream *stream) {
    const RpGameCubeMTConfig *data = &((const RpMTEffectGameCube *)effect)->data;
    _StreamMTConfig header;
    _StreamTevStage tevRecord;
    _StreamTexGen texGenRecord;
    _StreamIndStage indStageRecord;
    _StreamTexMtx texMtxRecord;
    _StreamIndMtx indMtxRecord;
    RwUInt32 i;

    if (_rwStreamWriteVersionedChunkHeader(stream, rwID_EXTENSION,
                                           GameCubeMTEffectStreamGetSize(effect), RW_STREAM_VERSION,
                                           RW_STREAM_BUILD) == NULL) {
        return NULL;
    }

    header.flags = data->flags;
    header.numTevStages = data->numTevStages;
    header.numTexGens = data->numTexGens;
    header.numTexMtx = data->numTexMtx;
    header.numIndMtx = data->numIndMtx;
    header.numIndStages = data->numIndStages;
    header.blending = ((data->srcBlend & 0xF) << 4) | (data->destBlend & 0xF);
    memcpy(header.kreg, data->kreg, sizeof(header.kreg));
    memcpy(header.reg, data->reg, sizeof(header.reg));
    RwMemLittleEndian16(header.reg, sizeof(header.reg));
    if (RwStreamWrite(stream, &header, sizeof(header)) == NULL) {
        return NULL;
    }

    for (i = 0; i < data->numTexGens; i++) {
        const RpGameCubeTexGen *texGen = &data->texGens[i];

        texGenRecord.flags = texGen->flags;
        texGenRecord.func = texGen->func;
        texGenRecord.srcParam = texGen->srcParam;
        texGenRecord.mtx = texGen->mtx;
        texGenRecord.postMtx = texGen->postMtx;
        texGenRecord.pad[0] = 0;
        texGenRecord.pad[1] = 0;
        texGenRecord.pad[2] = 0;
        texGenRecord.scaleS = texGen->scaleS;
        texGenRecord.scaleT = texGen->scaleT;
        RwMemLittleEndian16(&texGenRecord.scaleS,
                            sizeof(texGenRecord.scaleS) + sizeof(texGenRecord.scaleT));
        if (RwStreamWrite(stream, &texGenRecord, sizeof(texGenRecord)) == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < data->numTevStages; i++) {
        const RpGameCubeTevStage *tev = &data->tevStages[i];

        tevRecord.colorA = tev->op.colorA;
        tevRecord.colorB = tev->op.colorB;
        tevRecord.colorC = tev->op.colorC;
        tevRecord.colorD = tev->op.colorD;
        tevRecord.alphaA = tev->op.alphaA;
        tevRecord.alphaB = tev->op.alphaB;
        tevRecord.alphaC = tev->op.alphaC;
        tevRecord.alphaD = tev->op.alphaD;
        tevRecord.colorOp = tev->op.colorOp;
        tevRecord.colorBias = tev->op.colorBias;
        tevRecord.colorScale = tev->op.colorScale;
        tevRecord.colorClamp = tev->op.colorClamp;
        tevRecord.colorOutReg = tev->op.colorOutReg;
        tevRecord.alphaOp = tev->op.alphaOp;
        tevRecord.alphaBias = tev->op.alphaBias;
        tevRecord.alphaScale = tev->op.alphaScale;
        tevRecord.alphaClamp = tev->op.alphaClamp;
        tevRecord.alphaOutReg = tev->op.alphaOutReg;
        tevRecord.colorSel = tev->op.colorSel;
        tevRecord.alphaSel = tev->op.alphaSel;
        tevRecord.texCoordID = tev->texCoordID;
        tevRecord.texMapID = tev->texMapID;
        tevRecord.channelID = tev->channelID;
        tevRecord.flags = tev->flags;
        tevRecord.indirect = tev->indirect;
        RwMemLittleEndian32(&tevRecord.indirect, sizeof(tevRecord.indirect));
        if (tev->texMapID & rpMTGCNTEXMAPDISABLE) {
            tevRecord.flags |= rpMTGCNSTREAMTEXMAPDISABLE;
        }
        if (RwStreamWrite(stream, &tevRecord, sizeof(tevRecord)) == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < data->numTexMtx; i++) {
        const RpGameCubeTexMtx *texMtx = &data->texMtx[i];

        texMtxRecord.offset = texMtx->offset;
        texMtxRecord.refFrame = texMtx->refFrame;
        texMtxRecord.flags = texMtx->flags;
        texMtxRecord.pad = 0;
        if (RwStreamWrite(stream, &texMtxRecord, sizeof(texMtxRecord)) == NULL ||
            RwStreamWriteReal(stream, &texMtx->data[0][0], sizeof(Mtx)) == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < data->numIndMtx; i++) {
        const RpGameCubeIndMtx *indMtx = &data->indMtx[i];

        indMtxRecord.id = indMtx->id;
        indMtxRecord.refFrame = indMtx->refFrame;
        indMtxRecord.flags = indMtx->flags;
        indMtxRecord.scale = indMtx->scale;
        if (RwStreamWrite(stream, &indMtxRecord, sizeof(indMtxRecord)) == NULL ||
            RwStreamWriteReal(stream, &indMtx->data[0][0], sizeof(indMtx->data)) == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < data->numIndStages; i++) {
        const RpGameCubeIndStage *indStage = &data->indStages[i];

        indStageRecord.flags = indStage->flags;
        indStageRecord.texCoordID = indStage->texCoordID;
        indStageRecord.texMapID = indStage->texMapID;
        indStageRecord.scaleS = indStage->scaleS;
        indStageRecord.scaleT = indStage->scaleT;
        indStageRecord.pad[0] = 0;
        indStageRecord.pad[1] = 0;
        indStageRecord.pad[2] = 0;
        if (RwStreamWrite(stream, &indStageRecord, sizeof(indStageRecord)) == NULL) {
            return NULL;
        }
    }
    return effect;
}

static RpMTEffect *GameCubeMTEffectStreamRead(RwStream *stream, RwPlatformID platformID,
                                              RwUInt32 version, RwUInt32 length) {
    _StreamMTConfig header;
    _StreamTevStage tevRecord;
    _StreamTexGen texGenRecord;
    _StreamIndStage indStageRecord;
    _StreamTexMtx texMtxRecord;
    _StreamIndMtx indMtxRecord;
    RpMTEffect *effect;
    RpGameCubeMTConfig *data;
    RwUInt32 i;

    if (RwStreamRead(stream, &header, sizeof(header)) != sizeof(header)) {
        return NULL;
    }
    effect = RpGameCubeMTEffectCreate(header.numTevStages, header.numTexGens, header.numTexMtx,
                                      header.numIndStages, header.numIndMtx);
    if (effect == NULL) {
        return NULL;
    }

    data = RpGameCubeMTEffectGetConfig(effect);
    data->flags = header.flags;
    data->srcBlend = (header.blending >> 4) & 0xF;
    data->destBlend = header.blending & 0xF;
    memcpy(data->kreg, header.kreg, sizeof(data->kreg));
    RwMemNative32(header.reg, sizeof(header.reg));
    memcpy(data->reg, header.reg, sizeof(data->reg));

    for (i = 0; i < data->numTexGens; i++) {
        RpGameCubeTexGen *texGen = &data->texGens[i];

        if (RwStreamRead(stream, &texGenRecord, sizeof(texGenRecord)) != sizeof(texGenRecord)) {
            RwFree(effect);
            return NULL;
        }
        texGen->flags = texGenRecord.flags;
        texGen->func = texGenRecord.func;
        texGen->srcParam = texGenRecord.srcParam;
        texGen->mtx = texGenRecord.mtx;
        texGen->postMtx = texGenRecord.postMtx;
        RwMemNative32(&texGenRecord.scaleS,
                      sizeof(texGenRecord.scaleS) + sizeof(texGenRecord.scaleT));
        texGen->scaleS = texGenRecord.scaleS;
        texGen->scaleT = texGenRecord.scaleT;
    }

    for (i = 0; i < data->numTevStages; i++) {
        RpGameCubeTevStage *tev = &data->tevStages[i];

        if (RwStreamRead(stream, &tevRecord, sizeof(tevRecord)) != sizeof(tevRecord)) {
            RwFree(effect);
            return NULL;
        }
        tev->op.colorA = tevRecord.colorA;
        tev->op.colorB = tevRecord.colorB;
        tev->op.colorC = tevRecord.colorC;
        tev->op.colorD = tevRecord.colorD;
        tev->op.alphaA = tevRecord.alphaA;
        tev->op.alphaB = tevRecord.alphaB;
        tev->op.alphaC = tevRecord.alphaC;
        tev->op.alphaD = tevRecord.alphaD;
        tev->op.colorOp = tevRecord.colorOp;
        tev->op.colorBias = tevRecord.colorBias;
        tev->op.colorScale = tevRecord.colorScale;
        tev->op.colorClamp = tevRecord.colorClamp;
        tev->op.colorOutReg = tevRecord.colorOutReg;
        tev->op.alphaOp = tevRecord.alphaOp;
        tev->op.alphaBias = tevRecord.alphaBias;
        tev->op.alphaScale = tevRecord.alphaScale;
        tev->op.alphaClamp = tevRecord.alphaClamp;
        tev->op.alphaOutReg = tevRecord.alphaOutReg;
        tev->op.colorSel = tevRecord.colorSel;
        tev->op.alphaSel = tevRecord.alphaSel;
        tev->texCoordID = tevRecord.texCoordID;
        tev->texMapID = tevRecord.texMapID;
        tev->channelID = tevRecord.channelID;
        tev->flags = tevRecord.flags;
        RwMemNative32(&tevRecord.indirect, sizeof(tevRecord.indirect));
        tev->indirect = tevRecord.indirect;
        if (tev->flags & rpMTGCNSTREAMTEXMAPDISABLE) {
            tev->texMapID |= rpMTGCNTEXMAPDISABLE;
            tev->flags &= ~rpMTGCNSTREAMTEXMAPDISABLE;
        }
    }

    for (i = 0; i < data->numTexMtx; i++) {
        RpGameCubeTexMtx *texMtx = &data->texMtx[i];

        if (RwStreamRead(stream, &texMtxRecord, sizeof(texMtxRecord)) != sizeof(texMtxRecord) ||
            RwStreamReadReal(stream, &texMtx->data[0][0], sizeof(Mtx)) == NULL) {
            RwFree(effect);
            return NULL;
        }
        texMtx->offset = texMtxRecord.offset;
        texMtx->refFrame = texMtxRecord.refFrame;
        texMtx->flags = texMtxRecord.flags;
    }

    for (i = 0; i < data->numIndMtx; i++) {
        RpGameCubeIndMtx *indMtx = &data->indMtx[i];

        if (RwStreamRead(stream, &indMtxRecord, sizeof(indMtxRecord)) != sizeof(indMtxRecord) ||
            RwStreamReadReal(stream, &indMtx->data[0][0], sizeof(indMtx->data)) == NULL) {
            RwFree(effect);
            return NULL;
        }
        indMtx->id = indMtxRecord.id;
        indMtx->refFrame = indMtxRecord.refFrame;
        indMtx->flags = indMtxRecord.flags;
        indMtx->scale = indMtxRecord.scale;
    }

    for (i = 0; i < data->numIndStages; i++) {
        RpGameCubeIndStage *indStage = &data->indStages[i];

        if (RwStreamRead(stream, &indStageRecord, sizeof(indStageRecord)) !=
            sizeof(indStageRecord)) {
            RwFree(effect);
            return NULL;
        }
        indStage->flags = indStageRecord.flags;
        indStage->texCoordID = indStageRecord.texCoordID;
        indStage->texMapID = indStageRecord.texMapID;
        indStage->scaleS = indStageRecord.scaleS;
        indStage->scaleT = indStageRecord.scaleT;
    }
    return effect;
}

RwBool _rpGameCubeMTDataPluginAttach(void) {
    return _rpMTEffectRegisterPlatform(rwID_GAMECUBE, GameCubeMTEffectStreamRead,
                                       GameCubeMTEffectStreamWrite, GameCubeMTEffectStreamGetSize,
                                       NULL);
}

#define ALIGN4(x) (((x) + 3) & ~3)

RpMTEffect *RpGameCubeMTEffectCreate(RwUInt32 numTevStages, RwUInt32 numTexGens, RwUInt32 numTexMtx,
                                     RwUInt32 numIndStages, RwUInt32 numIndMtx) {
    RwInt32 tevStagesSize = numTevStages * sizeof(RpGameCubeTevStage);
    RwInt32 texMtxSize = numTexMtx * sizeof(RpGameCubeTexMtx);
    RwInt32 texGensSize = numTexGens * sizeof(RpGameCubeTexGen);
    RwInt32 indMtxSize = numIndMtx * sizeof(RpGameCubeIndMtx);
    RwInt32 indStagesSize = numIndStages * sizeof(RpGameCubeIndStage);
    RwInt32 size;
    RpMTEffectGameCube *effect;
    RwUInt8 *arrays;

    size = sizeof(RpMTEffectGameCube) + texGensSize;
    size = ALIGN4(size) + tevStagesSize;
    size = ALIGN4(size) + indStagesSize;
    size = ALIGN4(size) + texMtxSize;
    size = ALIGN4(size) + indMtxSize;
    size = ALIGN4(size);
    effect = RwMalloc(size, rwMEMHINT_GCNMTEFFECT);
    if (effect == NULL) {
        RWERRORPLUGIN(rpID_MATFXPLUGIN, (E_RW_NOMEM, size));
        return NULL;
    }
    memset(effect, 0, size);
    _rpMTEffectInit(&effect->effect, rwID_GAMECUBE);

    effect->data.maxNumTevStages = numTevStages;
    effect->data.maxNumTexGens = numTexGens;
    effect->data.maxNumIndStages = numIndStages;
    effect->data.maxNumTexMtx = numTexMtx;
    effect->data.maxNumIndMtx = numIndMtx;
    effect->data.numTevStages = effect->data.maxNumTevStages;
    effect->data.numTexGens = effect->data.maxNumTexGens;
    effect->data.numIndStages = effect->data.maxNumIndStages;
    effect->data.numTexMtx = effect->data.maxNumTexMtx;
    effect->data.numIndMtx = effect->data.maxNumIndMtx;

    arrays = (RwUInt8 *)(effect + 1);
    if (numTexMtx != 0) {
        effect->data.texMtx = (RpGameCubeTexMtx *)arrays;
        arrays += texMtxSize;
    }
    if (numTexGens != 0) {
        effect->data.texGens = (RpGameCubeTexGen *)arrays;
        arrays += texGensSize;
    }
    if (numIndMtx != 0) {
        effect->data.indMtx = (RpGameCubeIndMtx *)arrays;
        arrays += indMtxSize;
    }
    if (numIndStages != 0) {
        effect->data.indStages = (RpGameCubeIndStage *)arrays;
        arrays += indStagesSize;
    }
    if (numTevStages != 0) {
        effect->data.tevStages = (RpGameCubeTevStage *)arrays;
    }
    return &effect->effect;
}

RpGameCubeMTConfig *RpGameCubeMTEffectGetConfig(RpMTEffect *effect) {
    return &((RpMTEffectGameCube *)effect)->data;
}

/* Unpacks a TEV stage's indirect setup */
void RpGameCubeTevIndUnpack(RpGameCubeTevInd *indirect, const RwUInt32 *packed) {
    RwUInt32 bits = *packed;

    indirect->indStage = bits & 0x3;
    indirect->format = (bits >> 2) & 0x3;
    indirect->biasSel = (bits >> 4) & 0x7;
    indirect->matrixSel = (bits >> 7) & 0xF;
    indirect->wrapS = (bits >> 11) & 0x7;
    indirect->wrapT = (bits >> 14) & 0x7;
    indirect->addPrev = (bits >> 17) & 0x1;
    indirect->utcLod = (bits >> 18) & 0x1;
    indirect->alphaSel = (bits >> 19) & 0x3;
}
