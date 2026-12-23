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

/* The GameCube effect's header in a stream (names of the stream records inferred) */
typedef struct MTEffectGameCubeStreamHeader {
    /* 0x00 */ RwUInt8 numTexGens;
    /* 0x01 */ RwUInt8 numTevStages;
    /* 0x02 */ RwUInt8 flags;
    /* 0x03 */ RwUInt8 blendModes; /* the source blend mode in the high nibble */
    /* 0x04 */ GXColorS10 tevColors[4];
    /* 0x24 */ GXColor kColors[4];
    /* 0x34 */ RwUInt8 numTexMtx;
    /* 0x35 */ RwUInt8 numIndMtx;
    /* 0x36 */ RwUInt8 numIndStages;
    /* 0x37 */ RwUInt8 pad;
} MTEffectGameCubeStreamHeader;
CHECK_SIZEOF(MTEffectGameCubeStreamHeader, 0x38);

/* A texture coordinate generator in a stream */
typedef struct MTEffectGameCubeStreamTexGen {
    /* 0x0 */ RwUInt8 flags;
    /* 0x1 */ RwUInt8 func;
    /* 0x2 */ RwUInt8 src;
    /* 0x3 */ RwUInt8 mtx;
    /* 0x4 */ RwUInt8 postMtx;
    /* 0x5 */ RwUInt8 pad[3];
    /* 0x8 */ RwUInt16 scale[2];
} MTEffectGameCubeStreamTexGen;
CHECK_SIZEOF(MTEffectGameCubeStreamTexGen, 0xC);

/* A texture matrix's header in a stream; its matrix follows */
typedef struct MTEffectGameCubeStreamTexMtx {
    /* 0x0 */ RwUInt8 id;
    /* 0x1 */ RwUInt8 source;
    /* 0x2 */ RwUInt8 flags;
    /* 0x3 */ RwUInt8 pad;
} MTEffectGameCubeStreamTexMtx;
CHECK_SIZEOF(MTEffectGameCubeStreamTexMtx, 0x4);

/* An indirect texture matrix's header in a stream; its offsets follow */
typedef struct MTEffectGameCubeStreamIndMtx {
    /* 0x0 */ RwUInt8 id;
    /* 0x1 */ RwUInt8 source;
    /* 0x2 */ RwUInt8 flags;
    /* 0x3 */ RwUInt8 scaleExp;
} MTEffectGameCubeStreamIndMtx;
CHECK_SIZEOF(MTEffectGameCubeStreamIndMtx, 0x4);

/* An indirect texture stage in a stream */
typedef struct MTEffectGameCubeStreamIndStage {
    /* 0x0 */ RwUInt8 flags;
    /* 0x1 */ RwUInt8 texCoord;
    /* 0x2 */ RwUInt8 texMap;
    /* 0x3 */ RwUInt8 scaleS;
    /* 0x4 */ RwUInt8 scaleT;
    /* 0x5 */ RwUInt8 pad[3];
} MTEffectGameCubeStreamIndStage;
CHECK_SIZEOF(MTEffectGameCubeStreamIndStage, 0x8);

/* A TEV stage in a stream */
typedef struct MTEffectGameCubeStreamTevStage {
    /* 0x00 */ RwUInt8 colorIn[4];
    /* 0x04 */ RwUInt8 alphaIn[4];
    /* 0x08 */ RwUInt8 colorOp;
    /* 0x09 */ RwUInt8 colorBias;
    /* 0x0A */ RwUInt8 colorScale;
    /* 0x0B */ RwUInt8 colorClamp;
    /* 0x0C */ RwUInt8 colorOut;
    /* 0x0D */ RwUInt8 alphaOp;
    /* 0x0E */ RwUInt8 alphaBias;
    /* 0x0F */ RwUInt8 alphaScale;
    /* 0x10 */ RwUInt8 alphaClamp;
    /* 0x11 */ RwUInt8 alphaOut;
    /* 0x12 */ RwUInt8 kColorSel;
    /* 0x13 */ RwUInt8 kAlphaSel;
    /* 0x14 */ RwUInt8 texCoord;
    /* 0x15 */ RwUInt8 texMap;
    /* 0x16 */ RwUInt8 color;
    /* 0x17 */ RwUInt8 flags;
    /* 0x18 */ RwUInt32 indirect;
} MTEffectGameCubeStreamTevStage;
CHECK_SIZEOF(MTEffectGameCubeStreamTevStage, 0x1C);

