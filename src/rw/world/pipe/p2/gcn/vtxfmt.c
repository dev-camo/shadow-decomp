/* RenderWare GameCube vertex formats: the GX vertex descriptor setup, and the vertex formats of
 * geometries and worlds with their plugin. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>

static RpGameCubeVtxFmt _RpDlVtxFmtDefault; /* the default vertex format */

/* declared in reverse address order (the compiler places them in .sbss last first) */
static RwModuleInfo _RpVtxFmtModule; /* the vertex format module */
RwInt32 _rpDlWorldVtxFmtOffset;      /* world plugin offset of the vertex format */
RwInt32 _rpDlGeomVtxFmtOffset;       /* geometry plugin offset of the vertex format */

/* Sets the GX vertex descriptors, formats and arrays of a mesh's instanced data */
void _rwDlVtxFmtSetup(RpGameCubeVtxFmt *fmt, RxGameCubePipeData *pipeData) {
    RwUInt32 count = 0;
    RxGameCubeVertexBuffer *vbHeader;

    if (fmt == NULL) {
        fmt = &_RpDlVtxFmtDefault;
    }
    vbHeader = (RxGameCubeVertexBuffer *)(pipeData->resEntry + 1);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, vbHeader->attr[count].indexType);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, fmt->pos, fmt->posFrac);
    GXSetArray(GX_VA_POS, vbHeader->attr[count].array, vbHeader->attr[count].stride);
    count++;

    if (pipeData->flags & rpGEOMETRYNORMALS) {
        if (fmt->nbt) {
            GXSetVtxDesc(GX_VA_NBT, vbHeader->attr[count].indexType);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NBT, GX_NRM_NBT, fmt->norm, 0);
            GXSetArray(GX_VA_NBT, vbHeader->attr[count].array, vbHeader->attr[count].stride);
            count++;
        } else {
            GXSetVtxDesc(GX_VA_NRM, vbHeader->attr[count].indexType);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, fmt->norm, 0);
            GXSetArray(GX_VA_NRM, vbHeader->attr[count].array, vbHeader->attr[count].stride);
            count++;
        }
    }
    if (pipeData->flags & rpGEOMETRYPRELIT) {
        GXSetVtxDesc(GX_VA_CLR0, vbHeader->attr[count].indexType);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, fmt->preLight > rpRGBX8 ? GX_CLR_RGBA : GX_CLR_RGB,
                        fmt->preLight, 0);
        GXSetArray(GX_VA_CLR0, vbHeader->attr[count].array, vbHeader->attr[count].stride);
        count++;
    }
    if (pipeData->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        GXAttr texCoord = GX_VA_TEX0;

        while (count < vbHeader->numAttrArrays) {
            GXSetVtxDesc(texCoord, vbHeader->attr[count].indexType);
            GXSetVtxAttrFmt(GX_VTXFMT0, texCoord, GX_TEX_ST, fmt->texCoord[texCoord - GX_VA_TEX0],
                            fmt->texCoordFrac[texCoord - GX_VA_TEX0]);
            GXSetArray(texCoord, vbHeader->attr[count].array, vbHeader->attr[count].stride);
            count++;
            texCoord++;
        }
    }
}

RpGameCubeVtxFmt *_rpGameCubeVtxFmtGetDefault(void) {
    return &_RpDlVtxFmtDefault;
}

/* geometry and world plugin constructor and destructor of the vertex format */
static void *_rxDlVertexFmtConst(void *object, RwInt32 offsetInObject, RwInt32 size) {
    *RWPLUGINOFFSET(RpGameCubeVtxFmt *, object, offsetInObject) = NULL;
    return object;
}

static void *_rxDlVertexFmtDest(void *object, RwInt32 offsetInObject, RwInt32 size) {
    RpGameCubeVtxFmt **vtxFmt = RWPLUGINOFFSET(RpGameCubeVtxFmt *, object, offsetInObject);

    if (*vtxFmt != NULL) {
        RpGameCubeVtxFmtDestroy(*vtxFmt);
    }
    return object;
}

