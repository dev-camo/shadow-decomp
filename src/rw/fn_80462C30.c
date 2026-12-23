/* RenderWare GameCube vertex formats: the GX vertex descriptor setup, and the vertex formats of
 * geometries and worlds with their plugin. A debug build of another GameCube game with this version
 * of the library has these functions in vtxfmt.c. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>

static RpGameCubeVertexFormat lbl_805E1688; /* the default vertex format */

/* declared in reverse address order (the compiler places them in .sbss last first) */
static RwModuleInfo lbl_805F1528; /* the vertex format module (inferred) */
RwInt32 lbl_805F1524;             /* world plugin offset of the vertex format */
RwInt32 lbl_805F1520;             /* geometry plugin offset of the vertex format */

/* Sets the GX vertex descriptors, formats and arrays of a mesh's instanced data */
void fn_80462C30(RpGameCubeVertexFormat *fmt, RpGameCubeRenderMesh *pipeData) {
    RwUInt32 count = 0;
    RpGameCubeInstanceData *vbHeader;

    if (fmt == NULL) {
        fmt = &lbl_805E1688;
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

RpGameCubeVertexFormat *fn_80462E1C(void) {
    return &lbl_805E1688;
}

/* geometry and world plugin constructor and destructor of the vertex format */
static void *fn_80462E28(void *object, RwInt32 offsetInObject, RwInt32 size) {
    *RWPLUGINOFFSET(RpGameCubeVertexFormat *, object, offsetInObject) = NULL;
    return object;
}

static void *fn_80462E34(void *object, RwInt32 offsetInObject, RwInt32 size) {
    RpGameCubeVertexFormat **vtxFmt =
        RWPLUGINOFFSET(RpGameCubeVertexFormat *, object, offsetInObject);

    if (*vtxFmt != NULL) {
        fn_804630C0(*vtxFmt);
    }
    return object;
}

/* engine plugin constructor: the default vertex format */
static void *fn_80462E70(void *object, RwInt32 offset, RwInt32 size) {
    if (++lbl_805F1528.numInstances == 1) {
        fn_80462FAC(&lbl_805E1688);
    }
    return object;
}

/* engine plugin destructor */
static void *fn_80462EC0(void *object, RwInt32 offset, RwInt32 size) {
    lbl_805F1528.numInstances--;
    return object;
}

/* Attaches the vertex format plugin: TRUE on success */
RwBool fn_80462ED4(void) {
    RwInt32 rpDlEngineVtxFmtOffset = fn_80485D78(0, rwID_VERTEXFMTPLUGIN, fn_80462E70, fn_80462EC0);

    if (rpDlEngineVtxFmtOffset < 0) {
        return FALSE;
    }
    lbl_805F1520 = fn_8045994C(sizeof(RpGameCubeVertexFormat *), rwID_VERTEXFMTPLUGIN, fn_80462E28,
                               fn_80462E34, NULL);
    if (lbl_805F1520 < 0) {
        return FALSE;
    }
    lbl_805F1524 = fn_80460790(sizeof(RpGameCubeVertexFormat *), rwID_VERTEXFMTPLUGIN, fn_80462E28,
                               fn_80462E34, NULL);
    if (lbl_805F1524 < 0) {
        return FALSE;
    }
    return TRUE;
}

void fn_80462F7C(RpGameCubeVertexFormat *fmt, RpGameCubeCompType type, RwUInt8 frac) {
    fmt->posType = type;
    fmt->posFrac = frac;
}

void fn_80462F88(RpGameCubeVertexFormat *fmt, RpGameCubeCompType type, RwBool nbt) {
    fmt->normalType = type;
    fmt->normalNbt = nbt;
}

void fn_80462F94(RpGameCubeVertexFormat *fmt, RwTextureCoordinateIndex index,
                 RpGameCubeCompType type, RwUInt8 frac) {
    fmt->texCoordType[index - 1] = type;
    fmt->texCoordFrac[index - 1] = frac;
}

void fn_80462FA4(RpGameCubeVertexFormat *fmt, RpGameCubeColorCompType type) {
    fmt->colorType = type;
}

/* Initialises a vertex format: floats, RGBA8 colors */
void fn_80462FAC(RpGameCubeVertexFormat *fmt) {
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

RpGameCubeVertexFormat *fn_8046301C(void) {
    RpGameCubeVertexFormat *fmt =
        RwMalloc(sizeof(RpGameCubeVertexFormat), rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE);

    fn_80462FAC(fmt);
    return fmt;
}

/* Releases a vertex format: frees it with the last reference */
void fn_804630C0(RpGameCubeVertexFormat *fmt) {
    if (fmt->refCount == 1) {
        RwFree(fmt);
    } else {
        fmt->refCount--;
    }
}

void fn_80463104(RpGeometry *geometry, RpGameCubeVertexFormat *fmt) {
    RpGameCubeVertexFormat **vtxFmt = &GAMECUBEVERTEXFORMAT(geometry);

    if (*vtxFmt != NULL) {
        fn_804630C0(*vtxFmt);
    }
    *vtxFmt = fmt;
    (*vtxFmt)->refCount++;
}
