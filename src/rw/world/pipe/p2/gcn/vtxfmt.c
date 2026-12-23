/* RenderWare GameCube vertex formats: the GX vertex descriptor setup, and the vertex formats of
 * geometries and worlds with their plugin. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>

static RpGameCubeVertexFormat _RpDlVtxFmtDefault; /* the default vertex format */

/* declared in reverse address order (the compiler places them in .sbss last first) */
static RwModuleInfo _RpVtxFmtModule; /* the vertex format module */
RwInt32 _rpDlWorldVtxFmtOffset;      /* world plugin offset of the vertex format */
RwInt32 _rpDlGeomVtxFmtOffset;       /* geometry plugin offset of the vertex format */

/* Sets the GX vertex descriptors, formats and arrays of a mesh's instanced data */
void _rwDlVtxFmtSetup(RpGameCubeVertexFormat *fmt, RpGameCubeRenderMesh *pipeData) {
    RwUInt32 count = 0;
    RpGameCubeInstanceData *vbHeader;

    if (fmt == NULL) {
        fmt = &_RpDlVtxFmtDefault;
    }
    vbHeader = (RpGameCubeInstanceData *)(pipeData->repEntry + 1);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, vbHeader->vertexDescriptors[count].type);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, fmt->posType, fmt->posFrac);
    GXSetArray(GX_VA_POS, vbHeader->vertexDescriptors[count].data,
               vbHeader->vertexDescriptors[count].stride);
    count++;

    if (pipeData->geometryFlags & rpGEOMETRYNORMALS) {
        if (fmt->normalNbt) {
            GXSetVtxDesc(GX_VA_NBT, vbHeader->vertexDescriptors[count].type);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NBT, GX_NRM_NBT, fmt->normalType, 0);
            GXSetArray(GX_VA_NBT, vbHeader->vertexDescriptors[count].data,
                       vbHeader->vertexDescriptors[count].stride);
            count++;
        } else {
            GXSetVtxDesc(GX_VA_NRM, vbHeader->vertexDescriptors[count].type);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, fmt->normalType, 0);
            GXSetArray(GX_VA_NRM, vbHeader->vertexDescriptors[count].data,
                       vbHeader->vertexDescriptors[count].stride);
            count++;
        }
    }
    if (pipeData->geometryFlags & rpGEOMETRYPRELIT) {
        GXSetVtxDesc(GX_VA_CLR0, vbHeader->vertexDescriptors[count].type);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0,
                        fmt->colorType > GX_RGBX8 ? GX_CLR_RGBA : GX_CLR_RGB, fmt->colorType, 0);
        GXSetArray(GX_VA_CLR0, vbHeader->vertexDescriptors[count].data,
                   vbHeader->vertexDescriptors[count].stride);
        count++;
    }
    if (pipeData->geometryFlags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        GXAttr texCoord = GX_VA_TEX0;

        while (count < vbHeader->numVertexDescriptors) {
            GXSetVtxDesc(texCoord, vbHeader->vertexDescriptors[count].type);
            GXSetVtxAttrFmt(GX_VTXFMT0, texCoord, GX_TEX_ST,
                            fmt->texCoordType[texCoord - GX_VA_TEX0],
                            fmt->texCoordFrac[texCoord - GX_VA_TEX0]);
            GXSetArray(texCoord, vbHeader->vertexDescriptors[count].data,
                       vbHeader->vertexDescriptors[count].stride);
            count++;
            texCoord++;
        }
    }
}

RpGameCubeVertexFormat *_rpGameCubeVtxFmtGetDefault(void) {
    return &_RpDlVtxFmtDefault;
}

/* geometry and world plugin constructor and destructor of the vertex format */
static void *_rxDlVertexFmtConst(void *object, RwInt32 offsetInObject, RwInt32 size) {
    *RWPLUGINOFFSET(RpGameCubeVertexFormat *, object, offsetInObject) = NULL;
    return object;
}

static void *_rxDlVertexFmtDest(void *object, RwInt32 offsetInObject, RwInt32 size) {
    RpGameCubeVertexFormat **vtxFmt =
        RWPLUGINOFFSET(RpGameCubeVertexFormat *, object, offsetInObject);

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
        RpGeometryRegisterPlugin(sizeof(RpGameCubeVertexFormat *), rwID_VERTEXFMTPLUGIN,
                                 _rxDlVertexFmtConst, _rxDlVertexFmtDest, NULL);
    if (_rpDlGeomVtxFmtOffset < 0) {
        return FALSE;
    }
    _rpDlWorldVtxFmtOffset =
        RpWorldRegisterPlugin(sizeof(RpGameCubeVertexFormat *), rwID_VERTEXFMTPLUGIN,
                              _rxDlVertexFmtConst, _rxDlVertexFmtDest, NULL);
    if (_rpDlWorldVtxFmtOffset < 0) {
        return FALSE;
    }
    return TRUE;
}

void RpGameCubeVtxFmtSetPosition(RpGameCubeVertexFormat *fmt, RpGameCubeCompType type,
                                 RwUInt8 frac) {
    fmt->posType = type;
    fmt->posFrac = frac;
}

void RpGameCubeVtxFmtSetNormal(RpGameCubeVertexFormat *fmt, RpGameCubeCompType type, RwBool nbt) {
    fmt->normalType = type;
    fmt->normalNbt = nbt;
}

void RpGameCubeVtxFmtSetTexCoord(RpGameCubeVertexFormat *fmt, RwTextureCoordinateIndex index,
                                 RpGameCubeCompType type, RwUInt8 frac) {
    fmt->texCoordType[index - 1] = type;
    fmt->texCoordFrac[index - 1] = frac;
}

void RpGameCubeVtxFmtSetPreLight(RpGameCubeVertexFormat *fmt, RpGameCubeColorCompType type) {
    fmt->colorType = type;
}

/* Initialises a vertex format: floats, RGBA8 colors */
void RpGameCubeVtxFmtInit(RpGameCubeVertexFormat *fmt) {
    RwInt32 i;

    fmt->posType = GX_F32;
    fmt->normalType = GX_F32;
    for (i = 0; i < 8; i++) {
        fmt->texCoordType[i] = GX_F32;
    }
    fmt->colorType = GX_RGBA8;
    fmt->field_0xB = 1;
    fmt->posFrac = 0;
    for (i = 0; i < 8; i++) {
        fmt->texCoordFrac[i] = 0;
    }
    fmt->normalNbt = FALSE;
    fmt->refCount = 1;
}

RpGameCubeVertexFormat *RpGameCubeVtxFmtCreate(void) {
    RpGameCubeVertexFormat *fmt =
        RwMalloc(sizeof(RpGameCubeVertexFormat), rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE);

    RpGameCubeVtxFmtInit(fmt);
    return fmt;
}

/* Releases a vertex format: frees it with the last reference */
void RpGameCubeVtxFmtDestroy(RpGameCubeVertexFormat *fmt) {
    if (fmt->refCount == 1) {
        RwFree(fmt);
    } else {
        fmt->refCount--;
    }
}

void RpGameCubeGeometrySetVtxFmt(RpGeometry *geometry, RpGameCubeVertexFormat *fmt) {
    RpGameCubeVertexFormat **vtxFmt = &GAMECUBEVERTEXFORMAT(geometry);

    if (*vtxFmt != NULL) {
        RpGameCubeVtxFmtDestroy(*vtxFmt);
    }
    *vtxFmt = fmt;
    (*vtxFmt)->refCount++;
}