/* engine plugin constructor: the default vertex format */
static void *_rpDlVtxFmtOpen(void *object, RwInt32 offset, RwInt32 size) {
    if (++_RpVtxFmtModule.numInstances == 1) {
        RpGameCubeVtxFmtInit(&_RpDlVtxFmtDefault);
    }
    return object;
}

/* engine plugin destructor */
static void *_rpDlVtxFmtClose(void *object, RwInt32 offset, RwInt32 size) {
    _RpVtxFmtModule.numInstances--;
    return object;
}

/* Attaches the vertex format plugin: TRUE on success */
RwBool _rpDlVtxFmtPluginAttach(void) {
    RwInt32 rpDlEngineVtxFmtOffset =
        RwEngineRegisterPlugin(0, rwID_VERTEXFMTPLUGIN, _rpDlVtxFmtOpen, _rpDlVtxFmtClose);

    if (rpDlEngineVtxFmtOffset < 0) {
        return FALSE;
    }
    _rpDlGeomVtxFmtOffset =
        RpGeometryRegisterPlugin(sizeof(RpGameCubeVtxFmt *), rwID_VERTEXFMTPLUGIN,
                                 _rxDlVertexFmtConst, _rxDlVertexFmtDest, NULL);
    if (_rpDlGeomVtxFmtOffset < 0) {
        return FALSE;
    }
    _rpDlWorldVtxFmtOffset = RpWorldRegisterPlugin(sizeof(RpGameCubeVtxFmt *), rwID_VERTEXFMTPLUGIN,
                                                   _rxDlVertexFmtConst, _rxDlVertexFmtDest, NULL);
    if (_rpDlWorldVtxFmtOffset < 0) {
        return FALSE;
    }
    return TRUE;
}

void RpGameCubeVtxFmtSetPosition(RpGameCubeVtxFmt *fmt, RpGameCubeCompType type, RwUInt8 frac) {
    fmt->pos = type;
    fmt->posFrac = frac;
}

void RpGameCubeVtxFmtSetNormal(RpGameCubeVtxFmt *fmt, RpGameCubeCompType type, RwBool nbt) {
    fmt->norm = type;
    fmt->nbt = nbt;
}

void RpGameCubeVtxFmtSetTexCoord(RpGameCubeVtxFmt *fmt, RwTextureCoordinateIndex index,
                                 RpGameCubeCompType type, RwUInt8 frac) {
    fmt->texCoord[index - 1] = type;
    fmt->texCoordFrac[index - 1] = frac;
}

void RpGameCubeVtxFmtSetPreLight(RpGameCubeVtxFmt *fmt, RpGameCubeColorCompType type) {
    fmt->preLight = type;
}

/* Initialises a vertex format: floats, RGBA8 colors */
void RpGameCubeVtxFmtInit(RpGameCubeVtxFmt *fmt) {
    RwInt32 i;

    fmt->pos = rpF32;
    fmt->norm = rpF32;
    for (i = 0; i < 8; i++) {
        fmt->texCoord[i] = rpF32;
    }
    fmt->preLight = rpRGBA8;
    fmt->format = 1;
    fmt->posFrac = 0;
    for (i = 0; i < 8; i++) {
        fmt->texCoordFrac[i] = 0;
    }
    fmt->nbt = FALSE;
    fmt->refCnt = 1;
}

RpGameCubeVtxFmt *RpGameCubeVtxFmtCreate(void) {
    RpGameCubeVtxFmt *fmt =
        RwMalloc(sizeof(RpGameCubeVtxFmt), rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE);

    RpGameCubeVtxFmtInit(fmt);
    return fmt;
}

/* Releases a vertex format: frees it with the last reference */
void RpGameCubeVtxFmtDestroy(RpGameCubeVtxFmt *fmt) {
    if (fmt->refCnt == 1) {
        RwFree(fmt);
    } else {
        fmt->refCnt--;
    }
}

void RpGameCubeGeometrySetVtxFmt(RpGeometry *geometry, RpGameCubeVtxFmt *fmt) {
    RpGameCubeVtxFmt **vtxFmt = &GAMECUBEVERTEXFORMAT(geometry);

    if (*vtxFmt != NULL) {
        RpGameCubeVtxFmtDestroy(*vtxFmt);
    }
    *vtxFmt = fmt;
    (*vtxFmt)->refCnt++;
}