/* The bytes of a GameCube effect's data in a stream */
static RwInt32 GameCubeMTEffectStreamGetSize(const RpMTEffect *effect) {
    const MTEffectGameCube *data = &((const RpMTEffectGameCube *)effect)->data;
    RwUInt32 size = sizeof(MTEffectGameCubeStreamHeader);

    size += data->numTexMtx * (sizeof(MTEffectGameCubeStreamTexMtx) + sizeof(Mtx));
    size += data->numTexGens * sizeof(MTEffectGameCubeStreamTexGen);
    size += data->numIndMtx * (sizeof(MTEffectGameCubeStreamIndMtx) + sizeof(RwReal[2][3]));
    size += data->numIndStages * sizeof(MTEffectGameCubeStreamIndStage);
    size += data->numTevStages * sizeof(MTEffectGameCubeStreamTevStage);
    return size;
}

static const RpMTEffect *GameCubeMTEffectStreamWrite(const RpMTEffect *effect, RwStream *stream) {
    const MTEffectGameCube *data = &((const RpMTEffectGameCube *)effect)->data;
    MTEffectGameCubeStreamHeader header;
    MTEffectGameCubeStreamTevStage tevRecord;
    MTEffectGameCubeStreamTexGen texGenRecord;
    MTEffectGameCubeStreamIndStage indStageRecord;
    MTEffectGameCubeStreamTexMtx texMtxRecord;
    MTEffectGameCubeStreamIndMtx indMtxRecord;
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
    header.blendModes = ((data->srcBlend & 0xF) << 4) | (data->dstBlend & 0xF);
    memcpy(header.kColors, data->kColors, sizeof(header.kColors));
    memcpy(header.tevColors, data->tevColors, sizeof(header.tevColors));
    RwMemLittleEndian16(header.tevColors, sizeof(header.tevColors));
    if (RwStreamWrite(stream, &header, sizeof(header)) == NULL) {
        return NULL;
    }

    for (i = 0; i < data->numTexGens; i++) {
        const MTEffectGameCubeTexGen *texGen = &data->texGens[i];

        texGenRecord.flags = texGen->flags;
        texGenRecord.func = texGen->func;
        texGenRecord.src = texGen->src;
        texGenRecord.mtx = texGen->mtx;
        texGenRecord.postMtx = texGen->postMtx;
        texGenRecord.pad[0] = 0;
        texGenRecord.pad[1] = 0;
        texGenRecord.pad[2] = 0;
        texGenRecord.scale[0] = texGen->scaleS;
        texGenRecord.scale[1] = texGen->scaleT;
        RwMemLittleEndian16(texGenRecord.scale, sizeof(texGenRecord.scale));
        if (RwStreamWrite(stream, &texGenRecord, sizeof(texGenRecord)) == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < data->numTevStages; i++) {
        const MTEffectGameCubeTevStage *tev = &data->tevStages[i];

        tevRecord.colorIn[0] = tev->colorIn[0];
        tevRecord.colorIn[1] = tev->colorIn[1];
        tevRecord.colorIn[2] = tev->colorIn[2];
        tevRecord.colorIn[3] = tev->colorIn[3];
        tevRecord.alphaIn[0] = tev->alphaIn[0];
        tevRecord.alphaIn[1] = tev->alphaIn[1];
        tevRecord.alphaIn[2] = tev->alphaIn[2];
        tevRecord.alphaIn[3] = tev->alphaIn[3];
        tevRecord.colorOp = tev->colorOp;
        tevRecord.colorBias = tev->colorBias;
        tevRecord.colorScale = tev->colorScale;
        tevRecord.colorClamp = tev->colorClamp;
        tevRecord.colorOut = tev->colorOut;
        tevRecord.alphaOp = tev->alphaOp;
        tevRecord.alphaBias = tev->alphaBias;
        tevRecord.alphaScale = tev->alphaScale;
        tevRecord.alphaClamp = tev->alphaClamp;
        tevRecord.alphaOut = tev->alphaOut;
        tevRecord.kColorSel = tev->kColorSel;
        tevRecord.kAlphaSel = tev->kAlphaSel;
        tevRecord.texCoord = tev->texCoord;
        tevRecord.texMap = tev->texMap;
        tevRecord.color = tev->color;
        tevRecord.flags = tev->flags;
        tevRecord.indirect = tev->indirect;
        RwMemLittleEndian32(&tevRecord.indirect, sizeof(tevRecord.indirect));
        if (tev->texMap & rpMTGCNTEXMAPDISABLE) {
            tevRecord.flags |= rpMTGCNSTREAMTEXMAPDISABLE;
        }
        if (RwStreamWrite(stream, &tevRecord, sizeof(tevRecord)) == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < data->numTexMtx; i++) {
        const MTEffectGameCubeTexMtx *texMtx = &data->texMtx[i];

        texMtxRecord.id = texMtx->id;
        texMtxRecord.source = texMtx->source;
        texMtxRecord.flags = texMtx->flags;
        texMtxRecord.pad = 0;
        if (RwStreamWrite(stream, &texMtxRecord, sizeof(texMtxRecord)) == NULL ||
            RwStreamWriteReal(stream, &texMtx->matrix[0][0], sizeof(Mtx)) == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < data->numIndMtx; i++) {
        const MTEffectGameCubeIndMtx *indMtx = &data->indMtx[i];

        indMtxRecord.id = indMtx->id;
        indMtxRecord.source = indMtx->source;
        indMtxRecord.flags = indMtx->flags;
        indMtxRecord.scaleExp = indMtx->scaleExp;
        if (RwStreamWrite(stream, &indMtxRecord, sizeof(indMtxRecord)) == NULL ||
            RwStreamWriteReal(stream, &indMtx->offset[0][0], sizeof(indMtx->offset)) == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < data->numIndStages; i++) {
        const MTEffectGameCubeIndStage *indStage = &data->indStages[i];

        indStageRecord.flags = indStage->flags;
        indStageRecord.texCoord = indStage->texCoord;
        indStageRecord.texMap = indStage->texMap;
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
    MTEffectGameCubeStreamHeader header;
    MTEffectGameCubeStreamTevStage tevRecord;
    MTEffectGameCubeStreamTexGen texGenRecord;
    MTEffectGameCubeStreamIndStage indStageRecord;
    MTEffectGameCubeStreamTexMtx texMtxRecord;
    MTEffectGameCubeStreamIndMtx indMtxRecord;
    RpMTEffect *effect;
    MTEffectGameCube *data;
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
    data->srcBlend = (header.blendModes >> 4) & 0xF;
    data->dstBlend = header.blendModes & 0xF;
    memcpy(data->kColors, header.kColors, sizeof(data->kColors));
    RwMemNative32(header.tevColors, sizeof(header.tevColors));
    memcpy(data->tevColors, header.tevColors, sizeof(data->tevColors));

    for (i = 0; i < data->numTexGens; i++) {
        MTEffectGameCubeTexGen *texGen = &data->texGens[i];

        if (RwStreamRead(stream, &texGenRecord, sizeof(texGenRecord)) != sizeof(texGenRecord)) {
            RwFree(effect);
            return NULL;
        }
        texGen->flags = texGenRecord.flags;
        texGen->func = texGenRecord.func;
        texGen->src = texGenRecord.src;
        texGen->mtx = texGenRecord.mtx;
        texGen->postMtx = texGenRecord.postMtx;
        RwMemNative32(texGenRecord.scale, sizeof(texGenRecord.scale));
        texGen->scaleS = texGenRecord.scale[0];
        texGen->scaleT = texGenRecord.scale[1];
    }

    for (i = 0; i < data->numTevStages; i++) {
        MTEffectGameCubeTevStage *tev = &data->tevStages[i];

        if (RwStreamRead(stream, &tevRecord, sizeof(tevRecord)) != sizeof(tevRecord)) {
            RwFree(effect);
            return NULL;
        }
        tev->colorIn[0] = tevRecord.colorIn[0];
        tev->colorIn[1] = tevRecord.colorIn[1];
        tev->colorIn[2] = tevRecord.colorIn[2];
        tev->colorIn[3] = tevRecord.colorIn[3];
        tev->alphaIn[0] = tevRecord.alphaIn[0];
        tev->alphaIn[1] = tevRecord.alphaIn[1];
        tev->alphaIn[2] = tevRecord.alphaIn[2];
        tev->alphaIn[3] = tevRecord.alphaIn[3];
        tev->colorOp = tevRecord.colorOp;
        tev->colorBias = tevRecord.colorBias;
        tev->colorScale = tevRecord.colorScale;
        tev->colorClamp = tevRecord.colorClamp;
        tev->colorOut = tevRecord.colorOut;
        tev->alphaOp = tevRecord.alphaOp;
        tev->alphaBias = tevRecord.alphaBias;
        tev->alphaScale = tevRecord.alphaScale;
        tev->alphaClamp = tevRecord.alphaClamp;
        tev->alphaOut = tevRecord.alphaOut;
        tev->kColorSel = tevRecord.kColorSel;
        tev->kAlphaSel = tevRecord.kAlphaSel;
        tev->texCoord = tevRecord.texCoord;
        tev->texMap = tevRecord.texMap;
        tev->color = tevRecord.color;
        tev->flags = tevRecord.flags;
        RwMemNative32(&tevRecord.indirect, sizeof(tevRecord.indirect));
        tev->indirect = tevRecord.indirect;
        if (tev->flags & rpMTGCNSTREAMTEXMAPDISABLE) {
            tev->texMap |= rpMTGCNTEXMAPDISABLE;
            tev->flags &= ~rpMTGCNSTREAMTEXMAPDISABLE;
        }
    }

    for (i = 0; i < data->numTexMtx; i++) {
        MTEffectGameCubeTexMtx *texMtx = &data->texMtx[i];

        if (RwStreamRead(stream, &texMtxRecord, sizeof(texMtxRecord)) != sizeof(texMtxRecord) ||
            RwStreamReadReal(stream, &texMtx->matrix[0][0], sizeof(Mtx)) == NULL) {
            RwFree(effect);
            return NULL;
        }
        texMtx->id = texMtxRecord.id;
        texMtx->source = texMtxRecord.source;
        texMtx->flags = texMtxRecord.flags;
    }

    for (i = 0; i < data->numIndMtx; i++) {
        MTEffectGameCubeIndMtx *indMtx = &data->indMtx[i];

        if (RwStreamRead(stream, &indMtxRecord, sizeof(indMtxRecord)) != sizeof(indMtxRecord) ||
            RwStreamReadReal(stream, &indMtx->offset[0][0], sizeof(indMtx->offset)) == NULL) {
            RwFree(effect);
            return NULL;
        }
        indMtx->id = indMtxRecord.id;
        indMtx->source = indMtxRecord.source;
        indMtx->flags = indMtxRecord.flags;
        indMtx->scaleExp = (RwInt8)indMtxRecord.scaleExp;
    }

    for (i = 0; i < data->numIndStages; i++) {
        MTEffectGameCubeIndStage *indStage = &data->indStages[i];

        if (RwStreamRead(stream, &indStageRecord, sizeof(indStageRecord)) !=
            sizeof(indStageRecord)) {
            RwFree(effect);
            return NULL;
        }
        indStage->flags = indStageRecord.flags;
        indStage->texCoord = indStageRecord.texCoord;
        indStage->texMap = indStageRecord.texMap;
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
    RwInt32 tevStagesSize = numTevStages * sizeof(MTEffectGameCubeTevStage);
    RwInt32 texMtxSize = numTexMtx * sizeof(MTEffectGameCubeTexMtx);
    RwInt32 texGensSize = numTexGens * sizeof(MTEffectGameCubeTexGen);
    RwInt32 indMtxSize = numIndMtx * sizeof(MTEffectGameCubeIndMtx);
    RwInt32 indStagesSize = numIndStages * sizeof(MTEffectGameCubeIndStage);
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

    effect->data.maxTevStages = numTevStages;
    effect->data.maxTexGens = numTexGens;
    effect->data.maxIndStages = numIndStages;
    effect->data.maxTexMtx = numTexMtx;
    effect->data.maxIndMtx = numIndMtx;
    effect->data.numTevStages = effect->data.maxTevStages;
    effect->data.numTexGens = effect->data.maxTexGens;
    effect->data.numIndStages = effect->data.maxIndStages;
    effect->data.numTexMtx = effect->data.maxTexMtx;
    effect->data.numIndMtx = effect->data.maxIndMtx;

    arrays = (RwUInt8 *)(effect + 1);
    if (numTexMtx != 0) {
        effect->data.texMtx = (MTEffectGameCubeTexMtx *)arrays;
        arrays += texMtxSize;
    }
    if (numTexGens != 0) {
        effect->data.texGens = (MTEffectGameCubeTexGen *)arrays;
        arrays += texGensSize;
    }
    if (numIndMtx != 0) {
        effect->data.indMtx = (MTEffectGameCubeIndMtx *)arrays;
        arrays += indMtxSize;
    }
    if (numIndStages != 0) {
        effect->data.indStages = (MTEffectGameCubeIndStage *)arrays;
        arrays += indStagesSize;
    }
    if (numTevStages != 0) {
        effect->data.tevStages = (MTEffectGameCubeTevStage *)arrays;
    }
    return &effect->effect;
}

MTEffectGameCube *RpGameCubeMTEffectGetConfig(RpMTEffect *effect) {
    return &((RpMTEffectGameCube *)effect)->data;
}

/* Unpacks a TEV stage's indirect setup */
void RpGameCubeTevIndUnpack(MTEffectGameCubeIndirect *indirect, const RwUInt32 *packed) {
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
